/*
 * SPDX-License-Identifier: Apache-2.0
 * ZX7D00CE30S: ESP32-S31, 16-line RGB565 / 24-line RGB888 + GT911.
 */

#include "panellan_bsp.h"
#include "panellan_bsp_pin.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#if BOARD_LCD_RGB888 && CONFIG_LV_COLOR_DEPTH != 24
#error "RGB888 requires CONFIG_LV_COLOR_DEPTH=24"
#endif

static const panellan_bsp_config_t s_board_config = { /* Board pins, display timing, and default touch configuration. */
    .lcd_bus = PANELLAN_LCD_BUS_RGB,
    .lcd_panel_ic = PANELLAN_LCD_PANEL_RGB_ONLY,
    .touch_ic = PANELLAN_TOUCH_IC_GT911,
    .lcd = {
        .bus = PANELLAN_LCD_BUS_RGB,
        .panel = {
            .h_res = HW_LCD_H_RES,
            .v_res = HW_LCD_V_RES,
            .bl_gpio = LCD_BL_PIN,
            .bl_on_level = 1,
            .turn_on_bl_after_init = false,
            .te_gpio = GPIO_NUM_NC,
            .panel_ic = PANELLAN_LCD_PANEL_RGB_ONLY,
            .bits_per_pixel = BOARD_LCD_DATA_WIDTH,
        },
        .u.rgb = {
            .data_width = BOARD_LCD_DATA_WIDTH,
            .vsync = LCD_VSYNC_GPIO,
            .hsync = LCD_HSYNC_GPIO,
            .de = LCD_DE_GPIO,
            .pclk = LCD_PCLK_GPIO,
            .disp = LCD_DISP_EN_GPIO,
            /* RGB565 uses B3..B7/G2..G7/R3..R7; RGB888 uses all color bits. */
            .data = {
                LCD_D0_GPIO, LCD_D1_GPIO, LCD_D2_GPIO, LCD_D3_GPIO,
                LCD_D4_GPIO, LCD_D5_GPIO, LCD_D6_GPIO, LCD_D7_GPIO,
                LCD_D8_GPIO, LCD_D9_GPIO, LCD_D10_GPIO, LCD_D11_GPIO,
                LCD_D12_GPIO, LCD_D13_GPIO, LCD_D14_GPIO, LCD_D15_GPIO,
#if BOARD_LCD_RGB888
                LCD_D16_GPIO, LCD_D17_GPIO, LCD_D18_GPIO, LCD_D19_GPIO,
                LCD_D20_GPIO, LCD_D21_GPIO, LCD_D22_GPIO, LCD_D23_GPIO,
#endif
            },
            .pclk_hz = 40 * 1000 * 1000,
            .dma_burst_size = 128,
            .hsync_pulse_width = 20,
            .hsync_back_porch = 108,
            .hsync_front_porch = 108,
            .vsync_pulse_width = 3,
            .vsync_back_porch = 20,
            .vsync_front_porch = 12,
            .pclk_active_neg = true,
            .clk_src = LCD_CLK_SRC_DEFAULT,
            .bounce_mode = PANELLAN_LCD_BOUNCE_NONE,
            .pulse_vsync_enable = false,
            .bounce_buffer_size_px = 0,
        },
    },
    .touch = {
        .ic = PANELLAN_TOUCH_IC_GT911,
        .x_max = HW_LCD_H_RES,
        .y_max = HW_LCD_V_RES,
        .sda = TP_I2C_SDA_PIN,
        .scl = TP_I2C_SCL_PIN,
        .rst = TP_I2C_RST_PIN,
        .intr = TP_I2C_INT_PIN,
        /* An explicit address supplies driver_data so the official driver selects 0x5d via INT/RST. */
        .i2c_addr = 0x5d,
        .i2c_port = I2C_NUM_0,
        .i2c_clk_hz = 400000,
        .rotation_type = PANELLAN_TOUCH_ROTATION_STANDARD,
    },
};

const panellan_bsp_config_t *g_panellan_bsp_config = &s_board_config; /* Configuration entry point for the selected board. */

/**
 * @brief Turn off the backlight, enable LCD power, and release display reset on first initialization.
 */
void panellan_bsp_prepare(void)
{
    static bool prepared = false; /* Run the power and reset sequence only once. */
    if (prepared) {
        return;
    }

#if !BOARD_LCD_RGB888
    /* Hold unused RGB565 bits B0..B2/G0..G1/R0..R2 low to prevent floating inputs. */
    /* GPIO outputs hold the lower color bits unused by the RGB565 controller low. */
    const gpio_config_t low_bits_config = {
        .pin_bit_mask = (1ULL << 8) | (1ULL << 9) | (1ULL << 10) |
                        (1ULL << 16) | (1ULL << 17) | (1ULL << 37) |
                        (1ULL << 38) | (1ULL << 39),
        .mode = GPIO_MODE_OUTPUT,
    };
    const uint32_t low_bits_gpio[] = {8U, 9U, 10U, 16U, 17U, 37U, 38U, 39U}; /* GPIOs for color bits unused in RGB565 mode. */
    for (uint32_t i = 0; i < 8U; i++) {
        ESP_ERROR_CHECK(gpio_set_level(low_bits_gpio[i], 0));
    }
    ESP_ERROR_CHECK(gpio_config(&low_bits_config));
#endif

    const gpio_config_t power_config = {
        .pin_bit_mask = (1ULL << LCD_RST_PIN) | (1ULL << LCD_POWER_EN_GPIO) |
                        (1ULL << LCD_BL_PIN),
        .mode = GPIO_MODE_OUTPUT,
    };

    ESP_ERROR_CHECK(gpio_set_level(LCD_BL_PIN, 0));
    ESP_ERROR_CHECK(gpio_config(&power_config));
    /* LCD_EN controls the AVDD/VGH/VGL boost supply independently of the backlight. */
    ESP_ERROR_CHECK(gpio_set_level(LCD_POWER_EN_GPIO, 1));
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_ERROR_CHECK(gpio_set_level(LCD_RST_PIN, 0));
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_ERROR_CHECK(gpio_set_level(LCD_RST_PIN, 1));
    vTaskDelay(pdMS_TO_TICKS(120));

    prepared = true;
}
