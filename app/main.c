#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "led_desc.h"
#include "led.h"
#include "font.h"
#include "image.h"
#include "image_data.h"
#include "esp32.h"
#include "board.h"
#include "welcome_page.h"
#include "cpu_tick.h"
#include "wifi.h"
#include "mloop.h"
#include "st7789.h"

int main(void)
{
	uint32_t t0, t1;

	board_lowlevel_init();
	board_init();

	t0 = (uint32_t)cpu_get_us();
	welcome_page_display();
	t1 = (uint32_t)cpu_get_us();
	printf("[PREF] welcome_page: %u us\n", t1 - t0);

	wifi_init();
	wifi_page_display();
	wifi_wait_connected();

	cpu_register_periodic_callback(cpu_periodic_callback);
	main_loop_init();

	t0 = (uint32_t)cpu_get_us();
	main_page_display();
	t1 = (uint32_t)cpu_get_us();
	printf("[PREF] main_page: %u us\n", t1 - t0);

	while (1)
	{
		main_loop();
	}
}
