#pragma once

#include "sdkconfig.h"

#ifndef BOARD_LCD_RGB888
#if CONFIG_PANELLAN_BOARD_LCD_RGB888
#define BOARD_LCD_RGB888 1 /* RGB888 input and 24-line output. */
#else
#define BOARD_LCD_RGB888 0 /* Default RGB565 input and 16-line output. */
#endif
#endif
#if BOARD_LCD_RGB888 != 0 && BOARD_LCD_RGB888 != 1
#error "BOARD_LCD_RGB888 must be 0 or 1"
#endif

#define BOARD_RESET_PIN         (-1)
#define BOARD_I2C_SDA_PIN        (47)
#define BOARD_I2C_SCL_PIN        (46)
#define LCD_RST_PIN             (42)
#define LCD_BL_PIN              (6)
#define LCD_POWER_EN_GPIO       (1)  /* LCD analog power enable. */
#define LCD_DISP_EN_GPIO        (-1)  /* The panel has no separate DISP control pin. */
#define LCD_PCLK_GPIO           (40)
#define LCD_VSYNC_GPIO          (45)
#define LCD_HSYNC_GPIO          (44)
#define LCD_DE_GPIO             (43)
#if BOARD_LCD_RGB888
#define BOARD_LCD_DATA_WIDTH (24U) /* RGB888 bus. */
#else
#define BOARD_LCD_DATA_WIDTH (16U) /* RGB565 bus. */
#endif
#if BOARD_LCD_RGB888
#define LCD_D0_GPIO              (8)  /* B0 */
#define LCD_D1_GPIO              (9)  /* B1 */
#define LCD_D2_GPIO              (10) /* B2 */
#define LCD_D3_GPIO              (11) /* B3 */
#define LCD_D4_GPIO              (12) /* B4 */
#define LCD_D5_GPIO              (13) /* B5 */
#define LCD_D6_GPIO              (14) /* B6 */
#define LCD_D7_GPIO              (15) /* B7 */
#define LCD_D8_GPIO              (16) /* G0 */
#define LCD_D9_GPIO              (17) /* G1 */
#define LCD_D10_GPIO             (18) /* G2 */
#define LCD_D11_GPIO             (19) /* G3 */
#define LCD_D12_GPIO             (33) /* G4 */
#define LCD_D13_GPIO             (34) /* G5 */
#define LCD_D14_GPIO             (35) /* G6 */
#define LCD_D15_GPIO             (36) /* G7 */
#define LCD_D16_GPIO             (37) /* R0 */
#define LCD_D17_GPIO             (38) /* R1 */
#define LCD_D18_GPIO             (39) /* R2 */
#define LCD_D19_GPIO             (2)  /* R3 */
#define LCD_D20_GPIO             (3)  /* R4 */
#define LCD_D21_GPIO             (4)  /* R5 */
#define LCD_D22_GPIO             (5)  /* R6 */
#define LCD_D23_GPIO             (7)  /* R7 */
#else
#define LCD_D0_GPIO (11) /* B3 */
#define LCD_D1_GPIO (12) /* B4 */
#define LCD_D2_GPIO (13) /* B5 */
#define LCD_D3_GPIO (14) /* B6 */
#define LCD_D4_GPIO (15) /* B7 */
#define LCD_D5_GPIO (18) /* G2 */
#define LCD_D6_GPIO (19) /* G3 */
#define LCD_D7_GPIO (33) /* G4 */
#define LCD_D8_GPIO (34) /* G5 */
#define LCD_D9_GPIO (35) /* G6 */
#define LCD_D10_GPIO (36) /* G7 */
#define LCD_D11_GPIO (2) /* R3 */
#define LCD_D12_GPIO (3) /* R4 */
#define LCD_D13_GPIO (4) /* R5 */
#define LCD_D14_GPIO (5) /* R6 */
#define LCD_D15_GPIO (7) /* R7 */
#endif
#define TP_I2C_SDA_PIN          (47)
#define TP_I2C_SCL_PIN          (46)
#define TP_I2C_INT_PIN          (48)
#define TP_I2C_RST_PIN          (49)

#define RS485_RTS_PIN           (0)  /* RS485 transmit/receive direction control. */
#define RS485_RXD_PIN           (56) /* RS485 receive. */
#define RS485_TXD_PIN           (57) /* RS485 transmit. */

#define CAN_TX_PIN              (54) /* CAN transceiver transmit. */
#define CAN_RX_PIN              (55) /* CAN transceiver receive. */

#define SD_D0_PIN               (20) /* SDMMC 4-bit data line 0. */
#define SD_D1_PIN               (21) /* SDMMC 4-bit data line 1. */
#define SD_D2_PIN               (22) /* SDMMC 4-bit data line 2. */
#define SD_D3_PIN               (23) /* SDMMC 4-bit data line 3. */
#define SD_CLK_PIN              (24) /* SDMMC clock. */
#define SD_CMD_PIN              (25) /* SDMMC command. */
#define SD_DET_PIN              (50) /* SD card detection, active low. */

#define EXT_UART_TXD_PIN        (52) /* External UART transmit; connect to the fixture RX. */
#define EXT_UART_RXD_PIN        (53) /* External UART receive; connect to the fixture TX. */

#define BUZZER_PIN              (51) /* Buzzer drive, active high. */
