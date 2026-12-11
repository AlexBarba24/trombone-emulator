#include "LCD.h"
#include "cy_utils.h"
#include "cybsp.h"
#include "xmc_common.h"
#include "xmc_gpio.h"
#include "xmc_spi.h"

//standard gpio configs
static const XMC_GPIO_CONFIG_t lcd_gpio_config = {
    .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL,
    .output_level = XMC_GPIO_OUTPUT_LEVEL_HIGH};

static const XMC_GPIO_CONFIG_t spi_pin_config = {
    .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL_ALT2,
    .output_level = XMC_GPIO_OUTPUT_LEVEL_LOW};

static const XMC_SPI_CH_CONFIG_t lcd_spi_config = {
    .baudrate = 10000000U,
    .bus_mode = XMC_SPI_CH_BUS_MODE_MASTER,
    .selo_inversion = XMC_SPI_CH_SLAVE_SEL_INV_TO_MSLS,
    .parity_mode = XMC_USIC_CH_PARITY_MODE_NONE,
    .normal_divider_mode = false};

static void lcd_gpio_init(void) {
  XMC_GPIO_Init(XMC_GPIO_PORT0, 2, &lcd_gpio_config); // CS
  XMC_GPIO_Init(XMC_GPIO_PORT0, 3, &lcd_gpio_config); // DC
  XMC_GPIO_Init(XMC_GPIO_PORT0, 4, &lcd_gpio_config); // RESET
}

static void lcd_spi_pins_init(void) {
  XMC_GPIO_Init(XMC_GPIO_PORT0, 1, &spi_pin_config); // MOSI
  // XMC_GPIO_Init(XMC_GPIO_PORT0, 0, &spi_pin_config);  // MISO
  XMC_GPIO_Init(XMC_GPIO_PORT0, 10, &spi_pin_config); // SCLK
}
//from library
static void lcd_spi_init(void) {
  // Initialize USIC1 Channel 1
  XMC_SPI_CH_Init(XMC_SPI1_CH1, &lcd_spi_config);
  // Configure 8-bit transfers, MSB first
  XMC_SPI_CH_SetWordLength(XMC_SPI1_CH1, 8);
  XMC_SPI_CH_SetFrameLength(XMC_SPI1_CH1, 8);
  XMC_SPI_CH_SetBitOrderMsbFirst(XMC_SPI1_CH1);
  // Configure SPI mode 0 (clock idle LOW)
  XMC_SPI_CH_ConfigureShiftClockOutput(XMC_SPI1_CH1, XMC_SPI_CH_BRG_SHIFT_CLOCK_PASSIVE_LEVEL_0_DELAY_DISABLED,
      XMC_SPI_CH_BRG_SHIFT_CLOCK_OUTPUT_SCLK);
  // Start SPI operation
  XMC_SPI_CH_Start(XMC_SPI1_CH1);
}

//from library
static void lcd_reset(void) {
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 4);
  XMC_Delay(20);
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 4);
  XMC_Delay(120);
}

//from library
static void lcd_spi_write(uint8_t data) {
  XMC_SPI_CH_ClearStatusFlag(XMC_SPI1_CH1, XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION);
  XMC_SPI_CH_Transmit(XMC_SPI1_CH1, data, XMC_SPI_CH_MODE_STANDARD);
  while ((XMC_SPI_CH_GetStatusFlag(XMC_SPI1_CH1) & XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION) == 0U) {
  }
}

//from library
static void ILI9488_SendCommand(uint8_t command) {
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 3); // DC LOW
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 2); // CS LOW
  lcd_spi_write(command);
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2); // CS HIGH
}

//from library
static void ILI9488_SendData(uint8_t data) {
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3); // DC HIGH
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 2);  // CS LOW
  lcd_spi_write(data);
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2); // CS HIGH
}

