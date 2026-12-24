/*
 * Web station of the Jetcu ECU on an ESP32-S3: a Wi-Fi network of its own, one web page and
 * a WebSocket. It carries the messages between the page and the ECU (docs/STATION_LINK.md)
 * and decides nothing about the engine. If this chip stops, the ECU goes to idle or on with
 * its other command source.
 */
#include "station.h"
#include <string.h>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/usb_serial_jtag.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#define GOOD_AFTER_S 20u                     /* a new program that got this far stays */
#define WEB_SILENT_S 15u

static const char *TAG = "station";
bridge br;
SemaphoreHandle_t lock;
static volatile uint32_t restart_ms;         /* 0: no restart wanted */

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000) | 1u; }

void restart_soon(void) { restart_ms = now_ms(); }
bool restart_allowed(void) { return lines_state() == LINE_NONE || !br.running; }

/* The word "forget" on the console (USB socket of the board): back to the factory password. */
static int console_read(void *d, uint32_t n)
{
#ifdef CONFIG_STATION_EMULATOR
	return uart_read_bytes(UART_NUM_0, d, n, 0);
#else
	return usb_serial_jtag_read_bytes(d, n, 0);
#endif
}

static void console_start(void)
{
#ifdef CONFIG_STATION_EMULATOR
	ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, ESP_INTR_FLAG_IRAM));
#else
	usb_serial_jtag_driver_config_t c = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
	ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&c));
#endif
}

static void forget(const char *how)
{
	ESP_LOGW(TAG, "factory password again (%s)", how);
	store_forget();
	restart_soon();
}

static void console_step(void)
{
	static const char word[] = "forget";
	static unsigned at;
	char d[16];
	int n = console_read(d, sizeof d);
	for (int i = 0; i < n; i++) {
		at = d[i] == word[at] ? at + 1 : d[i] == word[0];
		if (!word[at]) {
			at = 0;
			forget("console");
		}
	}
}

/* The BOOT pin held low for five seconds. During the start of the chip it must be free. */
static void boot_pin_step(void)
{
#ifndef CONFIG_STATION_EMULATOR              /* there it is always low */
	static int low;
	low = gpio_get_level(PIN_BOOT) ? 0 : low + 1;
	if (low == 50)
		forget("BOOT pin");
#endif
}

/* LED: short flash - no ECU, half - ECU but no page, on - a page has control, fast - update */
static void led_step(unsigned tick)
{
	bool control, on;
	int n = web_pages(&control);
	if (update_busy() || restart_ms)
		on = tick & 1u;
	else if (lines_state() == LINE_NONE)
		on = tick % 20u == 0;
	else
		on = control ? true : n ? tick % 10u < 8u : tick % 20u < 10u;
	gpio_set_level(PIN_LED, on);
}

/* Every 100 ms, with the lowest priority: everything that has time. */
static void watch(void)
{
	uint32_t used_ms = now_ms();
	bool radio = true, good = false;

	for (unsigned tick = 0;; tick++) {
		bool control;
		uint32_t now;
		vTaskDelay(pdMS_TO_TICKS(100));
		now = now_ms();
		led_step(tick);
		console_step();
		boot_pin_step();
		if (restart_ms && now - restart_ms > 1500u && restart_allowed()) {
			lines_stop();
			esp_restart();
		}
		if (tick % 10u)
			continue;
		if (web_alive() > WEB_SILENT_S) {
			ESP_LOGE(TAG, "the web server hangs");
			esp_restart();
		}
		if (!good && now > 1000u * GOOD_AFTER_S) {
			good = true;
			update_good();
		}
		if (web_pages(&control) > 0)
			used_ms = now;
		if (radio && cfg.radio_off_min && now - used_ms > 60000u * cfg.radio_off_min) {
			radio = false;
			network_off();
		}
	}
}

void app_main(void)
{
	gpio_set_direction(PIN_LED, GPIO_MODE_OUTPUT);
	gpio_set_pull_mode(PIN_BOOT, GPIO_PULLUP_ONLY);
	gpio_set_direction(PIN_BOOT, GPIO_MODE_INPUT);
	lock = xSemaphoreCreateMutex();
#ifdef CONFIG_STATION_EMULATOR              /* a program that does not start, for the test of the update */
	if (strcmp(esp_app_get_description()->version, "broken") == 0)
		abort();
#endif
	store_start();
	bridge_init(&br, strcmp(cfg.pass, FACTORY_PASS) == 0, lines_send, NULL);
	br.can_kbit = cfg.can_kbit;
	console_start();
	lines_start();
	network_start();
	web_start();
	lines_run();
	ESP_LOGI(TAG, "ready");
	watch();
}
