#pragma once

/* Basic board pins. */
#define BOARD_RESET_PIN    (-1)
#define BOARD_I2C_SDA_PIN  (38)
#define BOARD_I2C_SCL_PIN  (36)

/* LCD control pins. */
#define LCD_RST_PIN        (-1)
#define LCD_BL_PIN         (35)
#define LCD_DISP_EN_GPIO   (-1)

/* LCD RGB SPI9 initialization pins, shared with RGB D0/D1. */
#define LCD_SPI_MOSI       (46)
#define LCD_SPI_CLK        (47)
#define LCD_SPI_CS         (49)

/* LCD RGB565 data and synchronization pins. */
#define LCD_PCLK_GPIO      (48)
#define LCD_VSYNC_GPIO     (51)
#define LCD_HSYNC_GPIO     (52)
#define LCD_DE_GPIO        (50)
#define LCD_CLK_SRC        LCD_CLK_SRC_PLL160M

#define LCD_D0_GPIO        (47)  /* B0. */
#define LCD_D1_GPIO        (46)  /* B1. */
#define LCD_D2_GPIO        (45)  /* B2. */
#define LCD_D3_GPIO        (53)  /* B3. */
#define LCD_D4_GPIO        (54)  /* B4. */
#define LCD_D5_GPIO        (55)  /* G0. */
#define LCD_D6_GPIO        (56)  /* G1. */
#define LCD_D7_GPIO        (44)  /* G2. */
#define LCD_D8_GPIO        (43)  /* G3. */
#define LCD_D9_GPIO        (42)  /* G4. */
#define LCD_D10_GPIO       (40)  /* G5. */
#define LCD_D11_GPIO       (57)  /* R0. */
#define LCD_D12_GPIO       (60)  /* R1. */
#define LCD_D13_GPIO       (24)  /* R2. */
#define LCD_D14_GPIO       (25)  /* R3. */
#define LCD_D15_GPIO       (61)  /* R4. */

/* Touch panel pins. */
#define TP_I2C_SDA_PIN     (BOARD_I2C_SDA_PIN)
#define TP_I2C_SCL_PIN     (BOARD_I2C_SCL_PIN)
#define TP_I2C_INT_PIN     (39)
#define TP_I2C_RST_PIN     (37) /* Touch reset pin for the new module. */

/* RS485 pins. */
#define RS485_RTS_PIN      (21)
#define RS485_RXD_PIN      (22)
#define RS485_TXD_PIN      (23)

/* LAN8720A RMII Ethernet pins; REF_CLK is an external 50 MHz input. */
#define ETH_RMII_CLK_GPIO  (13)
#define ETH_RMII_TX_EN_GPIO (12)
#define ETH_RMII_TXD0_GPIO (8)
#define ETH_RMII_TXD1_GPIO (9)
#define ETH_RMII_CRS_DV_GPIO (15)
#define ETH_RMII_RXD0_GPIO (19)
#define ETH_RMII_RXD1_GPIO (18)
#define ETH_MDC_GPIO       (0)
#define ETH_MDIO_GPIO      (1)
#define ETH_PHY_RST_GPIO   (2)

/* USB pins are used by the ESP32-S31 native USB peripheral. */
#define USB_DP_PIN         (-1)
#define USB_DN_PIN         (-1)

/* audio */
#define AUDIO_MCLK_GPIO    (-1) 
#define AUDIO_BCLK_GPIO    (7)
#define AUDIO_WS_GPIO      (6)
#define AUDIO_DOUT_GPIO    (11)
#define AUDIO_DIN_GPIO     (10)
#define AUDIO_PA_GPIO      (20)

/* External expansion pins. */
#define EXTERNAL_PIN_1       (3)
#define EXTERNAL_PIN_2       (4)
#define EXTERNAL_PIN_3       (33)
#define EXTERNAL_PIN_4       (5)
#define EXTERNAL_PIN_5       (34)
#define EXTERNAL_I2C_SDA_PIN (BOARD_I2C_SDA_PIN)
#define EXTERNAL_I2C_SCL_PIN (BOARD_I2C_SCL_PIN)
