#ifndef LCD_CONTROL
#define LCD_CONTROL

#include "NoteDef.h"
#include <stdint.h>

void startNote(Note pitch, uint32_t time);

void updateNote(uint32_t time);

void endNote(uint32_t time);

void setTempo(uint16_t bpm);

#endif