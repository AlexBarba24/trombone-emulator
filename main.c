#include "LCD.h"
#include "LCD_UI.h"
#include "LCD_bitmaps.h"
#include "LCD_control.h"
#include "LCD_music.h"
#include "NoteDef.h"
#include "NoteTracker.h"
#include "SongHandler.h"
#include "TimeHandler.h"
#include "cy_utils.h"
#include "cybsp.h"
#include "xmc_common.h"
#include "xmc_gpio.h"

#include "NoteTracker.h"
#include "TimeHandler.h"

#include "audio.h"
#include "stepper.h"

  int main(void) {

  // Initialize generated peripheral configurations
  cybsp_init();

  NVIC_SetPriority(CCU40_2_IRQn, 10U);
  NVIC_EnableIRQ(CCU40_2_IRQn);
  disable_stepper();
  audioInit();

  // Initialize LCD
  ILI9488_Init();
  fillScreen(ILI9488_WHITE);
  drawStaff(10, 460, ILI9488_BLACK);
  drawBitmap(bass_clef, 20, 130 + Y_OFFSET, BASS_CLEF_WIDTH, BASS_CLEF_HEIGHT,
             ILI9488_BLACK);
  drawBannerBackground();
  // drawString("Ode to Joy", 150, 30, 3, 0xf6c3U);
  // drawString("Ode to Joy", 150, 30, 3, 0xf6c3U);
  // showSongBanner("Ode to Joy");
  // drawString("", 0, 0, 0, 0);
  drawBanner("");
  setTempo(155);

  // Enable interrupts after LCD initialization
  TimeHandler_init();
  NoteTracker_init();

  while (1) {
    NoteTracker_update();
    SongHandler_update();
    updateNote();
  }
}
