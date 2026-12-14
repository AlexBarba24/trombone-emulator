// Manages playing stored songs.

#include "SongHandler.h"
#include "LCD_control.h"
#include "NoteDef.h"
#include "TimeHandler.h"
#include "audio.h"
#include "stepper.h"
#include "LCD_UI.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SONG_START_COOLDOWN_MS 1000
static uint32_t last_song_start_timestamp = 0;
#define HOLDTIME_THRESHOLD 50

// Stores data for a single note in a song, including the note to play and how
// long to play it.
typedef struct {
  Note note;
  uint32_t duration_on_ms;
  uint32_t duration_off_ms;
} SongNote;

#define HALFON_DUR 950
#define HALFOFF_DUR 50

#define QUARTON_DUR 450
#define QUARTOFF_DUR 50

#define EIGHTON_DUR 200
#define EIGHTOFF_DUR 50

#define SIXTNON_DUR 100
#define SIXTNOFF_DUR 25

#define DOTQUARTON_DUR 700
#define DOTQUARTOFF_DUR 50

#define DOTEIGHTON_DUR 350
#define DOTEIGHTOFF_DUR 25

#define SONG_NOTE(note_name, note_type) \
    {NOTE_##note_name, note_type##ON_DUR * (1.0f / TEMPO_MODIFIER), note_type##OFF_DUR * (1.0f / TEMPO_MODIFIER)}

#define TEMPO_MODIFIER 1.0f
static const SongNote c_scale[] = {
  SONG_NOTE(CNAT_3, HALF),
  SONG_NOTE(DNAT_3, QUART),
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(FNAT_3, QUART),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(ANAT_3, QUART),
  SONG_NOTE(BNAT_3, QUART),
  SONG_NOTE(CNAT_4, HALF),
  SONG_NOTE(BNAT_3, QUART),
  SONG_NOTE(ANAT_3, QUART),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(FNAT_3, QUART),
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(DNAT_3, QUART),
  SONG_NOTE(CNAT_3, HALF)
};
#undef TEMPO_MODIFIER

#define TEMPO_MODIFIER 1.15f
static const SongNote ode_to_joy[] = {
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(FNAT_3, QUART),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(FNAT_3, QUART),
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(DNAT_3, QUART),
  SONG_NOTE(CNAT_3, QUART),
  SONG_NOTE(CNAT_3, QUART),
  SONG_NOTE(DNAT_3, QUART),
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(ENAT_3, DOTQUART),
  SONG_NOTE(DNAT_3, EIGHT),
  SONG_NOTE(DNAT_3, HALF),
SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(FNAT_3, QUART),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(FNAT_3, QUART),
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(DNAT_3, QUART),
  SONG_NOTE(CNAT_3, QUART),
  SONG_NOTE(CNAT_3, QUART),
  SONG_NOTE(DNAT_3, QUART),
  SONG_NOTE(ENAT_3, QUART),
  SONG_NOTE(DNAT_3, DOTQUART),
  SONG_NOTE(CNAT_3, EIGHT),
  SONG_NOTE(CNAT_3, HALF),
  };
#undef TEMPO_MODIFIER

#define TEMPO_MODIFIER 1.25f
static const SongNote fight_song[] = {
    SONG_NOTE(CNAT_3, HALF),
    SONG_NOTE(AFLAT_2, QUART),
    SONG_NOTE(BFLAT_2, QUART),
    SONG_NOTE(CNAT_3, QUART),
    SONG_NOTE(AFLAT_2, QUART),
    SONG_NOTE(BFLAT_2, QUART),
    SONG_NOTE(CNAT_3, QUART),
    SONG_NOTE(DFLAT_3, HALF),
    SONG_NOTE(BFLAT_2, QUART),
    SONG_NOTE(CNAT_3, QUART),
    SONG_NOTE(DFLAT_3, QUART),
    SONG_NOTE(BFLAT_2, QUART),
    SONG_NOTE(CNAT_3, QUART),
    SONG_NOTE(DFLAT_3, QUART),
    SONG_NOTE(EFLAT_3, HALF),
    SONG_NOTE(FNAT_3, DOTQUART),
    SONG_NOTE(CNAT_3, EIGHT),
    SONG_NOTE(CNAT_3, QUART),
    SONG_NOTE(DFLAT_3, QUART),
    SONG_NOTE(AFLAT_2, QUART),
    SONG_NOTE(BFLAT_2, QUART),
    SONG_NOTE(CNAT_3, QUART),
    SONG_NOTE(EFLAT_3, QUART),
    SONG_NOTE(CNAT_3, DOTQUART),
    SONG_NOTE(BFLAT_2, EIGHT),
    SONG_NOTE(AFLAT_2, HALF)
  };
#undef TEMPO_MODIFIER

#define TEMPO_MODIFIER 1.0f
static const SongNote jingle_bells[] = {
  SONG_NOTE(GNAT_3, EIGHT),
  SONG_NOTE(GNAT_3, EIGHT),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(GNAT_3, EIGHT),
  SONG_NOTE(GNAT_3, EIGHT),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(GNAT_3, EIGHT),
  SONG_NOTE(BFLAT_3, EIGHT),
  SONG_NOTE(EFLAT_3, DOTEIGHT),
  SONG_NOTE(FNAT_3, SIXTN),
  SONG_NOTE(GNAT_3, HALF),
  SONG_NOTE(AFLAT_3, EIGHT),
  SONG_NOTE(AFLAT_3, EIGHT),
  SONG_NOTE(AFLAT_3, DOTEIGHT),
  SONG_NOTE(AFLAT_3, SIXTN),
  SONG_NOTE(AFLAT_3, EIGHT),
  SONG_NOTE(GNAT_3, EIGHT),
  SONG_NOTE(GNAT_3, EIGHT),
  SONG_NOTE(GNAT_3, SIXTN),
  SONG_NOTE(GNAT_3, SIXTN),
  SONG_NOTE(BFLAT_3, EIGHT),
  SONG_NOTE(BFLAT_3, EIGHT),
  SONG_NOTE(AFLAT_3, EIGHT),
  SONG_NOTE(FNAT_3, EIGHT),
  SONG_NOTE(EFLAT_3, QUART),
};
#undef TEMPO_MODIFIER

#define TEMPO_MODIFIER 1.15f
static const SongNote tripping_upstairs[] = {
    SONG_NOTE(AFLAT_3, QUART),
    SONG_NOTE(GFLAT_3, EIGHT),
    SONG_NOTE(FNAT_3, EIGHT),
    SONG_NOTE(AFLAT_3, EIGHT),
    SONG_NOTE(DFLAT_4, EIGHT),
    SONG_NOTE(GFLAT_3, EIGHT),
    SONG_NOTE(BFLAT_3, EIGHT),
    SONG_NOTE(DFLAT_4, EIGHT),
    SONG_NOTE(FNAT_3, EIGHT),
    SONG_NOTE(AFLAT_3, EIGHT),
    SONG_NOTE(DFLAT_4, EIGHT),
    SONG_NOTE(FNAT_4, EIGHT),
    SONG_NOTE(EFLAT_4, EIGHT),
    SONG_NOTE(DFLAT_4, EIGHT),
    SONG_NOTE(CNAT_4, EIGHT),
    SONG_NOTE(BFLAT_3, EIGHT),
    SONG_NOTE(CNAT_4, EIGHT),
    SONG_NOTE(AFLAT_3, EIGHT),
    SONG_NOTE(BFLAT_3, EIGHT),
    SONG_NOTE(CNAT_4, EIGHT),
    SONG_NOTE(DFLAT_4, EIGHT),
    SONG_NOTE(FNAT_4, EIGHT),
    SONG_NOTE(EFLAT_4, EIGHT),
    SONG_NOTE(DFLAT_4, QUART),
};
#undef TEMPO_MODIFIER

#define TEMPO_MODIFIER 1.0f
static const SongNote vader[] = 
{
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(EFLAT_3, DOTEIGHT),
  SONG_NOTE(BFLAT_3, SIXTN),
    SONG_NOTE(GNAT_3, QUART),
  SONG_NOTE(EFLAT_3, DOTEIGHT),
  SONG_NOTE(BFLAT_3, SIXTN),
  SONG_NOTE(GNAT_3, HALF),
  SONG_NOTE(DNAT_4, QUART),
  SONG_NOTE(DNAT_4, QUART),
  SONG_NOTE(DNAT_4, QUART),
  SONG_NOTE(EFLAT_4, DOTEIGHT),
  SONG_NOTE(BFLAT_3, SIXTN),
  SONG_NOTE(GFLAT_3, QUART),
  SONG_NOTE(EFLAT_3, DOTEIGHT),
  SONG_NOTE(BFLAT_3, SIXTN),
  SONG_NOTE(GNAT_3, HALF)
};
#undef TEMPO_MODIFIER

// #define TEMPO_MODIFIER 1.0f
// const SongNote stress_test[] = 
// {
//   SONG_NOTE(BFLAT_2, SIXTN),
//   SONG_NOTE(ANAT_2, SIXTN),
//   SONG_NOTE(AFLAT_2, SIXTN),
//   SONG_NOTE(GNAT_2, SIXTN),
//   SONG_NOTE(GFLAT_2, SIXTN),
//   SONG_NOTE(FNAT_2, SIXTN),
//   SONG_NOTE(GFLAT_2, SIXTN),
//   SONG_NOTE(GNAT_2, SIXTN),
//   SONG_NOTE(AFLAT_2, SIXTN),
//   SONG_NOTE(ANAT_2, SIXTN),
//   SONG_NOTE(BFLAT_2, SIXTN)
// };
// #undef TEMPO_MODIFIER

static const char* get_song_name(SONG song)
{
  switch(song)
  {
    case SONG_C_SCALE: return "C SCALE";
    case SONG_ODE_TO_JOY: return "Ode to Joy";
    case SONG_FIGHT_SONG: return "The Victors";
    case SONG_JINGLE_BELLS: return "Jingle Bells";
    case SONG_TRIPPING_UPSTAIRS: return "Tripping Upstairs";
    case SONG_VADER: return "Imperial March"; 
    default: return "Unknown Song";
  }

}
  
// Song that is actively playing, pointer to the array of SongNotes that
// represent this song. NULL if no song is being played.
static const SongNote *active_song = NULL;

// Length in note count of the actively played song. This represents the size of
// the Note array of the Song.
static uint32_t active_song_len = 0;

// Index into the active song's array of the Note that is currently being
// played.
static uint32_t note_idx = 0;

// Timestamp when the current period (note on period or note wait period)
// started.
static uint32_t period_start_timestamp = 0;

// If we are playing a song but are in a period where a played note is in its
// off duration.
static bool in_note_off_period = false;

bool SongHandler_is_song_key(uint8_t val) {
  switch (val) {
  case (uint8_t)NOTE_FNAT_5:
    return true;

  case (uint8_t)NOTE_GNAT_5:
    return true;

  case (uint8_t)NOTE_ANAT_5:
    return true;

  case (uint8_t)NOTE_BNAT_5:
    return true;

  case (uint8_t)NOTE_CNAT_6:
    return true;

  case (uint8_t)NOTE_DNAT_6:
    return true;

  default:
    return false;
  }
}

bool SongHandler_is_song_note(Note n) {
  return SongHandler_is_song_key((uint8_t)n);
}

static bool song_note_invoked = false;

SONG SongHandler_note_to_song(Note note) {
  switch (note) {
  case NOTE_FNAT_5:
    return SONG_C_SCALE;
  case NOTE_GNAT_5:
    return SONG_ODE_TO_JOY;
  case NOTE_ANAT_5:
    return SONG_FIGHT_SONG;
  case NOTE_BNAT_5:
    return SONG_JINGLE_BELLS;
  case NOTE_CNAT_6:
    return SONG_TRIPPING_UPSTAIRS;
  case NOTE_DNAT_6:
    return SONG_VADER;
  default:
    return SONG_NONE;
  }
}

// Temp function stubs to silence errors
// extern void play_note(Note note);
// extern void stepper_move_note(Note note);
// extern void startNote(Note note, uint32_t start_timestamp);
// extern void note_off();
// extern void endNote();

static void invoke_notestart_callbacks() {

  if (active_song[note_idx].duration_on_ms < HOLDTIME_THRESHOLD) {
        return;
    }

  song_note_invoked = true;

  const Note note = active_song[note_idx].note;

  // -- ADD CALLBACKS BELOW THIS LINE --
  play_note(note);
  stepper_move_note(note);
  startNote(note, period_start_timestamp);
}

static void invoke_notestop_callbacks() {

  if (!song_note_invoked) {
        return;
    }

  song_note_invoked = false;
  
  // -- ADD CALLBACKS BELOW THIS LINE --
  note_off();
  endNote();
}

void SongHandler_play_song(SONG song) {
  if (song == SONG_NONE) {
    return;
  }

  const uint32_t now = TimeHandler_get_timestamp();

  if(TimeHandler_calc_interval(last_song_start_timestamp, now) < 
      SONG_START_COOLDOWN_MS)
  {
    return;
  }

  if (active_song != NULL) {
    SongHandler_stop_song();
  }


  switch (song) {
  case SONG_C_SCALE:

    active_song = c_scale;
    active_song_len = sizeof(c_scale) / sizeof(c_scale[0]);
    break;

  case SONG_ODE_TO_JOY:

    active_song = ode_to_joy;
    active_song_len = sizeof(ode_to_joy) / sizeof(ode_to_joy[0]);
    break;

  case SONG_FIGHT_SONG:

    active_song = fight_song;
    active_song_len = sizeof(fight_song) / sizeof(fight_song[0]);
    break;

  case SONG_JINGLE_BELLS:
    
    active_song = jingle_bells;
    active_song_len = sizeof(jingle_bells) / sizeof(jingle_bells[0]);
    break;

  case SONG_TRIPPING_UPSTAIRS:

    active_song = tripping_upstairs;
    active_song_len = sizeof(tripping_upstairs) / sizeof(tripping_upstairs[0]);
    break;

  case SONG_VADER:

    active_song = vader;
    active_song_len = sizeof(vader) / sizeof(vader[0]);
    break;

  default:
    break;
  }

  // Make sure an active song was selected.
  if (active_song == NULL) {
    return;
  }

  note_idx = 0;
  in_note_off_period = false;

  // Start playing the first note.
  period_start_timestamp = now;
  last_song_start_timestamp = now;
  invoke_notestart_callbacks();
  showSongBanner(get_song_name(song));
}

void SongHandler_stop_song(void) {
  // No song is being played.
  if (active_song == NULL) {
    return;
  }

  // If we are not in a waiting period, there is a Note currently being
  // played that we need to stop.
  if (!in_note_off_period) {
    invoke_notestop_callbacks();
  }

  // showSongBanner("");
  drawBanner("");

  active_song = NULL;
  active_song_len = 0;
  note_idx = 0;
}


void SongHandler_update(void) {
  if (active_song == NULL) {
    return;
  }

  // Calculate the elapsed duration of the currently played note.
  const uint32_t elapsed_period = TimeHandler_calc_interval(
      period_start_timestamp, TimeHandler_get_timestamp());

  // If we are in a waiting period after a note has been played and we
  // have passed the waiting duration
  if (in_note_off_period &&
      elapsed_period >= active_song[note_idx].duration_off_ms) {

    period_start_timestamp += active_song[note_idx].duration_off_ms;
    ++note_idx;

    // If we have no Notes left to play, the song is done.
    if (note_idx >= active_song_len) {
      SongHandler_stop_song();
      return;
    }

    // We are done waiting after the last note had been played.
    in_note_off_period = false;

    // We have more Notes left to play, start the next Note.

    // period_start_timestamp = TimeHandler_get_timestamp();

    invoke_notestart_callbacks();
  
  }

  // If we are currently playing a note and we have passed the note on
  // duration.
  if (!in_note_off_period &&
      elapsed_period >= active_song[note_idx].duration_on_ms) {
    // We now start the waiting period for the Note.
    in_note_off_period = true;

    // Stop the Note that has been playing.
    invoke_notestop_callbacks();
    period_start_timestamp += active_song[note_idx].duration_on_ms;
    // period_start_timestamp = TimeHandler_get_timestamp();
    return;
  }

  // No duration has been elapsed, continue playing the Note or staying in the
  // waiting duration
}
