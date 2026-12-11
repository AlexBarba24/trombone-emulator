#include "LCD_music.h"
#include "LCD.h"
#include "LCD_bitmaps.h"
#include "NoteDef.h"
#include "xmc_common.h"

static DisplayNote noteHistory[NOTE_SLOTS];
static uint8_t noteCount = 0;
static bool activeNote = false;

// draws the staff
void drawStaff(uint16_t x, uint16_t width, uint16_t color) {
  // divide 320 height into 64 parts
  const uint16_t spacing = 320 / 64;

  // draw 5 staff lones
  for (uint16_t i = 0; i < 5; i++) {
    uint16_t y = (25 + 5 * i) * spacing + Y_OFFSET;
    drawFastHLine(x, y, width, color);
  }
}

// draws stems of notes
void writeStem(bool stemUp, uint16_t x, uint16_t y, uint16_t color) {
  if (stemUp) {
    for (uint8_t i = 0; i < STEM_WIDTH; i++) { // on top half of staff
      drawFastVLine(x + HEAD_NOTE_WIDTH - 4 + i,
                    (y + HEAD_NOTE_HEIGHT / 2) - STEM_LENGTH, STEM_LENGTH,
                    color);
    }
  } else { // bottom half of staff
    for (uint8_t i = STEM_WIDTH; i > 0; i--) {
      drawFastVLine(x + i, (y + HEAD_NOTE_HEIGHT / 2), STEM_LENGTH, color);
    }
  }
}

// draws lines for notes above the staff (or below)
static void drawLedgerLines(uint16_t x, uint8_t position, uint16_t color) {
  const uint16_t ledgerWidth = HEAD_NOTE_WIDTH + 8;
  const uint16_t ledgerX = x - 4;

  // above
  for (int8_t i = 3; i >= (int8_t)position; i -= 2) {
    uint16_t y = 125 + (i - 5) * NOTE_Y_SPACING / 2 + Y_OFFSET;
    drawFastHLine(ledgerX, y, ledgerWidth, color);
  }

  // below
  for (int8_t j = 15; j <= (int8_t)position; j += 2) {
    uint16_t y = 125 + (j - 5) * NOTE_Y_SPACING / 2 + Y_OFFSET;
    drawFastHLine(ledgerX, y, ledgerWidth, color);
  }
}

// draws the flag bitmap in the correct position depending on top half / bottom
// half and number of flags

static void writeSingleFlag(bool stemUp, uint16_t x, uint16_t y, uint8_t i, uint16_t color) {
    const uint8_t flagSpacing = 18;
    if (stemUp) {
      drawBitmap(flag_up, x + HEAD_NOTE_WIDTH - 4, (y + HEAD_NOTE_HEIGHT / 2) - STEM_LENGTH + i * flagSpacing,FLAG_WIDTH, FLAG_HEIGHT, color);
    } else {
        drawBitmap(flag_down, x + STEM_WIDTH, (y + HEAD_NOTE_HEIGHT / 2) + STEM_LENGTH - FLAG_HEIGHT - i * flagSpacing, FLAG_WIDTH, FLAG_HEIGHT, color);
    }
}

static void writeFlag(bool stemUp, uint16_t x, uint16_t y, uint8_t count, uint16_t color) {
    for (uint8_t i = 0; i < count; i++) {
        writeSingleFlag(stemUp, x, y, i, color);
    }
}


// draws the dot bitmap for dotted notes
static void writeDot(uint16_t x, int16_t y, uint8_t position, uint16_t color) {
  int16_t dotY = y + (HEAD_NOTE_HEIGHT / 2) - (DOT_HEIGHT / 2);
  // keep dots in between lines
  if (position % 2 == 1) {
    dotY -= NOTE_Y_SPACING / 2;
  }
  drawBitmap(note_dot, x + HEAD_NOTE_WIDTH + 2, dotY, DOT_WIDTH, DOT_HEIGHT, color);
}

static const uint8_t *getNoteHead(uint8_t duration) {
    switch (duration) {
        case wholeNote:
            return whole_note;

        case halfNote:
            return half_note;

        default:
            return blank_note;
    }
}

static uint8_t getFlagCount(uint8_t duration) {
    switch (duration) {
        case sixteenthNote:
            return 2;
        case eighthNote:
            return 1;
        default:
            return 0;
    }
}

