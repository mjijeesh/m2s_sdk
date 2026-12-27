/**
 * @file board_pins.h
 * @brief Hardware Pin & Bus Map for Future Electronics M2S025 Creative Board.
 */
#ifndef M2S025_CREATIVE_BOARD_PINS_H
#define M2S025_CREATIVE_BOARD_PINS_H

#include "mss_gpio.h"
#include "mss_spi.h"
#include "mss_uart.h"

#define BOARD_MODEL_NAME            "M2S025-Creative"

/* On-Board User LEDs & Pushbuttons (SW1 is hardware DEVRST_N) */
#define BOARD_LED0_PIN              MSS_GPIO_0
#define BOARD_LED1_PIN              MSS_GPIO_1
#define BOARD_BTN0_PIN              MSS_GPIO_8   /* Physical label: SW2 */
#define BOARD_BTN0_IRQn             GPIO8_IRQn
#define BOARD_BTN1_PIN              MSS_GPIO_9   /* Physical label: SW3 */
#define BOARD_BTN1_IRQn             GPIO9_IRQn

/* FTDI USB-UART Console */
#define BOARD_CONSOLE_UART          (&g_mss_uart0)
#define BOARD_CONSOLE_BAUD          115200u

/* On-Board 64-Mbit (8 MB) SST26VF064B Serial Flash on dedicated MSS_SPI0 */
#define BOARD_FLASH_SPI             (&g_mss_spi0)
#define BOARD_FLASH_SPI_SS          MSS_SPI_SLAVE_0
#define BOARD_FLASH_SPI_MODE        MSS_SPI_MODE0
#define BOARD_FLASH_SPI_CLK_DIV     16u          /* Conservative 6.25 MHz @ 100 MHz PCLK0 */

/* MikroBUS Socket Routing (ILI9488 SPI1 + maXTouch I2C0) */
#define MIKROBUS_SPI                (&g_mss_spi1)
#define MIKROBUS_SPI_SS             MSS_SPI_SLAVE_0
#define MIKROBUS_RST_PIN            MSS_GPIO_5
#define MIKROBUS_DC_PIN             MSS_GPIO_6
#define MIKROBUS_INT_PIN            MSS_GPIO_7
#define MIKROBUS_INT_MASK           MSS_GPIO_7_MASK

/* Arduino Header Routing (HX8347D SPI1 + XPT2046 SPI1) */
#define ARDUINO_SPI                 (&g_mss_spi1)
#define ARDUINO_SD_CS_PIN           MSS_GPIO_2
#define ARDUINO_TP_CS_PIN           MSS_GPIO_3
#define ARDUINO_LCD_CS_PIN          MSS_GPIO_4
#define ARDUINO_LCD_BL_PIN          MSS_GPIO_5
#define ARDUINO_LCD_DC_PIN          MSS_GPIO_6
#define ARDUINO_TP_IRQ_PIN          MSS_GPIO_7
#define ARDUINO_TP_IRQ_MASK         MSS_GPIO_7_MASK

#endif /* M2S025_CREATIVE_BOARD_PINS_H */
