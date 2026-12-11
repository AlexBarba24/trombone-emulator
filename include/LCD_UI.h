#ifndef LCD_UI_H
#define LCD_UI_H

#include <stdint.h>

#define BANNER_HEIGHT 70
#define BANNER_COLOR 0x0874 // dark blue

void drawString(const char *text, uint16_t x, uint16_t y, uint8_t scale,
                uint16_t color);

void drawBannerBackground(void);
void drawBanner(const char *text);

void showSongBanner(const char *songName);

#endif