/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <limits.h>

#include "esp_check.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_io.h"
#include "sdkconfig.h"
#include "esp_idf_version.h"
#if CONFIG_PANELLAN_TOUCH_FT5X06
#include "esp_lcd_touch_ft5x06.h"
#endif
#if CONFIG_PANELLAN_TOUCH_GT1151
#include "esp_lcd_touch_gt1151.h"
#endif
#if CONFIG_PANELLAN_TOUCH_GT911
#include "esp_lcd_touch_gt911.h"
#endif
#if CONFIG_PANELLAN_TOUCH_CST3240
#include "esp_lcd_touch_cst3240.h"
#endif

#include "panellan_touch.h"

static const char *TAG = "panellan_touch";
static i2c_master_bus_handle_t s_i2c_bus;

static esp_err_t panellan_touch_ensure_i2c(const panellan_touch_config_t *cfg) {
    if (s_i2c_bus) {
        return ESP_OK;
    }

    i2c_master_bus_config_t bus_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .sda_io_num = cfg->sda,
        .scl_io_num = cfg->scl,
        .i2c_port = cfg->i2c_port,
        .glitch_ignore_cnt = cfg->i2c_glitch_ignore_cnt,
        .flags.enable_internal_pullup = cfg->i2c_internal_pullup,
    };
    return i2c_new_master_bus(&bus_cfg, &s_i2c_bus);
}

#if CONFIG_PANELLAN_TOUCH_FT5X06
static esp_err_t panellan_touch_fix_int_gpio(gpio_num_t intr) {
    if (intr == GPIO_NUM_NC) {
        return ESP_OK;
    }
    gpio_config_t int_pullup = {
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = 1ULL << intr,
        .pull_up_en = 1,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&int_pullup), TAG, "int gpio_config failed");
    ESP_RETURN_ON_ERROR(gpio_set_intr_type(intr, GPIO_INTR_NEGEDGE), TAG, "int type failed");
    ESP_LOGI(TAG, "Touch INT pull-up + NEGEDGE (GPIO %d)", (int)intr);
    return ESP_OK;
}

#endif

/**
 * @brief Log the first five valid touch samples to verify the controller-to-adapter data path.
 *
 * @param tp Touch device handle.
 * @param x X coordinate array in pixels.
 * @param y Y coordinate array in pixels.
 * @param strength Touch strength array; unused by this function.
 * @param point_num Number of valid touch points.
 * @param max_point_num Capacity of the coordinate arrays.
 */
static void panellan_touch_log_coordinates(esp_lcd_touch_handle_t tp, uint16_t *x,
                                          uint16_t *y, uint16_t *strength,
                                          uint8_t *point_num, uint8_t max_point_num)
{
    static unsigned int logged_points = 0;
    (void)tp;
    (void)strength;
    if (x && y && point_num && *point_num > 0 && max_point_num > 0 && logged_points < 5) {
        ESP_LOGD(TAG, "Touch sample: points=%u x=%u y=%u", (unsigned)*point_num,
                 (unsigned)x[0], (unsigned)y[0]);
        logged_points++;
    }
}

/**
 * @brief Apply common I2C parameters to the default IO configuration of each touch driver.
 *
 * @param cfg Board touch configuration; zero address and timeout values preserve driver defaults.
 * @param io_cfg Driver IO configuration to update.
 */
static void panellan_touch_apply_i2c_config(const panellan_touch_config_t *cfg,
                                          esp_lcd_panel_io_i2c_config_t *io_cfg)
{
    io_cfg->scl_speed_hz = cfg->i2c_clk_hz ? cfg->i2c_clk_hz : 400000;
    if (cfg->i2c_addr != 0) {
        io_cfg->dev_addr = cfg->i2c_addr;
    }
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
    if (cfg->i2c_timeout_ms != 0) {
        io_cfg->transaction_timeout_ms = (int)cfg->i2c_timeout_ms;
    }
#endif
}

