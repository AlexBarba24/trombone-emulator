#include <stdint.h>

#ifndef LCD_H
#define LCD_H

// Initialize LCD hardware and display
void lcd_init(void);

// Fill the LCD with an RGB color
void lcd_fill_screen(uint8_t r, uint8_t g, uint8_t b);

#endif // LCD_H_fill