#include "LCD_UI.h"
#include "LCD.h"
#include <stdio.h>
#include <string.h>

//currently displayed banner text
static char previousText[41] = "";

//5x7 font
static const uint8_t font[26][7] = {
    {14,17,17,31,17,17,17}, // A
    {30,17,17,30,17,17,30}, // B
    {14,17,16,16,16,17,14}, // C
    {30,17,17,17,17,17,30}, // D
    {31,16,16,30,16,16,31}, // E
    {31,16,16,30,16,16,16}, // F
    {14,17,16,23,17,17,15}, // G
    {17,17,17,31,17,17,17}, // H
    {31, 4, 4, 4, 4, 4,31}, // I
    { 7, 2, 2, 2,18,18,12}, // J
    {17,18,20,24,20,18,17}, // K
    {16,16,16,16,16,16,31}, // L
    {17,27,21,21,17,17,17}, // M
    {17,25,21,19,17,17,17}, // N
    {14,17,17,17,17,17,14}, // O
    {30,17,17,30,16,16,16}, // P
    {14,17,17,17,21,18,13}, // Q
    {30,17,17,30,20,18,17}, // R
    {15,16,16,14, 1, 1,30}, // S
    {31, 4, 4, 4, 4, 4, 4}, // T
    {17,17,17,17,17,17,14}, // U
    {17,17,17,17,17,10, 4}, // V
    {17,17,17,21,21,21,10}, // W
    {17,17,10, 4,10,17,17}, // X
    {17,17,10, 4, 4, 4, 4}, // Y
    {31, 1, 2, 4, 8,16,31}  // Z
};

static const uint8_t colon[7] = {
    0,4,4,0,4,4,0
};

//mostly copied from Adafruit_GFX library, modified to use our drawBitmap function
//draws a single character at a given position, scale, and color
static void drawChar(char c, uint16_t x, uint16_t y, uint8_t scale, uint16_t color) {

    //a -> A
    if (c >= 'a' && c <= 'z')
        c -= 'a' - 'A';

    const uint8_t *glyph;

    if (c >= 'A' && c <= 'Z')
        glyph = font[c - 'A'];
    else if (c == ':')
        glyph = colon;
    else
        return;

    uint8_t width = 5 * scale;
    uint8_t height = 7 * scale;
    uint8_t bytesPerRow = (width + 7) / 8;
    uint8_t bitmap[42] = {0};
    //generate scaled bitmap
    for (uint8_t row = 0; row < height; row++) {
        for (uint8_t col = 0; col < width; col++) {
            if (glyph[row / scale] & (0x10 >> (col / scale))) {
                bitmap[row * bytesPerRow + col / 8]
                    |= 0x80 >> (col % 8);
            }
        }
    }

    drawBitmap(bitmap, x, y, width, height, color);
}


//draws a string of characters
void drawString(const char *text, uint16_t x, uint16_t y, uint8_t scale, uint16_t color) {
    if (scale == 0 || scale > 3)
        return;

    while (*text && x < 480) {
        drawChar(*text, x, y, scale, color);
        x += 6 * scale;
        text++;
    }
}


//draws the banner background
void drawBannerBackground(void) {
    for (uint16_t y = 0; y < BANNER_HEIGHT; y++) {
        drawFastHLine(0, y, 480, BANNER_COLOR);
    }
    previousText[0] = '\0';
}


//draws centered text within the banner
static void drawBannerText(const char *text, uint16_t color) {
    uint16_t length = strlen(text);
    if (length == 0)
        return;

    //reduce text size for longer titles
    uint8_t scale = (length > 26) ? 2 : 3;
    uint16_t width = (6 * length - 1) * scale;
    uint16_t height = 7 * scale;
    uint16_t x = (480 - width) / 2;
    uint16_t y = (BANNER_HEIGHT - height) / 2;

    drawString(text, x, y, scale, color);
}


//updates the banner text, very similar to note updating logic
void drawBanner(const char *text) {

    char newText[41];
    snprintf(newText, sizeof(newText), "%s", text);

    //ignore unchanged text
    if (strcmp(previousText, newText) == 0)
        return;
    //erase previous text
    drawBannerText(previousText, BANNER_COLOR);
    //draw new text
    drawBannerText(newText, ILI9488_WHITE);
    //save displayed text
    strcpy(previousText, newText);
}

//drawBanner("NOW PLAYING: <SONG NAME>")

// Song playback banner
void showSongBanner(const char *songName) {
    char text[41];
    snprintf(text, sizeof(text), "NOW PLAYING: %s", songName);
    drawBanner(text);
}