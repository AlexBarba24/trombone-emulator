
#include "LCD.h"

int main(void) {

  lcd_init();

  lcd_fill_screen(0x00, 0x00, 0xFF);

  while (1) {
  }
}
