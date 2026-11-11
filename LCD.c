#include "LCD.h"
#include "cy_utils.h"
#include "cybsp.h"
#include "xmc_common.h"
#include "xmc_gpio.h"
#include "xmc_spi.h"

static const XMC_GPIO_CONFIG_t lcd_gpio_config = {
    .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL,
    .output_level = XMC_GPIO_OUTPUT_LEVEL_HIGH};

static const XMC_GPIO_CONFIG_t spi_pin_config = {
    .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL_ALT2,
    .output_level = XMC_GPIO_OUTPUT_LEVEL_LOW};

static const XMC_SPI_CH_CONFIG_t lcd_spi_config = {
    .baudrate = 1000000U,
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

static void lcd_spi_init(void) {
  // Initialize USIC1 Channel 1
  XMC_SPI_CH_Init(XMC_SPI1_CH1, &lcd_spi_config);
  // Configure 8-bit transfers, MSB first
  XMC_SPI_CH_SetWordLength(XMC_SPI1_CH1, 8);
  XMC_SPI_CH_SetFrameLength(XMC_SPI1_CH1, 8);
  XMC_SPI_CH_SetBitOrderMsbFirst(XMC_SPI1_CH1);
  // Configure SPI mode 0 (clock idle LOW)
  XMC_SPI_CH_ConfigureShiftClockOutput(
      XMC_SPI1_CH1, XMC_SPI_CH_BRG_SHIFT_CLOCK_PASSIVE_LEVEL_0_DELAY_DISABLED,
      XMC_SPI_CH_BRG_SHIFT_CLOCK_OUTPUT_SCLK);
  // Start SPI operation
  XMC_SPI_CH_Start(XMC_SPI1_CH1);
}

static void lcd_reset(void) {
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 4);
  XMC_Delay(20);
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 4);
  XMC_Delay(120);
}

static void lcd_spi_write(uint8_t data) {
  XMC_SPI_CH_ClearStatusFlag(XMC_SPI1_CH1,
                             XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION);
  XMC_SPI_CH_Transmit(XMC_SPI1_CH1, data, XMC_SPI_CH_MODE_STANDARD);
  while ((XMC_SPI_CH_GetStatusFlag(XMC_SPI1_CH1) &
          XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION) == 0U) {
  }
}

static void lcd_send_command(uint8_t command) {
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 3); // DC LOW
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 2); // CS LOW
  lcd_spi_write(command);
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2); // CS HIGH
}

static void lcd_send_data(uint8_t data) {
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3); // DC HIGH
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 2);  // CS LOW
  lcd_spi_write(data);
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2); // CS HIGH
}

void lcd_fill_screen(uint8_t r, uint8_t g, uint8_t b) {
  // Column range: 0 to 319 (0x013F)
  lcd_send_command(0x2A);
  lcd_send_data(0x00);
  lcd_send_data(0x00);
  lcd_send_data(0x01);
  lcd_send_data(0x3F);

  // Row range: 0 to 479 (0x01DF)
  lcd_send_command(0x2B);
  lcd_send_data(0x00);
  lcd_send_data(0x00);
  lcd_send_data(0x01);
  lcd_send_data(0xDF);

  // Begin writing pixel data
  lcd_send_command(0x2C);

  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3); // DC = data
  XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 2);  // CS = LOW

  for (uint32_t i = 0; i < 320UL * 480UL; i++) {
    lcd_spi_write(r);
    lcd_spi_write(g);
    lcd_spi_write(b);
  }

  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2);
}

void lcd_init() {
  lcd_gpio_init();
  lcd_spi_pins_init();
  lcd_spi_init();
  // Deselect LCD
  XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 2);

  // Hardware reset
  lcd_reset();

  lcd_send_command(0xE0);
  lcd_send_data(0x00);
  lcd_send_data(0x03);
  lcd_send_data(0x09);
  lcd_send_data(0x08);
  lcd_send_data(0x16);
  lcd_send_data(0x0A);
  lcd_send_data(0x3F);
  lcd_send_data(0x78);
  lcd_send_data(0x4C);
  lcd_send_data(0x09);
  lcd_send_data(0x0A);
  lcd_send_data(0x08);
  lcd_send_data(0x16);
  lcd_send_data(0x1A);
  lcd_send_data(0x0F);

  lcd_send_command(0XE1);
  lcd_send_data(0x00);
  lcd_send_data(0x16);
  lcd_send_data(0x19);
  lcd_send_data(0x03);
  lcd_send_data(0x0F);
  lcd_send_data(0x05);
  lcd_send_data(0x32);
  lcd_send_data(0x45);
  lcd_send_data(0x46);
  lcd_send_data(0x04);
  lcd_send_data(0x0E);
  lcd_send_data(0x0D);
  lcd_send_data(0x35);
  lcd_send_data(0x37);
  lcd_send_data(0x0F);

  lcd_send_command(0XC0); // Power Control 1
  lcd_send_data(0x17);    // Vreg1out
  lcd_send_data(0x15);    // Verg2out

  lcd_send_command(0xC1); // Power Control 2
  lcd_send_data(0x41);    // VGH,VGL

  lcd_send_command(0xC5); // Power Control 3
  lcd_send_data(0x00);
  lcd_send_data(0x12); // Vcom
  lcd_send_data(0x80);

  lcd_send_command(0x36); // Memory Access
  lcd_send_data(0x48);

  lcd_send_command(0x3A); // Interface Pixel Format
  lcd_send_data(0x66);    // 18 bit

  lcd_send_command(0XB0); // Interface Mode Control
  lcd_send_data(0x80);    // SDO NOT USE

  lcd_send_command(0xB1); // Frame rate
  lcd_send_data(0xA0);    // 60Hz

  lcd_send_command(0xB4); // Display Inversion Control
  lcd_send_data(0x02);    // 2-dot

  lcd_send_command(0XB6); // Display Function Control  RGB/MCU Interface Control

  lcd_send_data(0x02); // MCU
  lcd_send_data(0x02); // Source,Gate scan dieection

  lcd_send_command(0XE9); // Set Image Functio
  lcd_send_data(0x00);    // Disable 24 bit data

  lcd_send_command(0xF7); // Adjust Control
  lcd_send_data(0xA9);
  lcd_send_data(0x51);
  lcd_send_data(0x2C);
  lcd_send_data(0x82); // D7 stream, loose

  lcd_send_command(0x11); // Exit Sleep

  XMC_Delay(120);

  lcd_send_command(0x29); // Display on
}