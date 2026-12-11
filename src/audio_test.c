#include "audio_test.h"
#include "NoteDef.h"
#include "XMC4700.h"
#include "audio.h"
#include "cy_utils.h"
#include "cybsp.h"
#include "stepper.h"
#include "xmc_common.h"
#include <stddef.h>
#include <stdint.h>

/* ---------- Tempo ---------- */
#define BEAT_MS 450 /* one quarter note */
#define GAP_MS 40   /* silence between notes so repeats are audible */

/* Durations in eighth notes */
#define E 1  /* eighth        */
#define Q 2  /* quarter       */
#define DQ 3 /* dotted quarter */
#define H 4  /* half          */

typedef struct {
  Note note; /* NOTE_NONE = rest */
  uint8_t eighths;
} SongNote;

/* ---------- Ode to Joy (Beethoven, 1824) ---------- */
static const SongNote ode_to_joy[] = {
    /* Phrase 1 */
    {NOTE_ENAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_FNAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_FNAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_ENAT_3, DQ},
    {NOTE_DNAT_3, E},
    {NOTE_DNAT_3, H},

    /* Phrase 2 */
    {NOTE_ENAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_FNAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_FNAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_DNAT_3, DQ},
    {NOTE_CNAT_3, E},
    {NOTE_CNAT_3, H},

    /* Phrase 3 */
    {NOTE_DNAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_ENAT_3, E},
    {NOTE_FNAT_3, E},
    {NOTE_ENAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_ENAT_3, E},
    {NOTE_FNAT_3, E},
    {NOTE_ENAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_GNAT_2, H},

    /* Phrase 4 */
    {NOTE_ENAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_FNAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_FNAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_CNAT_3, Q},
    {NOTE_DNAT_3, Q},
    {NOTE_ENAT_3, Q},
    {NOTE_DNAT_3, DQ},
    {NOTE_CNAT_3, E},
    {NOTE_CNAT_3, H},
};

static const SongNote hail_to_the_victors[] = {
    /* "Hail! to the victors valiant" */
    {NOTE_GNAT_3, H},
    {NOTE_ENAT_3, E},
    {NOTE_FNAT_3, E},
    {NOTE_GNAT_3, Q},
    {NOTE_ANAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_ENAT_3, H},

    /* "Hail! to the conqu'ring heroes" */
    {NOTE_GNAT_3, H},
    {NOTE_ENAT_3, E},
    {NOTE_FNAT_3, E},
    {NOTE_GNAT_3, Q},
    {NOTE_ANAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_DNAT_3, H},

    /* "Hail! Hail! to Michigan" */
    {NOTE_ANAT_3, H},
    {NOTE_BNAT_3, H},
    {NOTE_CNAT_4, Q},
    {NOTE_CNAT_4, Q},
    {NOTE_CNAT_4, Q},
    {NOTE_CNAT_4, Q},

    /* "the leaders and best!" */
    {NOTE_GNAT_3, Q},
    {NOTE_CNAT_4, Q},
    {NOTE_BNAT_3, Q},
    {NOTE_DNAT_4, Q},
    {NOTE_CNAT_4, H},

    /* Repeat: "...the champions of the West!" */
    {NOTE_GNAT_3, H},
    {NOTE_ENAT_3, E},
    {NOTE_FNAT_3, E},
    {NOTE_GNAT_3, Q},
    {NOTE_ANAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_ENAT_3, H},

    {NOTE_GNAT_3, H},
    {NOTE_ENAT_3, E},
    {NOTE_FNAT_3, E},
    {NOTE_GNAT_3, Q},
    {NOTE_ANAT_3, Q},
    {NOTE_GNAT_3, Q},
    {NOTE_DNAT_3, H},

    {NOTE_ANAT_3, H},
    {NOTE_BNAT_3, H},
    {NOTE_CNAT_4, Q},
    {NOTE_CNAT_4, Q},
    {NOTE_CNAT_4, Q},
    {NOTE_CNAT_4, Q},

    {NOTE_GNAT_3, Q},
    {NOTE_CNAT_4, Q},
    {NOTE_BNAT_3, Q},
    {NOTE_DNAT_4, Q},
    {NOTE_CNAT_4, H},
};

/* ---------- Helpers ---------- */
static void play_song(const SongNote *song, size_t len) {
  for (size_t i = 0; i < len; i++) {
    uint32_t total_ms = (uint32_t)song[i].eighths * BEAT_MS / 2;

    if (song[i].note == NOTE_NONE) {
      note_off();
      XMC_Delay(total_ms);
    } else {
      play_note(song[i].note);
      stepper_move_note(song[i].note);
      XMC_Delay(total_ms - GAP_MS);
      note_off();
      XMC_Delay(GAP_MS);
    }
  }
}

static void chromatic_sweep(uint32_t note_ms) {
  for (int n = NOTE_FNAT_2; n <= NOTE_FNAT_4; n++) {
    play_note((Note)n);
    stepper_move_note((Note)n);
    XMC_Delay(note_ms);
    note_off();
    XMC_Delay(GAP_MS);
  }
  for (int n = NOTE_FNAT_4 - 1; n >= NOTE_FNAT_2; n--) {
    play_note((Note)n);
    stepper_move_note((Note)n);
    XMC_Delay(note_ms);
    note_off();
    XMC_Delay(GAP_MS);
  }
}

static void stress_test() {
  for (int i = 0; i < 10; i++) {
    stepper_move_note(NOTE_BFLAT_2);
    XMC_Delay(GAP_MS);
    play_note(NOTE_BFLAT_2);
    XMC_Delay(260);
    note_off();
    stepper_move_note(NOTE_BNAT_2);
    XMC_Delay(GAP_MS);
    play_note(NOTE_BNAT_2);
    XMC_Delay(260);
    note_off();
  }
}

/* ---------- Test entry point ---------- */
void song_test(void) {
  // chromatic_sweep(250);
  // stress_test();
  // note_off();
  // XMC_Delay(1000);
  // play_note(NOTE_CNAT_3);
  // XMC_Delay(10000);
  // note_off();

  play_song(ode_to_joy, sizeof(ode_to_joy) / sizeof(ode_to_joy[0]));
  // play_song(hail_to_the_victors,
  //           sizeof(hail_to_the_victors) / sizeof(hail_to_the_victors[0]));
  // note_off();
}