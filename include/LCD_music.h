#ifndef LCD_MUSIC
#define LCD_MUSIC

#include "NoteDef.h"
#include <stdbool.h>
#include <stdint.h>

// hand tested values that look the best
#define NOTE_START_X 104 // 100
#define NOTE_START_Y 77

#define NOTE_X_SPACING 65 // 45
#define NOTE_Y_SPACING 25
#define Y_OFFSET 35

#define STEM_LENGTH 75
#define STEM_WIDTH 3

#define NOTE_SLOTS 6 // 8
#define NOTE_POSITIONS 15

#define wholeNote 1
#define halfNote 2
#define quarterNote 4
#define eighthNote 8
#define sixteenthNote 16

#define ACTIVE_NOTE_COLOR 0x001F // blue RGB565

typedef struct {
  Note pitch;
  uint8_t position;
  uint8_t duration;
  bool flat;
  bool dotted;
} DisplayNote;

void drawStaff(uint16_t x, uint16_t width, uint16_t color);

void addNote(Note pitch, uint8_t duration, bool dotted);

void elapseNote(uint8_t duration, bool dotted);

void finishNote(void);

#endif // LCD_MUSIC