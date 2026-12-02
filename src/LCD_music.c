#include "LCD_music.h"
#include "LCD.h"
#include "LCD_bitmaps.h"
#include "NoteDef.h"
#include "xmc_common.h"

static DisplayNote noteHistory[NOTE_SLOTS];
static uint8_t noteCount = 0;
// draws the staff
void drawStaff(uint16_t x, uint16_t width, uint16_t color) {
  // divide 320 height into 64 parts
  const uint16_t spacing = 320 / 64;

  // draw 5 staff lones
  for (uint16_t i = 0; i < 5; i++) {
    uint16_t y = (25 + 5 * i) * spacing;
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
    uint16_t y = 125 + (i - 5) * NOTE_Y_SPACING / 2;
    drawFastHLine(ledgerX, y, ledgerWidth, color);
  }

  // below
  for (int8_t j = 15; j <= (int8_t)position; j += 2) {
    uint16_t y = 125 + (j - 5) * NOTE_Y_SPACING / 2;
    drawFastHLine(ledgerX, y, ledgerWidth, color);
  }
}

// draws the flag bitmap in the correct position depending on top half / bottom
// half and number of flags
static void writeFlag(bool stemUp, uint16_t x, uint16_t y, uint8_t count,
                      uint16_t color) {
  const uint8_t flagSpacing = 18;
  for (uint8_t i = 0; i < count; i++) {
    if (stemUp) {
      drawBitmap(flag_up, x + HEAD_NOTE_WIDTH - 4,
                 (y + HEAD_NOTE_HEIGHT / 2) - STEM_LENGTH + i * flagSpacing,
                 FLAG_WIDTH, FLAG_HEIGHT, color);
    } else {
      drawBitmap(flag_down, x + STEM_WIDTH,
                 (y + HEAD_NOTE_HEIGHT / 2) + STEM_LENGTH - FLAG_HEIGHT -
                     i * flagSpacing,
                 FLAG_WIDTH, FLAG_HEIGHT, color);
    }
  }
}

// draws the dot bitmap for dotted notes
static void writeDot(uint16_t x, int16_t y, uint8_t position, uint16_t color) {
  int16_t dotY = y + (HEAD_NOTE_HEIGHT / 2) - (DOT_HEIGHT / 2);
  // keep dots in between lines
  if (position % 2 == 1) {
    dotY -= NOTE_Y_SPACING / 2;
  }
  drawBitmap(note_dot, x + HEAD_NOTE_WIDTH + 2, dotY, DOT_WIDTH, DOT_HEIGHT,
             color);
}

// draws the correct note depending on length of note
static void drawNote(const DisplayNote *note, uint8_t slot, uint16_t color) {
  uint16_t x = NOTE_START_X + slot * NOTE_X_SPACING;

  // a lot of these "random" numbers come from iterative testing to see what
  // looks good on the screen
  int16_t y = 125 + ((int16_t)note->position - 5) * NOTE_Y_SPACING / 2 -
              HEAD_NOTE_HEIGHT / 2;
  bool stemUp = (note->position > 9);
  drawLedgerLines(x, note->position, color);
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
  // restore staff
  drawStaff(10, 460, ILI9488_BLACK);
  // restore clef
  drawBitmap(bass_clef, 20, 130, BASS_CLEF_WIDTH, BASS_CLEF_HEIGHT,
             ILI9488_BLACK);
  // restore note history
  for (uint8_t i = 0; i < noteCount; i++) {
    drawNote(&noteHistory[i], i, ILI9488_BLACK);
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

  DisplayNote newNote = {.pitch = pitch,
                         .position = position,
                         .duration = duration,
                         .flat = flat,
                         .dotted = dotted};

  // logic for filling up note history then shifting when full
  if (noteCount < NOTE_SLOTS) {
    noteHistory[noteCount] = newNote;
    drawNote(&noteHistory[noteCount], noteCount, ILI9488_BLACK);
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
  // check than a note exists
  if (noteCount == 0)
    return;
  // only care about most recent note
  uint8_t slot = noteCount - 1;
  DisplayNote *note = &noteHistory[slot];
  // end if nothing has changed
  if (note->duration == duration && note->dotted == dotted)
    return;
  // erase old note
  drawNote(note, slot, ILI9488_WHITE);
  // update
  note->duration = duration;
  note->dotted = dotted;
  redrawNoteHistory();
}