esp_err_t panellan_touch_init(const panellan_touch_config_t *cfg,
                          panellan_display_rotation_t rotation,
                          esp_lcd_touch_handle_t *out_touch) {
    ESP_RETURN_ON_FALSE(cfg && out_touch, ESP_ERR_INVALID_ARG, TAG, "null arg");
    *out_touch = NULL; /* Do not expose an uninitialized handle to the caller on failure. */
    ESP_RETURN_ON_FALSE(cfg->ic != PANELLAN_TOUCH_IC_NONE, ESP_ERR_INVALID_ARG, TAG, "no touch IC");

    ESP_RETURN_ON_FALSE(cfg->i2c_addr <= 0x7f, ESP_ERR_INVALID_ARG, TAG, "invalid 7-bit I2C address");
    ESP_RETURN_ON_FALSE(cfg->i2c_timeout_ms <= INT_MAX, ESP_ERR_INVALID_ARG, TAG, "I2C timeout too large");
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(6, 1, 0)
    /* Reject custom transaction timeouts on older panel IO versions instead of silently ignoring them. */
    ESP_RETURN_ON_FALSE(cfg->i2c_timeout_ms == 0, ESP_ERR_NOT_SUPPORTED, TAG,
                        "custom I2C timeout requires ESP-IDF >= 6.1");
#endif

    const char *name = "unknown";
    switch (cfg->ic) {
    case PANELLAN_TOUCH_IC_FT5X06:
        name = "FT5X06";
        break;
    case PANELLAN_TOUCH_IC_GT1151:
        name = "GT1151";
        break;
    case PANELLAN_TOUCH_IC_GT911:
        name = "GT911";
        break;
    case PANELLAN_TOUCH_IC_CST3240:
        name = "CST3240";
        break;
    default:
        break;
    }
    ESP_LOGI(TAG, "Init touch IC=%s res=%dx%d", name, cfg->x_max, cfg->y_max);

    ESP_RETURN_ON_ERROR(panellan_touch_ensure_i2c(cfg), TAG, "i2c bus failed");

    /* Polling disables interrupt registration; still apply the board INT pull-up to prevent a floating pin. */
    if (cfg->polling_mode && cfg->int_pullup && cfg->intr != GPIO_NUM_NC) {
        const gpio_config_t int_cfg = {
            .pin_bit_mask = 1ULL << cfg->intr,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_RETURN_ON_ERROR(gpio_config(&int_cfg), TAG, "polling INT pull-up");
        ESP_LOGI(TAG, "Polling INT pull-up enabled on GPIO %d", (int)cfg->intr);
    }


    bool swap_xy = false;
    bool mirror_x = false;
    bool mirror_y = false;
    panellan_touch_get_rotation_flags(cfg->rotation_type, rotation, &swap_xy, &mirror_x, &mirror_y);

    const esp_lcd_touch_config_t tp_cfg = {
        .x_max = cfg->x_max,
        .y_max = cfg->y_max,
        .rst_gpio_num = cfg->rst,
        .process_coordinates = (cfg->polling_mode || cfg->i2c_addr != 0)
                                   ? panellan_touch_log_coordinates : NULL,
        /* Hide INT from the driver in polling mode so the adapter selects periodic reads. */
        .int_gpio_num = cfg->polling_mode ? GPIO_NUM_NC : cfg->intr,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = swap_xy,
            .mirror_x = mirror_x,
            .mirror_y = mirror_y,
        },
    };

    esp_lcd_panel_io_handle_t io = NULL;
    esp_err_t ret = ESP_ERR_NOT_SUPPORTED;

    switch (cfg->ic) {
#if CONFIG_PANELLAN_TOUCH_FT5X06
    case PANELLAN_TOUCH_IC_FT5X06: {
        esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_FT5x06_CONFIG();
        panellan_touch_apply_i2c_config(cfg, &io_cfg);
        ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(s_i2c_bus, &io_cfg, &io), TAG, "ft5x06 io");
        ret = esp_lcd_touch_new_i2c_ft5x06(io, &tp_cfg, out_touch);
        if (ret == ESP_OK && cfg->int_pullup) {
            ESP_RETURN_ON_ERROR(panellan_touch_fix_int_gpio(cfg->intr), TAG, "ft5x06 int");
        }
        break;
    }
#endif
#if CONFIG_PANELLAN_TOUCH_GT1151
    case PANELLAN_TOUCH_IC_GT1151: {
        esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT1151_CONFIG();
        panellan_touch_apply_i2c_config(cfg, &io_cfg);
        ESP_LOGI(TAG, "GT1151 addr=0x%02x clock=%lu SDA=%d SCL=%d RST=%d INT=%d polling=%d",
                 (unsigned)io_cfg.dev_addr, (unsigned long)io_cfg.scl_speed_hz, (int)cfg->sda,
                 (int)cfg->scl, (int)cfg->rst, (int)cfg->intr, cfg->polling_mode);
        ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(s_i2c_bus, &io_cfg, &io), TAG, "gt1151 io");
        ret = esp_lcd_touch_new_i2c_gt1151(io, &tp_cfg, out_touch);
        if (ret != ESP_OK) {
            /* The driver cleans up its internal objects; the caller must release the panel IO on failure. */
            const esp_err_t delete_ret = esp_lcd_panel_io_del(io);
            if (delete_ret != ESP_OK) {
                ESP_LOGW(TAG, "GT1151 IO cleanup failed: %s", esp_err_to_name(delete_ret));
            }
            *out_touch = NULL;
        }
        break;
    }
