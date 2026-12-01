#include "audio.h"
#include "NoteDef.h"
#include "arm_math_types.h"
#include "cy_utils.h"
#include "cybsp.h"
#include "trombone_samples.h"
#include "xmc_dma.h"
#include <arm_math.h>
#include <stdint.h>

#define BLOCK_LEN 128
#define NUM_CARDS 5
#define DAC_ZERO 2048
#define FADE_BUF_LEN 1024

uint32_t fade_buf[2][BLOCK_LEN]; // 32-bit: one DMA transfer = one sample
uint16_t next_fade_buf = 1; // cards start on fade_buf[0], so fill [1] first
uint16_t fade_prog = FADE_BUF_LEN;
uint16_t silence[BLOCK_LEN];
float32_t cos_fade[FADE_BUF_LEN];

XMC_DMA_LLI_t cards[NUM_CARDS];

typedef struct {
  const uint16_t *root;
  uint32_t pos;
} note_state_t;

note_state_t curr_note;
note_state_t prev_note;

const uint16_t *volatile next_note;
volatile bool release_note;

const uint16_t *nextBlock(note_state_t *block) {
  if (!block->root)
    return silence;
  const uint16_t *data = block->root + block->pos;
  block->pos += BLOCK_LEN;
  // Loop end of sustain
  if (block->pos == ATTACK_LEN + SUSTAIN_LEN) {
    block->pos = ATTACK_LEN;
    return data;
  }
  // Upon reaching the end of TRAIL, play silence
  if (block->pos >= ATTACK_LEN + SUSTAIN_LEN + TRAIL_LEN) {
    block->root = NULL;
  }

  return data;
}

void GPDMA0_0_IRQHandler(void) { XMC_DMA_IRQHandler(XMC_DMA0); }

void audioInit() {
  for (int i = 0; i < BLOCK_LEN; i++) {
    silence[i] = DAC_ZERO;
    fade_buf[0][i] = DAC_ZERO; // initial DMA source is silence
    fade_buf[1][i] = DAC_ZERO;
  }
  for (int i = 0; i < FADE_BUF_LEN; i++)
    cos_fade[i] = arm_cos_f32((float32_t)i / (FADE_BUF_LEN - 1) * PI * 0.5f);

  XMC_DMA_LLI_t tmpl = {0};
  tmpl.control =
      gpdma_0_ch_1_config.control; // set first, it overwrites the bitfields
  tmpl.enable_interrupt = 1;
  tmpl.enable_src_linked_list = 1;
  tmpl.enable_dst_linked_list = 0;
  tmpl.block_size = BLOCK_LEN;
  tmpl.src_addr = (uint32_t)fade_buf[0];
  tmpl.dst_addr = 0x48018018UL;

  for (int i = 0; i < NUM_CARDS; i++) {
    cards[i] = tmpl;
    cards[i].llp = &cards[(i + 1) % NUM_CARDS]; // circular ring
  }

  XMC_DMA_CH_Disable(XMC_DMA0, 1);
  XMC_DMA_CH_SetLinkedListPointer(XMC_DMA0, 1, &cards[0]);
  NVIC_EnableIRQ(GPDMA0_0_IRQn);
  XMC_DMA_CH_Enable(XMC_DMA0, 1);
  XMC_CCU4_SLICE_StartTimer(CCU40_CC42);
}

void play_note(Note note) {
  release_note = false;
  next_note = (const uint16_t *)get_note(note);
}
void note_off() { release_note = true; }

// Interrupt when DMA finishes a block
void gpdma_0_ch_1_EventHandler() {
  XMC_DMA_LLI_t *next = (XMC_DMA_LLI_t *)(GPDMA0_CH1->LLP & ~3u);
  const uint16_t *next_n = next_note;

  if (next_n) {
    prev_note = curr_note;
    curr_note.root = next_n;
    curr_note.pos = 0;
    fade_prog = prev_note.root ? 0 : FADE_BUF_LEN;
    next_note = NULL;
  } else if (release_note && curr_note.root) {
    prev_note = curr_note;
    curr_note.pos = ATTACK_LEN + SUSTAIN_LEN;
    fade_prog = 0;
    release_note = false;
  }

  if (fade_prog < FADE_BUF_LEN) {
    const uint16_t *prev = nextBlock(&prev_note);
    const uint16_t *curr = nextBlock(&curr_note);
    for (int i = 0; i < BLOCK_LEN; i++) {
      uint32_t fade_byte = fade_prog + i;
      float32_t s = ((int32_t)prev[i] - DAC_ZERO) * cos_fade[fade_byte] +
                    ((int32_t)curr[i] - DAC_ZERO) *
                        cos_fade[FADE_BUF_LEN - 1 - fade_byte];
      // Convert the f32 mix to a 12-bit unsigned DAC value, offset by DAC zero
      fade_buf[next_fade_buf][i] = __USAT((int32_t)s + DAC_ZERO, 12);
    }
    fade_prog += BLOCK_LEN;
  } else {
    // No fade: widen this block's 16-bit samples to 32-bit for the DMA
    const uint16_t *curr = nextBlock(&curr_note);
    for (int i = 0; i < BLOCK_LEN; i++)
      fade_buf[next_fade_buf][i] = curr[i];
  }

  next->src_addr = (uint32_t)fade_buf[next_fade_buf];
  next_fade_buf = next_fade_buf == 0 ? 1 : 0;
}