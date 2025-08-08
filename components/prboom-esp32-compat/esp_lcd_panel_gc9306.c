/*
 * SPDX-FileCopyrightText: 2021-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdlib.h>
#include <sys/cdefs.h>
#include "sdkconfig.h"

#if CONFIG_LCD_ENABLE_DEBUG_LOG
// The local log level must be defined before including esp_log.h
// Set the maximum log level for this source file
#define LOG_LOCAL_LEVEL ESP_LOG_DEBUG
#endif

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lcd_panel_interface.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_commands.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_compiler.h"

#define GC9306_CMD_RAMCTRL               0xb0
#define GC9306_DATA_LITTLE_ENDIAN_BIT    (1 << 3)

static const char *TAG = "lcd_panel.gc9306";

static esp_err_t panel_gc9306_del(esp_lcd_panel_t *panel);
static esp_err_t panel_gc9306_reset(esp_lcd_panel_t *panel);
static esp_err_t panel_gc9306_init(esp_lcd_panel_t *panel);
static esp_err_t panel_gc9306_draw_bitmap(esp_lcd_panel_t *panel, int x_start, int y_start, int x_end, int y_end,
                                          const void *color_data);
static esp_err_t panel_gc9306_invert_color(esp_lcd_panel_t *panel, bool invert_color_data);
static esp_err_t panel_gc9306_mirror(esp_lcd_panel_t *panel, bool mirror_x, bool mirror_y);
static esp_err_t panel_gc9306_swap_xy(esp_lcd_panel_t *panel, bool swap_axes);
static esp_err_t panel_gc9306_set_gap(esp_lcd_panel_t *panel, int x_gap, int y_gap);
static esp_err_t panel_gc9306_disp_on_off(esp_lcd_panel_t *panel, bool off);
static esp_err_t panel_gc9306_sleep(esp_lcd_panel_t *panel, bool sleep);

typedef struct {
    esp_lcd_panel_t base;
    esp_lcd_panel_io_handle_t io;
    int reset_gpio_num;
    bool reset_level;
    int x_gap;
    int y_gap;
    uint8_t fb_bits_per_pixel;
    uint8_t madctl_val;    // save current value of LCD_CMD_MADCTL register
    uint8_t colmod_val;    // save current value of LCD_CMD_COLMOD register
    uint8_t ramctl_val_1;
    uint8_t ramctl_val_2;
} gc9306_panel_t;

esp_err_t
esp_lcd_new_panel_gc9306(const esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *panel_dev_config,
                         esp_lcd_panel_handle_t *ret_panel)
{
#if CONFIG_LCD_ENABLE_DEBUG_LOG
    esp_log_level_set(TAG, ESP_LOG_DEBUG);
#endif
    esp_err_t ret = ESP_OK;
    gc9306_panel_t *gc9306 = NULL;
    ESP_GOTO_ON_FALSE(io && panel_dev_config && ret_panel, ESP_ERR_INVALID_ARG, err, TAG, "invalid argument");
    // leak detection of gc9306 because saving gc9306->base address
    ESP_COMPILER_DIAGNOSTIC_PUSH_IGNORE("-Wanalyzer-malloc-leak")
    gc9306 = calloc(1, sizeof(gc9306_panel_t));
    ESP_GOTO_ON_FALSE(gc9306, ESP_ERR_NO_MEM, err, TAG, "no mem for gc9306 panel");

    if (panel_dev_config->reset_gpio_num >= 0) {
        gpio_config_t io_conf = {
            .mode = GPIO_MODE_OUTPUT,
            .pin_bit_mask = 1ULL << panel_dev_config->reset_gpio_num,
        };
        ESP_GOTO_ON_ERROR(gpio_config(&io_conf), err, TAG, "configure GPIO for RST line failed");
    }

    switch (panel_dev_config->rgb_ele_order) {
    case LCD_RGB_ELEMENT_ORDER_RGB:
        gc9306->madctl_val = 0;
        break;
    case LCD_RGB_ELEMENT_ORDER_BGR:
        gc9306->madctl_val |= 0x08;
        break;
    default:
        ESP_GOTO_ON_FALSE(false, ESP_ERR_NOT_SUPPORTED, err, TAG, "unsupported RGB element order");
        break;
    }

    uint8_t fb_bits_per_pixel = 0;
    switch (panel_dev_config->bits_per_pixel) {
    case 16: // RGB565
        gc9306->colmod_val = 0x55;
        fb_bits_per_pixel = 16;
        break;
    case 18: // RGB666
        gc9306->colmod_val = 0x66;
        // each color component (R/G/B) should occupy the 6 high bits of a byte, which means 3 full bytes are required for a pixel
        fb_bits_per_pixel = 24;
        break;
    default:
        ESP_GOTO_ON_FALSE(false, ESP_ERR_NOT_SUPPORTED, err, TAG, "unsupported pixel width");
        break;
    }

    gc9306->io = io;
    gc9306->fb_bits_per_pixel = fb_bits_per_pixel;
    gc9306->reset_gpio_num = panel_dev_config->reset_gpio_num;
    gc9306->reset_level = panel_dev_config->flags.reset_active_high;
    gc9306->base.del = panel_gc9306_del;
    gc9306->base.reset = panel_gc9306_reset;
    gc9306->base.init = panel_gc9306_init;
    gc9306->base.draw_bitmap = panel_gc9306_draw_bitmap;
    gc9306->base.invert_color = panel_gc9306_invert_color;
    gc9306->base.set_gap = panel_gc9306_set_gap;
    gc9306->base.mirror = panel_gc9306_mirror;
    gc9306->base.swap_xy = panel_gc9306_swap_xy;
    gc9306->base.disp_on_off = panel_gc9306_disp_on_off;
    gc9306->base.disp_sleep = panel_gc9306_sleep;
    *ret_panel = &(gc9306->base);
    ESP_LOGD(TAG, "new gc9306 panel @%p", gc9306);

    return ESP_OK;

err:
    if (gc9306) {
        if (panel_dev_config->reset_gpio_num >= 0) {
            gpio_reset_pin(panel_dev_config->reset_gpio_num);
        }
        free(gc9306);
    }
    return ret;
    ESP_COMPILER_DIAGNOSTIC_POP("-Wanalyzer-malloc-leak")
}

static esp_err_t panel_gc9306_del(esp_lcd_panel_t *panel)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);

    if (gc9306->reset_gpio_num >= 0) {
        gpio_reset_pin(gc9306->reset_gpio_num);
    }
    ESP_LOGD(TAG, "del gc9306 panel @%p", gc9306);
    free(gc9306);
    return ESP_OK;
}

static esp_err_t panel_gc9306_reset(esp_lcd_panel_t *panel)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    esp_lcd_panel_io_handle_t io = gc9306->io;

    // perform hardware reset
    if (gc9306->reset_gpio_num >= 0) {
        gpio_set_level(gc9306->reset_gpio_num, gc9306->reset_level);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(gc9306->reset_gpio_num, !gc9306->reset_level);
        vTaskDelay(pdMS_TO_TICKS(10));
    } else { // perform software reset
        ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, LCD_CMD_SWRESET, NULL, 0), TAG,
                            "io tx param failed");
        vTaskDelay(pdMS_TO_TICKS(20)); // spec, wait at least 5m before sending new command
    }

    return ESP_OK;
}

static esp_err_t panel_gc9306_init(esp_lcd_panel_t *panel)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    esp_lcd_panel_io_handle_t io = gc9306->io;
    // LCD goes into sleep mode and display will be turned off after power on reset, exit sleep mode first
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, LCD_CMD_SLPOUT, NULL, 0), TAG,
                        "io tx param failed");
    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, LCD_CMD_MADCTL, (uint8_t[]) {
        gc9306->madctl_val,
    }, 1), TAG, "io tx param failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, LCD_CMD_COLMOD, (uint8_t[]) {
        gc9306->colmod_val,
    }, 1), TAG, "io tx param failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, 0xb0, (uint8_t[]) {
        0x41
    }, 1), TAG, "io tx param failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, 0x20, NULL, 0), TAG,
                        "io tx param failed");
    return ESP_OK;
}

static esp_err_t panel_gc9306_draw_bitmap(esp_lcd_panel_t *panel, int x_start, int y_start, int x_end, int y_end,
                                          const void *color_data)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    esp_lcd_panel_io_handle_t io = gc9306->io;

    x_start += gc9306->x_gap;
    x_end += gc9306->x_gap;
    y_start += gc9306->y_gap;
    y_end += gc9306->y_gap;

    // define an area of frame memory where MCU can access
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, LCD_CMD_CASET, (uint8_t[]) {
        (x_start >> 8) & 0xFF,
        x_start & 0xFF,
        ((x_end - 1) >> 8) & 0xFF,
        (x_end - 1) & 0xFF,
    }, 4), TAG, "io tx param failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, LCD_CMD_RASET, (uint8_t[]) {
        (y_start >> 8) & 0xFF,
        y_start & 0xFF,
        ((y_end - 1) >> 8) & 0xFF,
        (y_end - 1) & 0xFF,
    }, 4), TAG, "io tx param failed");
    // transfer frame buffer
    size_t len = (x_end - x_start) * (y_end - y_start) * gc9306->fb_bits_per_pixel / 8;
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_color(io, LCD_CMD_RAMWR, color_data, len), TAG, "io tx color failed");

    return ESP_OK;
}

static esp_err_t panel_gc9306_invert_color(esp_lcd_panel_t *panel, bool invert_color_data)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    esp_lcd_panel_io_handle_t io = gc9306->io;
    int command = 0;
    if (invert_color_data) {
        command = LCD_CMD_INVON;
    } else {
        command = LCD_CMD_INVOFF;
    }
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, command, NULL, 0), TAG,
                        "io tx param failed");
    return ESP_OK;
}

static esp_err_t panel_gc9306_mirror(esp_lcd_panel_t *panel, bool mirror_x, bool mirror_y)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    esp_lcd_panel_io_handle_t io = gc9306->io;
    if (mirror_x) {
        gc9306->madctl_val |= LCD_CMD_MX_BIT;
    } else {
        gc9306->madctl_val &= ~LCD_CMD_MX_BIT;
    }
    if (mirror_y) {
        gc9306->madctl_val |= LCD_CMD_MY_BIT;
    } else {
        gc9306->madctl_val &= ~LCD_CMD_MY_BIT;
    }
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, LCD_CMD_MADCTL, (uint8_t[]) {
        gc9306->madctl_val
    }, 1), TAG, "io tx param failed");
    return ESP_OK;
}

static esp_err_t panel_gc9306_swap_xy(esp_lcd_panel_t *panel, bool swap_axes)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    esp_lcd_panel_io_handle_t io = gc9306->io;
    if (swap_axes) {
        gc9306->madctl_val |= LCD_CMD_MV_BIT;
    } else {
        gc9306->madctl_val &= ~LCD_CMD_MV_BIT;
    }
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, LCD_CMD_MADCTL, (uint8_t[]) {
        gc9306->madctl_val
    }, 1), TAG, "io tx param failed");
    return ESP_OK;
}

static esp_err_t panel_gc9306_set_gap(esp_lcd_panel_t *panel, int x_gap, int y_gap)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    gc9306->x_gap = x_gap;
    gc9306->y_gap = y_gap;
    return ESP_OK;
}

static esp_err_t panel_gc9306_disp_on_off(esp_lcd_panel_t *panel, bool on_off)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    esp_lcd_panel_io_handle_t io = gc9306->io;
    int command = 0;
    if (on_off) {
        command = LCD_CMD_DISPON;
    } else {
        command = LCD_CMD_DISPOFF;
    }
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, command, NULL, 0), TAG,
                        "io tx param failed");
    return ESP_OK;
}

static esp_err_t panel_gc9306_sleep(esp_lcd_panel_t *panel, bool sleep)
{
    gc9306_panel_t *gc9306 = __containerof(panel, gc9306_panel_t, base);
    esp_lcd_panel_io_handle_t io = gc9306->io;
    int command = 0;
    if (sleep) {
        command = LCD_CMD_SLPIN;
    } else {
        command = LCD_CMD_SLPOUT;
    }
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, command, NULL, 0), TAG,
                        "io tx param failed");
    vTaskDelay(pdMS_TO_TICKS(100));

    return ESP_OK;
}
