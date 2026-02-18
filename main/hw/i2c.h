#ifndef HW_I2C_H
#define HW_I2C_H

#include "driver/i2c_master.h"
#include "driver/i2c_slave.h"

void init_i2c_bus(i2c_master_bus_handle_t *bus,
                  i2c_master_bus_config_t *config,
				  gpio_num_t sda_io_num,
				  gpio_num_t scl_io_num);

#endif
