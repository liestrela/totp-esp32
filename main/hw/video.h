/* currently only SSD1306 is supported */

#ifndef HW_VIDEO_H
#define HW_VIDEO_H

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"
#include "hw/i2c.h"

void alloc_disp_io(i2c_master_bus_handle_t *bus,
                   esp_lcd_panel_io_handle_t *io_handle,
				   esp_lcd_panel_io_i2c_config_t *io_config);

void install_disp_controller(esp_lcd_panel_io_handle_t *io_handle,
                             esp_lcd_panel_handle_t *panel_handle,
                             esp_lcd_panel_dev_config_t *panel_config,
							 gpio_num_t rst_io_num,
							 uint8_t disp_height);

#endif
