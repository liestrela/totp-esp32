#include <stdarg.h>
#include <stdio.h>

#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "freertos/FreeRTOS.h"

#include "hw/i2c.h"
#include "hw/video.h"

#include "lvgl.h"

#include "util.h"

#define I2C_BUS_PORT 0

#define DISP_SDA_PIN 2
#define DISP_SCL_PIN 4
#define DISP_RST_PIN 5
#define DISP_CLOCK_HZ 400000
#define DISP_WIDTH 128
#define DISP_HEIGHT 64

#define TICK_DURATION 5

uint8_t disp_fb[DISP_WIDTH*DISP_HEIGHT/8];
_lock_t lvgl_lock;

i2c_master_bus_handle_t i2c_bus;
i2c_master_bus_config_t bus_config;
esp_lcd_panel_io_handle_t io_handle;
esp_lcd_panel_io_i2c_config_t io_config;
esp_lcd_panel_handle_t panel_handle;
esp_lcd_panel_dev_config_t panel_config;

void
flush_fb(lv_display_t *d, const lv_area_t *a, uint8_t *pixels)
{
	esp_lcd_panel_handle_t handle = lv_display_get_user_data(d);

	pixels += 8; /* skip palette */

	uint16_t h_res = lv_display_get_physical_horizontal_resolution(d);
	int x1 = a->x1, x2 = a->x2, y1 = a->y1, y2 = a->y2;

	for (int y=y1; y<=y2; y++) {
		for (int x=x1; x<=x2; x++) {
			uint8_t *buf = disp_fb+h_res*(y>>3)+(x);

			if (pixels[(h_res>>3)*y+(x>>3)]&1<<(7-x%8))
				(*buf) &= ~(1<<(y%8));
			else
				(*buf) |=  (1<<(y%8));

		}
	}

	esp_lcd_panel_draw_bitmap(handle, x1, y1, x2+1, y2+1, disp_fb);
}

bool
flush_notify(esp_lcd_panel_io_handle_t io_panel,
             esp_lcd_panel_io_event_data_t *edata,
             void *ctx)
{
	lv_display_t *d = (lv_display_t *)ctx;
	lv_display_flush_ready(d);
	return false;
}

void
lvgl_tick(void *arg)
{
	lv_tick_inc(TICK_DURATION);
}

void
lvgl_task(void *arg)
{
	LOG("Entering lvgl task");
	uint32_t remaining = 0;

	for (;;) {
		_lock_acquire(&lvgl_lock);
		remaining = lv_timer_handler();
		_lock_release(&lvgl_lock);

		remaining = MAX(remaining, 1000/CONFIG_FREERTOS_HZ);
		remaining = MIN(remaining, 500);
		TASK_DELAY(remaining);
	}
}

void
render_ui(lv_display_t *d)
{
	lv_obj_t *scr, *title, *code;

	scr = lv_display_get_screen_active(d);

	title = lv_label_create(scr);
	lv_label_set_text(title, "RiseUp");
	lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_width(title, lv_display_get_horizontal_resolution(d));
	lv_obj_align(title, LV_ALIGN_CENTER, 0, -12);

	code = lv_label_create(scr);
	lv_label_set_text(code, "666 666");
	lv_obj_set_style_text_align(code, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_width(code, lv_display_get_horizontal_resolution(d));
	lv_obj_align(code, LV_ALIGN_CENTER, 0, 2);
}

void
app_main(void)
{
	lv_init();

	/* hw init */;
	init_i2c_bus(&i2c_bus, &bus_config, DISP_SDA_PIN, DISP_SCL_PIN);
	alloc_disp_io(&i2c_bus, &io_handle, &io_config);
	install_disp_controller(
		&io_handle,
		&panel_handle,
		&panel_config,
		DISP_RST_PIN,
		DISP_HEIGHT
	);

	lv_display_t *display = lv_display_create(DISP_WIDTH, DISP_HEIGHT);
	lv_display_set_user_data(display, panel_handle);
	
	void *fb = NULL;
	LOG("Allocating frame buffer");
	
	size_t fb_size = DISP_HEIGHT*DISP_WIDTH/8 + 8;
	fb = heap_caps_calloc(1, fb_size, MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
	assert(fb);

	lv_display_set_color_format(display, LV_COLOR_FORMAT_I1);
	lv_display_set_buffers(display, fb, NULL, fb_size, LV_DISPLAY_RENDER_MODE_FULL);
	lv_display_set_flush_cb(display, flush_fb);

	LOG("Setting event callback for lvgl frame buffer flush notification");
	const esp_lcd_panel_io_callbacks_t callbacks = {
		.on_color_trans_done = flush_notify,
	};
	esp_lcd_panel_io_register_event_callbacks(io_handle, &callbacks, display);

	LOG("Setting esp_timer as lvgl tick timer");
	const esp_timer_create_args_t lvgl_timer_args = {
		.callback = &lvgl_tick,
		.name = "lvgl_tick"
	};
	esp_timer_handle_t lvgl_timer = NULL;
	ESP_ERROR_CHECK(esp_timer_create(&lvgl_timer_args, &lvgl_timer));
	ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_timer, TICK_DURATION*1000));

	LOG("Initializing lvgl task");
	xTaskCreate(lvgl_task, "lvgl", 4096, NULL, 2, NULL);

	LOG("Render interface");
	_lock_acquire(&lvgl_lock);
	render_ui(display);
	_lock_release(&lvgl_lock);
}
