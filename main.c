#include "LCD.h"
#include "LCD_bitmaps.h"
#include "LCD_music.h"
#include "LCD_control.h"
#include "xmc_common.h"
#include "xmc_gpio.h"

static volatile uint32_t systemTime = 0;

void SysTick_Handler(void) {
    systemTime++;
}

static const XMC_GPIO_CONFIG_t button_config = {
    .mode = XMC_GPIO_MODE_INPUT_PULL_UP
};

int main(void) {

    // Initialize LCD
    ILI9488_Init();

    fillScreen(ILI9488_WHITE);

    drawStaff(10, 460, ILI9488_BLACK);

    drawBitmap(bass_clef, 20, 129, BASS_CLEF_WIDTH, BASS_CLEF_HEIGHT, ILI9488_BLACK);

    //pushbutton
    XMC_GPIO_Init(XMC_GPIO_PORT15, 13, &button_config);
    XMC_GPIO_EnableDigitalInput(XMC_GPIO_PORT15, 13);

    //1ms system timer
    SystemCoreClockUpdate();
    if (SysTick_Config(SystemCoreClock / 1000U) != 0) {
        while (1) {}
    }

  
    setTempo(120);

    bool pressed = false;
    bool prevPressed = false;

    while (1) {

        pressed = !XMC_GPIO_GetInput(XMC_GPIO_PORT15, 13);

        if (pressed && !prevPressed) {
            startNote(NOTE_FNAT_3, systemTime);
        }
        else if (pressed && prevPressed) {
            updateNote(systemTime);
        }
        else if (!pressed && prevPressed) {
            endNote(systemTime);
        }

        prevPressed = pressed;
    }
}