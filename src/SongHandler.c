// Manages playing stored songs.

#include "SongHandler.h"
#include "LCD_control.h"
#include "NoteDef.h"
#include "TimeHandler.h"
#include "audio.h"
#include "stepper.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Stores data for a single note in a song, including the note to play and how
// long to play it.
typedef struct {
  Note note;
  uint32_t duration_on_ms;
  uint32_t duration_off_ms;
} SongNote;

#define SONG_NOTE(note_name, on_ms, off_ms)                                    \
  {.note = note_name, .duration_on_ms = on_ms, .duration_off_ms = off_ms}

#define DEFAULT_OFF_DURATION 50

#define CSCALE_QON_DUR 450
static const SongNote c_scale[] = {{.note = NOTE_CNAT_3,
                                    .duration_on_ms = 2 * CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_DNAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_ENAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_FNAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_GNAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_ANAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_BNAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_CNAT_4,
                                    .duration_on_ms = 2 * CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_BNAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_ANAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_GNAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_FNAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_ENAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_DNAT_3,
                                    .duration_on_ms = CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION},
                                   {.note = NOTE_CNAT_3,
                                    .duration_on_ms = 2 * CSCALE_QON_DUR,
                                    .duration_off_ms = DEFAULT_OFF_DURATION}};

#define ODETOJOY_QON_DUR 450
static const SongNote ode_to_joy[] = {
    {.note = NOTE_ENAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_ENAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_FNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_GNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_GNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_FNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_ENAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_DNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_CNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_CNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_DNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_ENAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_ENAT_3,
     .duration_on_ms = 1.5f * ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_DNAT_3,
     .duration_on_ms = 0.5f * ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_DNAT_3,
     .duration_on_ms = 2 * ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_ENAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_ENAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_FNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_GNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_GNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_FNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_ENAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_DNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_CNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_CNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_DNAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_ENAT_3,
     .duration_on_ms = ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_DNAT_3,
     .duration_on_ms = 1.5f * ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_CNAT_3,
     .duration_on_ms = 0.5f * ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION},
    {.note = NOTE_CNAT_3,
     .duration_on_ms = 2 * ODETOJOY_QON_DUR,
     .duration_off_ms = DEFAULT_OFF_DURATION}};

#define FIGHTSONG_QON_DUR 350
static const SongNote fight_song[] = {
    SONG_NOTE(NOTE_DNAT_3, 2 * FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_BFLAT_2, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_CNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_DNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_BFLAT_2, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_CNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_DNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_EFLAT_3, 2 * FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_CNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_DNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_EFLAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_CNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_DNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_EFLAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_FNAT_3, FIGHTSONG_QON_DUR * 2, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_GNAT_3, FIGHTSONG_QON_DUR * 1.5f, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_DNAT_3, FIGHTSONG_QON_DUR * 0.5f, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_DNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_EFLAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_BFLAT_2, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_CNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_DNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_FNAT_3, FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_DNAT_3, 1.5f * FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_CNAT_3, 0.5f * FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION),
    SONG_NOTE(NOTE_BFLAT_2, 2 * FIGHTSONG_QON_DUR, DEFAULT_OFF_DURATION)};

#define JINGLEBELL_QON_DUR 450
static const SongNote jingle_bells[] = {
  SONG_NOTE(GNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),

  SONG_NOTE(GNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),

  SONG_NOTE(GNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(BFLAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(EFLAT_3, 1.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(FNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, 2 * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),

  SONG_NOTE(AFLAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(AFLAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(AFLAT_3, 1.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(AFLAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(AFLAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, 1.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, 0.25f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, 0.25f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(BFLAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(BFLAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(GNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(FNAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION),
  SONG_NOTE(EFLAT_3, 0.5f * JINGLEBELL_QON_DUR, DEFAULT_OFF_DURATION)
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

  default:
    return false;
  }
}

bool SongHandler_is_song_note(Note n) {
  return SongHandler_is_song_key((uint8_t)n);
}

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
  const Note note = active_song[note_idx].note;

  // -- ADD CALLBACKS BELOW THIS LINE --
  play_note(note);
  stepper_move_note(note);
  startNote(note, period_start_timestamp);
}

static void invoke_notestop_callbacks() {
  // -- ADD CALLBACKS BELOW THIS LINE --
  note_off();
  endNote();
}

void SongHandler_play_song(SONG song) {
  if (song == SONG_NONE) {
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
  period_start_timestamp = TimeHandler_get_timestamp();
  invoke_notestart_callbacks();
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
    ++note_idx;

    // If we have no Notes left to play, the song is done.
    if (note_idx >= active_song_len) {
      SongHandler_stop_song();
      return;
    }

    // We are done waiting after the last note had been played.
    in_note_off_period = false;

    // We have more Notes left to play, start the next Note.
    period_start_timestamp = TimeHandler_get_timestamp();
    invoke_notestart_callbacks();
    return;
  }

  // If we are currently playing a note and we have passed the note on
  // duration.
  if (!in_note_off_period &&
      elapsed_period >= active_song[note_idx].duration_on_ms) {
    // We now start the waiting period for the Note.
    in_note_off_period = true;

    // Stop the Note that has been playing.
    invoke_notestop_callbacks();
    period_start_timestamp = TimeHandler_get_timestamp();
    return;
  }

  // No duration has been elapsed, continue playing the Note or staying in the
  // waiting duration
}