//from library
static void rgb565ToRGB(uint16_t color, uint8_t *r, uint8_t *g, uint8_t *b) {

    *r = (color >> 8) & 0xF8;
    *g = (color >> 3) & 0xFC;
    *b = (color << 3) & 0xF8;
    *r |= *r >> 5;
    *g |= *g >> 6;
    *b |= *b >> 5;
}

//from library
void fillScreen(uint16_t color) {

  uint8_t r, g, b;
  rgb565ToRGB(color, &r, &g, &b);
  // Column range: 0 to 319 (0x013F)
  ILI9488_SendCommand(0x2B);
  ILI9488_SendData(0x00);
  ILI9488_SendData(0x00);
  ILI9488_SendData(0x01);
  ILI9488_SendData(0x3F);

  // Row range: 0 to 479 (0x01DF)
  ILI9488_SendCommand(0x2A);
  ILI9488_SendData(0x00);
  ILI9488_SendData(0x00);
  ILI9488_SendData(0x01);
  ILI9488_SendData(0xDF);

  // Begin writing pixel data
  ILI9488_SendCommand(0x2C);

  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3); // DC = data
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 2);  // CS = LOW

  for (uint32_t i = 0; i < 320UL * 480UL; i++) {
    lcd_spi_write(r);
    lcd_spi_write(g);
    lcd_spi_write(b);
  }

  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2);
}

//from library
void ILI9488_Init(void) {
  lcd_gpio_init();
  lcd_spi_pins_init();
  lcd_spi_init();
  // Deselect LCD
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2);

  // Hardware reset
  lcd_reset();

  ILI9488_SendCommand(0xE0);
  ILI9488_SendData(0x00);
  ILI9488_SendData(0x03);
  ILI9488_SendData(0x09);
  ILI9488_SendData(0x08);
  ILI9488_SendData(0x16);
  ILI9488_SendData(0x0A);
  ILI9488_SendData(0x3F);
  ILI9488_SendData(0x78);
  ILI9488_SendData(0x4C);
  ILI9488_SendData(0x09);
  ILI9488_SendData(0x0A);
  ILI9488_SendData(0x08);
  ILI9488_SendData(0x16);
  ILI9488_SendData(0x1A);
  ILI9488_SendData(0x0F);

  ILI9488_SendCommand(0XE1);
  ILI9488_SendData(0x00);
  ILI9488_SendData(0x16);
  ILI9488_SendData(0x19);
  ILI9488_SendData(0x03);
  ILI9488_SendData(0x0F);
  ILI9488_SendData(0x05);
  ILI9488_SendData(0x32);
  ILI9488_SendData(0x45);
  ILI9488_SendData(0x46);
  ILI9488_SendData(0x04);
  ILI9488_SendData(0x0E);
  ILI9488_SendData(0x0D);
  ILI9488_SendData(0x35);
  ILI9488_SendData(0x37);
  ILI9488_SendData(0x0F);

  ILI9488_SendCommand(0XC0); // Power Control 1
  ILI9488_SendData(0x17);    // Vreg1out
  ILI9488_SendData(0x15);    // Verg2out

  ILI9488_SendCommand(0xC1); // Power Control 2
  ILI9488_SendData(0x41);    // VGH,VGL

  ILI9488_SendCommand(0xC5); // Power Control 3
  ILI9488_SendData(0x00);
  ILI9488_SendData(0x12); // Vcom
  ILI9488_SendData(0x80);

  ILI9488_SendCommand(0x36); // Memory Access
  ILI9488_SendData(0x28);

  ILI9488_SendCommand(0x3A); // Interface Pixel Format
  ILI9488_SendData(0x66);    // 18 bit

  ILI9488_SendCommand(0XB0); // Interface Mode Control
  ILI9488_SendData(0x80);    // SDO NOT USE

  ILI9488_SendCommand(0xB1); // Frame rate
  ILI9488_SendData(0xA0);    // 60Hz

  ILI9488_SendCommand(0xB4); // Display Inversion Control
  ILI9488_SendData(0x02);    // 2-dot

  ILI9488_SendCommand(0XB6); // Display Function Control  RGB/MCU Interface Control

  ILI9488_SendData(0x02); // MCU
  ILI9488_SendData(0x02); // Source,Gate scan dieection

  ILI9488_SendCommand(0XE9); // Set Image Functio
  ILI9488_SendData(0x00);    // Disable 24 bit data

  ILI9488_SendCommand(0xF7); // Adjust Control
  ILI9488_SendData(0xA9);
  ILI9488_SendData(0x51);
  ILI9488_SendData(0x2C);
  ILI9488_SendData(0x82); // D7 stream, loose

  ILI9488_SendCommand(0x11); // Exit Sleep

  XMC_Delay(120);

  ILI9488_SendCommand(0x29); // Display on
}