// draws the correct note depending on length of note
static void drawNote(const DisplayNote *note, uint8_t slot, uint16_t color) {
  uint16_t x = NOTE_START_X + slot * NOTE_X_SPACING;

  // a lot of these "random" numbers come from iterative testing to see what
  // looks good on the screen
  int16_t y = 125 + ((int16_t)note->position - 5) * NOTE_Y_SPACING / 2 - HEAD_NOTE_HEIGHT / 2 + Y_OFFSET;
  bool stemUp = (note->position > 9);
  drawLedgerLines(x, note->position, color == ILI9488_WHITE ? ILI9488_WHITE : ILI9488_BLACK);
  switch (note->duration) {
  case wholeNote:
    drawBitmap(whole_note, x, y, HEAD_NOTE_WIDTH, HEAD_NOTE_HEIGHT, color);
    break;
  case halfNote:
    drawBitmap(half_note, x, y, HEAD_NOTE_WIDTH, HEAD_NOTE_HEIGHT, color);
    writeStem(stemUp, x, y, color);
    break;
  case quarterNote:
    drawBitmap(blank_note, x, y, HEAD_NOTE_WIDTH, HEAD_NOTE_HEIGHT, color);
    writeStem(stemUp, x, y, color);
    break;
  case eighthNote:
    drawBitmap(blank_note, x, y, HEAD_NOTE_WIDTH, HEAD_NOTE_HEIGHT, color);
    writeStem(stemUp, x, y, color);
    writeFlag(stemUp, x, y, 1, color);
    break;
  case sixteenthNote:
    drawBitmap(blank_note, x, y, HEAD_NOTE_WIDTH, HEAD_NOTE_HEIGHT, color);
    writeStem(stemUp, x, y, color);
    writeFlag(stemUp, x, y, 2, color);
    break;
  default:
    break;
  }

  // draws flat bitmap on flat notes
  if (note->flat) {
    drawBitmap(flat_symbol, (x - FLAT_WIDTH - 2),
               (y + HEAD_NOTE_HEIGHT / 2 - 22), FLAT_WIDTH, FLAT_HEIGHT, color);
  }

  if (note->dotted) {
    writeDot(x, y, note->position, color);
  }
}

// clears screen of note history
static void eraseNoteHistory(void) {
  for (uint8_t i = 0; i < noteCount; i++) {
    drawNote(&noteHistory[i], i, ILI9488_WHITE);
  }
}

// redraws the note history (useful for  shifting)
static void redrawNoteHistory(void) {
    //restore staff
    drawStaff(10, 460, ILI9488_BLACK);

    //restore clef
    drawBitmap(bass_clef, 20, 130 + Y_OFFSET, BASS_CLEF_WIDTH, BASS_CLEF_HEIGHT, ILI9488_BLACK);

    //restore note history
    for (uint8_t i = 0; i < noteCount; i++) {
        uint16_t color = ILI9488_BLACK;

        if (activeNote && i == noteCount - 1) {
            color = ACTIVE_NOTE_COLOR;
        }
        drawNote(&noteHistory[i], i, color);
    }
}

// adds note in correct position depending on the note played.
void addNote(Note pitch, uint8_t duration, bool dotted) {
  uint8_t position;
  bool flat = false;

  switch (pitch) {
  case NOTE_FNAT_4:
    position = 0;
    break;
  case NOTE_ENAT_4:
    position = 1;
    break;
  case NOTE_EFLAT_4:
    position = 1;
    flat = true;
    break;
  case NOTE_DFLAT_4:
    position = 2;
    flat = true;
    break;
  case NOTE_DNAT_4:
    position = 2;
    break;
  case NOTE_CNAT_4:
    position = 3;
    break;
  case NOTE_BNAT_3:
    position = 4;
    break;
  case NOTE_BFLAT_3:
    position = 4;
    flat = true;
    break;
  case NOTE_ANAT_3:
    position = 5;
    break;
  case NOTE_AFLAT_3:
    position = 5;
    flat = true;
    break;
  case NOTE_GNAT_3:
    position = 6;
    break;
  case NOTE_GFLAT_3:
    position = 6;
    flat = true;
    break;
  case NOTE_FNAT_3:
    position = 7;
    break;
  case NOTE_ENAT_3:
    position = 8;
    break;
  case NOTE_EFLAT_3:
    position = 8;
    flat = true;
    break;
  case NOTE_DNAT_3:
    position = 9;
    break;
  case NOTE_DFLAT_3:
    position = 9;
    flat = true;
    break;
  case NOTE_CNAT_3:
    position = 10;
    break;
  case NOTE_BNAT_2:
    position = 11;
    break;
  case NOTE_BFLAT_2:
    position = 11;
    flat = true;
    break;
  case NOTE_ANAT_2:
    position = 12;
    break;
  case NOTE_AFLAT_2:
    position = 12;
    flat = true;
    break;
  case NOTE_GNAT_2:
    position = 13;
    break;
  case NOTE_GFLAT_2:
    position = 13;
    flat = true;
    break;
  case NOTE_FNAT_2:
    position = 14;
    break;

  default:
    return;
  }

  DisplayNote newNote = {.pitch = pitch, .position = position, .duration = duration,
                         .flat = flat, .dotted = dotted};
  
  activeNote = true;

  // logic for filling up note history then shifting when full
  if (noteCount < NOTE_SLOTS) {
    noteHistory[noteCount] = newNote;
    drawNote(&noteHistory[noteCount], noteCount, ACTIVE_NOTE_COLOR);
    noteCount++;
  } else {
    eraseNoteHistory();
    for (uint8_t i = 0; i < NOTE_SLOTS - 1; i++) {
      noteHistory[i] = noteHistory[i + 1];
    }
    noteHistory[NOTE_SLOTS - 1] = newNote;
    redrawNoteHistory();
  }
}