#endif
#if CONFIG_PANELLAN_TOUCH_GT911
    case PANELLAN_TOUCH_IC_GT911: {
        esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
        panellan_touch_apply_i2c_config(cfg, &io_cfg);
        esp_lcd_touch_config_t gt911_cfg = tp_cfg;
        /* The SDK uses one touch bus; keep driver configuration alive until handle deletion, beyond stack scope. */
        static esp_lcd_touch_io_gt911_config_t driver_cfg;
        if (cfg->i2c_addr != 0) {
            ESP_RETURN_ON_FALSE(cfg->i2c_addr == ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS ||
                                cfg->i2c_addr == ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS_BACKUP,
                                ESP_ERR_INVALID_ARG, TAG, "invalid GT911 address");
            driver_cfg.dev_addr = cfg->i2c_addr;
            gt911_cfg.driver_data = &driver_cfg;
        }
        ESP_LOGI(TAG, "Official GT911 addr=0x%02x clock=%lu RST=%d INT=%d polling=%d",
                 (unsigned)io_cfg.dev_addr, (unsigned long)io_cfg.scl_speed_hz,
                 (int)gt911_cfg.rst_gpio_num, (int)gt911_cfg.int_gpio_num, cfg->polling_mode);
        ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(s_i2c_bus, &io_cfg, &io), TAG, "gt911 io");
        ret = esp_lcd_touch_new_i2c_gt911(io, &gt911_cfg, out_touch);
        if (ret != ESP_OK) {
            const esp_err_t delete_ret = esp_lcd_panel_io_del(io);
            if (delete_ret != ESP_OK) {
                ESP_LOGW(TAG, "GT911 IO cleanup failed: %s", esp_err_to_name(delete_ret));
            }
            *out_touch = NULL;
        }
        break;
    }
#endif
#if CONFIG_PANELLAN_TOUCH_CST3240
    case PANELLAN_TOUCH_IC_CST3240: {
        esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_CST3240_CONFIG();
        panellan_touch_apply_i2c_config(cfg, &io_cfg);
        ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(s_i2c_bus, &io_cfg, &io), TAG, "cst3240 io");
        ret = esp_lcd_touch_new_i2c_cst3240(io, &tp_cfg, out_touch);
        break;
    }
#endif
    default:
        ret = ESP_ERR_NOT_SUPPORTED;
        break;
    }

    return ret;
}
