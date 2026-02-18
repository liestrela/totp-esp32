#include "util.h"
#include "hw/i2c.h"

#define I2C_BUS_PORT 0

void
init_i2c_bus(i2c_master_bus_handle_t *bus,
             i2c_master_bus_config_t *config,
             gpio_num_t sda_io_num,
             gpio_num_t scl_io_num)
{
	LOG("Initializing IIC bus");

	*bus = NULL;
	*config = (i2c_master_bus_config_t) {
		.clk_source = I2C_CLK_SRC_DEFAULT,
		.glitch_ignore_cnt = 7,
		.i2c_port = I2C_BUS_PORT,
		.sda_io_num = sda_io_num,
		.scl_io_num = scl_io_num,
		.flags.enable_internal_pullup = true,
	};

	ESP_ERROR_CHECK(i2c_new_master_bus(config, bus));
}
