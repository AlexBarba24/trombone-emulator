#include <stdint.h>

#ifndef LCD_H
#define LCD_H

#define ILI9488_BLACK   0x0000
#define ILI9488_WHITE   0xFFFF
#define ILI9488_RED     0xF800
#define ILI9488_GREEN   0x07E0
#define ILI9488_BLUE    0x001F
#define ILI9488_YELLOW  0xFFE0
#define MAIZE           0xf6c3U


void ILI9488_Init(void);

void fillScreen(uint16_t color);

void drawFastHLine(uint16_t x, uint16_t y, uint16_t width, uint16_t color);

void drawFastVLine(uint16_t x, uint16_t y, uint16_t width, uint16_t color);

void drawBitmap(const uint8_t *img, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);

#endif // LCD_H
