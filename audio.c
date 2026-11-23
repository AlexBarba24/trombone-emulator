
#include "arm_math_types.h"
#include "cy_utils.h"
#include "cybsp.h"
#include "xmc_dma.h"
#include <arm_math.h>
#include <stdint.h>

#define BLOCK_LEN 128
#define NUM_CARDS 5
#define DAC_ZERO 2048
#define FADE_BUF_LEN 1024
#define ATTACK_LEN 1024
#define SUSTAIN_LEN 8192
#define TRAIL_LEN 1024

uint16_t fade_buf[2][BLOCK_LEN];
uint16_t next_fade_buf = 0;
uint16_t fade_prog = FADE_BUF_LEN;
uint16_t silence[BLOCK_LEN];
uint16_t cos_fade[FADE_BUF_LEN];

XMC_DMA_LLI_t cards[NUM_CARDS];
const uint16_t *next_note;
bool release_note;
typedef struct {
  uint16_t attack[ATTACK_LEN];
  uint16_t sustain[SUSTAIN_LEN];
  uint16_t trail[TRAIL_LEN];
} note_t;

typedef struct {
  const uint16_t *root;
  uint32_t pos;
} note_state_t;

note_state_t curr_note;
note_state_t prev_note;

const uint16_t *nextBlock(note_state_t *block) {
  if (!block->root)
    return silence;
  const uint16_t *data = block->root + block->pos;
  block->pos += BLOCK_LEN;
  // Loop end of sustain
  if (block->pos == ATTACK_LEN + TRAIL_LEN) {
    block->pos = ATTACK_LEN;
    return data;
  }
  // Upon reaching the end of TRAIL, play silence
  if (block->pos >= ATTACK_LEN + SUSTAIN_LEN + TRAIL_LEN) {
    block->root = NULL;
  }

  return data;
}

void audioInit() {
  // Fill the silence buffer with signed 0V
  for (int i = 0; i < BLOCK_LEN; i++)
    silence[i] = DAC_ZERO;
  // Calculate sine profile for fading audio
  for (int i = 0; i < FADE_BUF_LEN; i++)
    cos_fade[i] = arm_cos_f32((float32_t)i / (FADE_BUF_LEN - 1) * PI * 0.5f);

  XMC_DMA_LLI_t tmpl;
  tmpl.block_size = BLOCK_LEN;
  tmpl.control = gpdma_0_ch_1_config.control;
  tmpl.enable_dst_linked_list = 1;
  tmpl.src_addr = (uint32_t)(silence);
  for (int i = 0; i < NUM_CARDS; i++) {
    cards[i] = tmpl;
    cards[i].llp = i == (NUM_CARDS - 1) ? 0 : cards + i;
  }
}

void play_note(const uint16_t *note) { next_note = note; }
void note_off() { release_note = true; }

// Interrupt when DMA finishes a block
void gpdma_0_ch_0_EventHandler() {
  XMC_DMA_CH_ClearEventStatus(XMC_DMA0, 0,
                              XMC_DMA_CH_EVENT_BLOCK_TRANSFER_COMPLETE);

  XMC_DMA_LLI_t *next = (XMC_DMA_LLI_t *)(GPDMA0_CH0->LLP & ~3u);
  // uint16_t *mix = fade_buf[next - cards];
  if (next_note) {
    prev_note = curr_note;
    curr_note.root = next_note;
    curr_note.pos = 0;
    fade_prog = prev_note.root ? 0 : FADE_BUF_LEN;
    next_note = NULL;
    release_note = NULL;
  } else if (release_note && curr_note.root) {
    prev_note = curr_note;
    curr_note.pos = ATTACK_LEN + SUSTAIN_LEN;
    fade_prog = 0;
    release_note = false;
  }

  if (fade_prog < FADE_BUF_LEN) {
    const uint16_t *prev = nextBlock(&prev_note);
    const uint16_t *curr = nextBlock(&prev_note);
    for (int i = 0; i < BLOCK_LEN; i++) {
      uint32_t fade_byte = fade_prog + i;
      float32_t s = ((int32_t)prev[i] - DAC_ZERO) * cos_fade[fade_byte] +
                    ((int32_t)curr[i] - DAC_ZERO) *
                        cos_fade[FADE_BUF_LEN - 1 - fade_byte];
      // This line uses a compiler directive to convert the f32 fade value
      // into a 12-bit signed output for the DAC, offset by the DAC zero voltage
      fade_buf[next_fade_buf][i] = (uint16_t)__USAT((int32_t)s + DAC_ZERO, 12);
    }
    fade_prog += BLOCK_LEN;
    next->src_addr = (uint32_t)&fade_buf[next_fade_buf];
    next_fade_buf = next_fade_buf == 0 ? 1 : 0;
  } else {
    next->src_addr = (uint32_t)nextBlock(&curr_note);
  }
}