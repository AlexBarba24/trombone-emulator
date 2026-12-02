// Tracks which Note is played, and how long.

#ifndef NOTETRACKER_H
#define NOTETRACKER_H

#include <stdint.h>

#include "NoteDef.h"

/**
 * @brief Initializes the NoteTracker.
 * 
 * @return `int` 0 if successful, otherwise error.
 */
int NoteTracker_init(void);

void NoteTracker_update(void);

// int is_note_being_played(void);

#endif
