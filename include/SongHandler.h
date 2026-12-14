// Manages playing stored songs.

#ifndef SONGHANDLER_H
#define SONGHANDLER_H

#include <stdbool.h>
#include <stdint.h>

#include "NoteDef.h"

typedef enum {
  SONG_NONE = 0, // No song sentinel
  SONG_C_SCALE,
  SONG_ODE_TO_JOY,
  SONG_FIGHT_SONG,
  SONG_JINGLE_BELLS,
  SONG_TRIPPING_UPSTAIRS,
  SONG_VADER,
  SONG_STRESS_TEST
} SONG;

// Given a raw UART key value, returns true if this key represents a song key.
bool SongHandler_is_song_key(uint8_t val);

// Given a note, returns true if this note represents a song note.
bool SongHandler_is_song_note(Note note);

// Given a valid Song Note, returns the song associated with it.
SONG SongHandler_note_to_song(Note note);

void SongHandler_play_song(SONG song);

void SongHandler_stop_song(void);

void SongHandler_update(void);

#endif
