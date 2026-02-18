#include "util.h"
#include "hw/video.h"

void alloc_disp_io(i2c_master_bus_handle_t *bus,
                   esp_lcd_panel_io_handle_t *io_handle,
				   esp_lcd_panel_io_i2c_config_t *io_config)
{
	LOG("Allocating OLED display IO from IIC bus");

	*io_handle = NULL;
	*io_config = (esp_lcd_panel_io_i2c_config_t) {
		.dev_addr = 0x3c,
		.scl_speed_hz = 400*1000, /* default 400 kHz clock for SSD1306 */
		.control_phase_bytes = 1,
		.dc_bit_offset = 6,
		.lcd_cmd_bits = 8,
		.lcd_param_bits = 8,
	};

	ESP_ERROR_CHECK(
		esp_lcd_new_panel_io_i2c(*bus, io_config, io_handle)
	);
}

void install_disp_controller(esp_lcd_panel_io_handle_t *io_handle,
                             esp_lcd_panel_handle_t *panel_handle,
                             esp_lcd_panel_dev_config_t *panel_config,
							 gpio_num_t rst_io_num,
							 uint8_t disp_height)
{
	LOG("Installing OLED display controller driver");

	*panel_handle = NULL;
	*panel_config = (esp_lcd_panel_dev_config_t) {
		.bits_per_pixel = 1,
		.reset_gpio_num = rst_io_num,
	};

	esp_lcd_panel_ssd1306_config_t disp_config = {
		.height = disp_height,
	};
	panel_config->vendor_config = &disp_config;

	ESP_ERROR_CHECK(
		esp_lcd_new_panel_ssd1306(*io_handle, panel_config, panel_handle)
	);

	ESP_ERROR_CHECK(esp_lcd_panel_reset(*panel_handle));
	ESP_ERROR_CHECK(esp_lcd_panel_init(*panel_handle));
	ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(*panel_handle, true));
}