//from library
static void setAddrWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  // Set column range
  ILI9488_SendCommand(0x2A);
  ILI9488_SendData(x0 >> 8);
  ILI9488_SendData(x0 & 0xFF);
  ILI9488_SendData(x1 >> 8);
  ILI9488_SendData(x1 & 0xFF);

  // Set row range
  ILI9488_SendCommand(0x2B);
  ILI9488_SendData(y0 >> 8);
  ILI9488_SendData(y0 & 0xFF);
  ILI9488_SendData(y1 >> 8);
  ILI9488_SendData(y1 & 0xFF);

  // Begin memory write
  ILI9488_SendCommand(0x2C);
}

//from library
void drawFastHLine(uint16_t x, uint16_t y, uint16_t width, uint16_t color) {
    uint8_t r, g, b;
    rgb565ToRGB(color, &r, &g, &b);
    //boundries
    if (y < 0 || y >= 320 || width <= 0)
        return;
    if (x < 0) {
        width += x;
        x = 0;
    }
    if (x >= 480 || width <= 0)
        return;
    if (width > 480 - x) {
        width = 480 - x;
    }


    setAddrWindow(x, y, x + width - 1, y);
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3);
    XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 2);
    for (int16_t i = 0; i < width; i++) {
        lcd_spi_write(r);
        lcd_spi_write(g);
        lcd_spi_write(b);
    }
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2);
}

//from library
void drawFastVLine(uint16_t x, uint16_t y, uint16_t height, uint16_t color) {
    uint8_t r, g, b;
    rgb565ToRGB(color, &r, &g, &b);
    // Landscape bounds (480 x 320)
    if (x < 0 || x >= 480 || height <= 0)
        return;
    if (y < 0) {
        height += y;
        y = 0;
    }
    if (y >= 320 || height <= 0)
        return;
    if (height > 320 - y){
        height = 320 - y;
    }

    setAddrWindow(x, y, x, y + height - 1);
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3);
    XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 2);
    for (int16_t i = 0; i < height; i++) {
        lcd_spi_write(r);
        lcd_spi_write(g);
        lcd_spi_write(b);
    }
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2);
} // drawFastVLine

//from library
void drawBitmap(const uint8_t *img, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color) {

    //screen boundaries
    if (img == NULL || x >= 480 || y >= 320 || width == 0 || height == 0)
        return;
    //pad rows to bytes
    uint16_t bytesPerRow = (width + 7U) / 8U;
    //clip to boundries
    uint16_t visibleW = (width > 480 - x) ? 480 - x : width;
    uint16_t visibleH = (height > 320 - y) ? 320 - y : height;

    for (uint16_t row = 0; row < visibleH; row++) {
        uint16_t col = 0;
        while (col < visibleW) {
            uint32_t index = (uint32_t)row * bytesPerRow + col / 8;
            uint8_t mask = 0x80U >> (col % 8);
            // Skip transparent pixels
            if (!(img[index] & mask)) {
                col++;
                continue;
            }

            //find consecutive set pixels
            uint16_t start = col;
            while (col < visibleW) {
                index = (uint32_t)row * bytesPerRow + col / 8;
                mask = 0x80U >> (col % 8);
                if (!(img[index] & mask))
                    break;
                col++;
            }
            drawFastHLine(x + start, y + row, col - start, color);
        }
    }
}