// for evolving the current note being played's duration.
void elapseNote(uint8_t duration, bool dotted) {
    if (noteCount == 0)
        return;
    uint8_t slot = noteCount - 1;
    DisplayNote *note = &noteHistory[slot];
    if (note->duration == duration && note->dotted == dotted) {
      return;
    }

    //calculate note position
    uint16_t x = NOTE_START_X + slot * NOTE_X_SPACING;
    int16_t y = 125 + ((int16_t)note->position - 5) * NOTE_Y_SPACING / 2 - HEAD_NOTE_HEIGHT / 2 + Y_OFFSET;
    bool stemUp = (note->position > 9);

    //compare old and new note components
    const uint8_t *oldHead = getNoteHead(note->duration);
    const uint8_t *newHead = getNoteHead(duration);
    uint8_t oldFlags = getFlagCount(note->duration);
    uint8_t newFlags = getFlagCount(duration);
    bool oldStem = (note->duration != wholeNote);
    bool newStem = (duration != wholeNote);
    bool erased = false;

    //erase head only if it changes
    if (oldHead != newHead) {
        drawBitmap(oldHead, x, y, HEAD_NOTE_WIDTH, HEAD_NOTE_HEIGHT, ILI9488_WHITE);
        erased = true;
    }

    //erase stem only if it is no longer needed
    if (oldStem && !newStem) {
        writeStem(stemUp, x, y, ILI9488_WHITE);
        erased = true;
    }

    //erase only unnecessary flags
    for (uint8_t i = newFlags; i < oldFlags; i++) {
        writeSingleFlag(stemUp, x, y, i, ILI9488_WHITE);
        erased = true;
    }

    //erase dot if no longer needed
    if (note->dotted && !dotted) {
        writeDot(x, y, note->position, ILI9488_WHITE);
        erased = true;
    }

    //draw any new components
    if (oldHead != newHead) {
        drawBitmap(newHead, x, y, HEAD_NOTE_WIDTH, HEAD_NOTE_HEIGHT, ACTIVE_NOTE_COLOR);
    }

    if (!oldStem && newStem) {
        writeStem(stemUp, x, y, ACTIVE_NOTE_COLOR);
    }

    for (uint8_t i = oldFlags; i < newFlags; i++) {
        writeSingleFlag(stemUp, x, y, i, ACTIVE_NOTE_COLOR);
    }

    if (!note->dotted && dotted) {
        writeDot(x, y, note->position, ACTIVE_NOTE_COLOR);
    }

    //update note history
    note->duration = duration;
    note->dotted = dotted;

    //repair overlapping components and staff lines
    if (erased) {
        if (x < 470) {
            uint16_t width = HEAD_NOTE_WIDTH + FLAG_WIDTH + DOT_WIDTH + 4;

            if (width > 470 - x){
              width = 470 - x;
            }

            for (uint8_t i = 0; i < 5; i++) {
                drawFastHLine(x, 125 + 25 * i + Y_OFFSET, width, ILI9488_BLACK);
            }
        }

        drawNote(note, slot, ACTIVE_NOTE_COLOR);
    }
}

//recolor the completed note black
void finishNote(void) {
    if (noteCount == 0 || !activeNote)
        return;
    activeNote = false;
    drawNote(&noteHistory[noteCount - 1],noteCount - 1, ILI9488_BLACK);
}