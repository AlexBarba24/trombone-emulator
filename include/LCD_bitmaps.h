
#ifndef LCD_BITMAPS_H
#define LCD_BITMAPS_H

#include <stdint.h>

// Bass clef
#define BASS_CLEF_WIDTH  72
#define BASS_CLEF_HEIGHT 80

#define HEAD_NOTE_WIDTH 32
#define HEAD_NOTE_HEIGHT 24

#define FLAG_WIDTH   20
#define FLAG_HEIGHT  48

#define DOT_WIDTH   8
#define DOT_HEIGHT  8

#define FLAT_WIDTH   12
#define FLAT_HEIGHT  32


extern const uint8_t bass_clef[];

extern const uint8_t blank_note[];

extern const uint8_t whole_note[]; 

extern const uint8_t half_note[];

extern const uint8_t flag_up[];

extern const uint8_t flag_down[];

extern const uint8_t note_dot[];

extern const uint8_t flat_symbol[];

#endif // LCD_BITMAPS_H
