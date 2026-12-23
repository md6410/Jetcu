/*
 * Web station of the Jetcu ECU on an ESP32-S3: a Wi-Fi network of its own, one web page and
 * a WebSocket. It carries the messages between the page and the ECU (docs/STATION_LINK.md)
 * and decides nothing about the engine. If this chip stops, the ECU goes to idle or on with
 * its other command source.
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "bridge.h"
#include "cJSON.h"
#include "driver/gpio.h"
#include "driver/twai.h"
#include "driver/uart.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs_flash.h"

/* Board V7, see hardware/v7: module pins 37, 36, 4, 5, 6, 27 */
#define PIN_TX 43
#define PIN_RX 44
#define PIN_CAN_TX 4
#define PIN_CAN_RX 5
#define PIN_CAN_STANDBY 6
#define PIN_BOOT 0
#define LINE UART_NUM_1
#define BAUD 921600
#define FACTORY_PASS "jetcu-setup"
#define CAN_FROM_STATION 0x1FFFFFF1u
#define CAN_TO_STATION 0x1FFFFFF0u

static const char *TAG = "station";
extern const uint8_t page_start[] asm("_binary_station_html_gz_start");
extern const uint8_t page_end[] asm("_binary_station_html_gz_end");

static bridge br;
static SemaphoreHandle_t lock;               /* guards br and fds */
static int fds[BRIDGE_CLIENTS] = { -1, -1, -1, -1 };
static httpd_handle_t server;
static char ssid[33], pass[64];
static volatile int64_t serial_seen;
static bool can_ready;                       /* changed only while holding lock */

typedef struct { uint16_t len; uint8_t d[JL_LINK_MAX + JL_LINK_EXTRA]; } packet;
static QueueHandle_t outbox;

/* ---------------------------------------------------------------- to the ECU */

static bool serial_works(void) { return esp_timer_get_time() - serial_seen < 1500000; }

static void to_ecu(void *ctx, const uint8_t *d, uint32_t n)
{
	(void)ctx;
	uart_write_bytes(LINE, d, n);
	if (can_ready && !serial_works())
		for (uint32_t i = 0; i < n; i += 8) {
			twai_message_t m = { .extd = 1, .identifier = CAN_FROM_STATION, .data_length_code = n - i < 8 ? n - i : 8 };
			memcpy(m.data, d + i, m.data_length_code);
			if (twai_transmit(&m, pdMS_TO_TICKS(5)) != ESP_OK)
				break;
		}
}

/* -------------------------------------------------------------- from the ECU */

static void take_bytes(jl_link *l, const uint8_t *d, int n)
{
	static packet p;                         /* both callers run in ecu_task */
	while (n-- > 0)
		if (jl_link_byte(l, *d++)) {
			p.len = (uint16_t)(jl_link_len(l) + JL_LINK_EXTRA);
			memcpy(p.d, l->frame, p.len);
			bridge_from_ecu(&br, l);
			(void)xQueueSend(outbox, &p, 0);  /* full: a slow page loses pictures, never the ECU time */
		}
}

/*
 * The CAN bus belongs to the aircraft. The station stays off it as long as the serial line
 * works, and never joins without knowing its speed: a wrong one would disturb everybody.
 */
static void can_open(bool on)
{
	static const struct { uint32_t kbit; twai_timing_config_t t; } speed[] = {
		{ 50, TWAI_TIMING_CONFIG_50KBITS() }, { 100, TWAI_TIMING_CONFIG_100KBITS() },
		{ 125, TWAI_TIMING_CONFIG_125KBITS() }, { 250, TWAI_TIMING_CONFIG_250KBITS() },
		{ 500, TWAI_TIMING_CONFIG_500KBITS() }, { 800, TWAI_TIMING_CONFIG_800KBITS() }, { 1000, TWAI_TIMING_CONFIG_1MBITS() },
	};
	twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(PIN_CAN_TX, PIN_CAN_RX, TWAI_MODE_NORMAL);
	/* only the messages of the station link */
	twai_filter_config_t f = { .acceptance_code = CAN_TO_STATION << 3, .acceptance_mask = 7, .single_filter = true };

	if (on == can_ready)
		return;
	xSemaphoreTake(lock, portMAX_DELAY);
	if (!on) {
		can_ready = false;
		twai_stop();                         /* fails after a bus-off, the next call does not care */
		if (twai_driver_uninstall() != ESP_OK)
			can_ready = true;                /* still recovering: again in the next round */
	} else {
		g.rx_queue_len = 64;
		g.tx_queue_len = 80;
		for (size_t i = 0; i < sizeof speed / sizeof speed[0]; i++)
			if (speed[i].kbit == br.can_kbit && twai_driver_install(&g, &speed[i].t, &f) == ESP_OK) {
				can_ready = twai_start() == ESP_OK;
				if (!can_ready)
					twai_driver_uninstall();
			}
	}
	xSemaphoreGive(lock);
	gpio_set_level(PIN_CAN_STANDBY, !can_ready);
}

/* The speed must be known when the serial line fails, also after a restart. */
static void remember_can(void)
{
	static uint16_t stored;
	nvs_handle_t h;
	if (stored == br.can_kbit || !serial_works() || nvs_open("station", NVS_READWRITE, &h) != ESP_OK)
		return;
	stored = (uint16_t)br.can_kbit;
	if (nvs_set_u16(h, "can", stored) == ESP_OK)
		nvs_commit(h);
	nvs_close(h);
}

static void ecu_task(void *arg)
{
	static jl_link serial, can;
	static uint8_t buf[512];
	int64_t asked = 0;
	(void)arg;
	for (;;) {
		int n = uart_read_bytes(LINE, buf, sizeof buf, pdMS_TO_TICKS(5));
		if (n > 0) {
			uint32_t good = serial.good;
			take_bytes(&serial, buf, n);
			if (serial.good != good)
				serial_seen = esp_timer_get_time();
		}
		if (!serial_seen && esp_timer_get_time() - asked > 1000000) {
			uint8_t hello[JL_LINK_EXTRA];    /* asks for the state of the ECU, with the speed of the bus */
			asked = esp_timer_get_time();
			uart_write_bytes(LINE, hello, jl_link_build(hello, 0x81, 0, NULL, 0));
		}
		remember_can();
		can_open(!serial_works() && br.can_kbit && esp_timer_get_time() > 5000000);
		if (can_ready) {
			twai_message_t m;
			twai_status_info_t s;
			while (twai_receive(&m, 0) == ESP_OK)
				if (m.extd && !m.rtr && m.identifier == CAN_TO_STATION && !serial_works())
					take_bytes(&can, m.data, m.data_length_code);
			if (twai_get_status_info(&s) == ESP_OK) {
				if (s.state == TWAI_STATE_BUS_OFF)
					twai_initiate_recovery();
				else if (s.state == TWAI_STATE_STOPPED)
					twai_start();
			}
		}
	}
}

/* Sends every message of the ECU to all pages. */
static void page_task(void *arg)
{
	static packet p;
	(void)arg;
	for (;;) {
		if (xQueueReceive(outbox, &p, portMAX_DELAY) != pdTRUE)
			continue;
		for (int i = 0; i < BRIDGE_CLIENTS; i++) {
			int fd;
			xSemaphoreTake(lock, portMAX_DELAY);
			fd = fds[i];
			xSemaphoreGive(lock);
			if (fd < 0)
				continue;
			httpd_ws_frame_t f = { .final = true, .type = HTTPD_WS_TYPE_BINARY, .payload = p.d, .len = p.len };
			if (httpd_ws_send_data(server, fd, &f) != ESP_OK)
				httpd_sess_trigger_close(server, fd);
		}
	}
}

/* Tells a page whether it has control. */
static void tell(int client)
{
	char s[48];
	int fd;
	xSemaphoreTake(lock, portMAX_DELAY);
	fd = fds[client];
	snprintf(s, sizeof s, "{\"control\":%s,\"locked\":%s}", br.holder == client ? "true" : "false", br.locked ? "true" : "false");
	xSemaphoreGive(lock);
	if (fd >= 0) {
		httpd_ws_frame_t f = { .final = true, .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)s, .len = strlen(s) };
		(void)httpd_ws_send_frame_async(server, fd, &f);
	}
}

/* ---------------------------------------------------------------------- web */

static bool same_origin(httpd_req_t *r)
{
	char host[48], origin[64];
	return httpd_req_get_hdr_value_str(r, "Host", host, sizeof host) == ESP_OK &&
		httpd_req_get_hdr_value_str(r, "Origin", origin, sizeof origin) == ESP_OK && bridge_origin_ok(host, origin);
}

static int client_of(int fd)
{
	int i, k = -1;
	xSemaphoreTake(lock, portMAX_DELAY);
	for (i = 0; i < BRIDGE_CLIENTS; i++)
		if (fds[i] == fd)
			k = i;
	xSemaphoreGive(lock);
	return k;
}

static esp_err_t get_page(httpd_req_t *r)
{
	httpd_resp_set_type(r, "text/html; charset=utf-8");
	httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
	httpd_resp_set_hdr(r, "Cache-Control", "no-cache");
	httpd_resp_set_hdr(r, "X-Frame-Options", "DENY");
	return httpd_resp_send(r, (const char *)page_start, page_end - page_start);
}

static esp_err_t ws(httpd_req_t *r)
{
	static uint8_t buf[1100];                /* one server task */
	int fd = httpd_req_to_sockfd(r), k;
	httpd_ws_frame_t f = { 0 };

	if (r->method == HTTP_GET) {             /* the handshake is done; a stranger is thrown out */
		if (!same_origin(r))
			return ESP_FAIL;
		xSemaphoreTake(lock, portMAX_DELAY);
		for (k = 0; k < BRIDGE_CLIENTS && fds[k] >= 0; k++) { }
		if (k < BRIDGE_CLIENTS) {
			fds[k] = fd;
			bridge_open(&br, k);
		}
		xSemaphoreGive(lock);
		if (k == BRIDGE_CLIENTS)
			return ESP_FAIL;
		tell(k);
		return ESP_OK;
	}
	if (httpd_ws_recv_frame(r, &f, 0) != ESP_OK || f.len > sizeof buf)
		return ESP_FAIL;
	f.payload = buf;
	if (f.len && httpd_ws_recv_frame(r, &f, sizeof buf) != ESP_OK)
		return ESP_FAIL;
	k = client_of(fd);
	if (k < 0)
		return ESP_FAIL;
	if (f.type == HTTPD_WS_TYPE_BINARY) {
		xSemaphoreTake(lock, portMAX_DELAY);
		bridge_data(&br, k, buf, f.len);
		xSemaphoreGive(lock);
	} else if (f.type == HTTPD_WS_TYPE_TEXT && f.len == 4 && memcmp(buf, "take", 4) == 0) {
		xSemaphoreTake(lock, portMAX_DELAY);
		(void)bridge_take(&br, k);
		xSemaphoreGive(lock);
		for (int i = 0; i < BRIDGE_CLIENTS; i++)
			tell(i);
	}
	return ESP_OK;
}

static void closed(httpd_handle_t h, int fd)
{
	int k = client_of(fd);
	(void)h;
	if (k >= 0) {
		xSemaphoreTake(lock, portMAX_DELAY);
		bridge_close(&br, k);
		fds[k] = -1;
		xSemaphoreGive(lock);
		for (int i = 0; i < BRIDGE_CLIENTS; i++)
			tell(i);
	}
	close(fd);
}

static esp_err_t get_info(httpd_req_t *r)
{
	char s[256];
	cJSON *o = cJSON_CreateObject();
	cJSON_AddStringToObject(o, "ssid", ssid);
	cJSON_AddBoolToObject(o, "locked", br.locked);
	cJSON_AddStringToObject(o, "line", serial_works() ? "serial" : (can_ready ? "can" : "none"));
	bool ok = cJSON_PrintPreallocated(o, s, sizeof s, false);
	cJSON_Delete(o);
	httpd_resp_set_type(r, "application/json");
	return ok ? httpd_resp_sendstr(r, s) : httpd_resp_send_500(r);
}

static void restart(void *arg) { (void)arg; esp_restart(); }

static esp_err_t post_wifi(httpd_req_t *r)
{
	char body[256];
	const char *error = "not understood";
	int n = 0, k;

	if (!same_origin(r) || r->content_len >= sizeof body)
		return httpd_resp_send_err(r, HTTPD_403_FORBIDDEN, "refused");
	while (n < (int)r->content_len) {
		k = httpd_req_recv(r, body + n, r->content_len - n);
		if (k <= 0)
			return ESP_FAIL;
		n += k;
	}
	body[n] = 0;
	cJSON *o = cJSON_Parse(body), *a = cJSON_GetObjectItem(o, "ssid"), *b = cJSON_GetObjectItem(o, "pass");
	if (cJSON_IsString(a) && cJSON_IsString(b)) {
		error = bridge_wifi_error(a->valuestring, b->valuestring, FACTORY_PASS);
		if (!error) {
			nvs_handle_t h;
			error = "the memory does not answer";
			if (nvs_open("station", NVS_READWRITE, &h) == ESP_OK) {
				if (nvs_set_str(h, "ssid", a->valuestring) == ESP_OK && nvs_set_str(h, "pass", b->valuestring) == ESP_OK && nvs_commit(h) == ESP_OK)
					error = NULL;
				nvs_close(h);
			}
		}
	}
	cJSON_Delete(o);
	if (error) {
		httpd_resp_set_status(r, "400 Bad Request");
		return httpd_resp_sendstr(r, error);
	}
	esp_timer_handle_t t;
	esp_timer_create_args_t args = { .callback = restart, .name = "restart" };
	if (esp_timer_create(&args, &t) == ESP_OK)
		esp_timer_start_once(t, 1500000);
	return httpd_resp_sendstr(r, "ok");
}

static void web(void)
{
	httpd_config_t c = HTTPD_DEFAULT_CONFIG();
	c.close_fn = closed;
	c.max_open_sockets = 7;
	c.lru_purge_enable = false;              /* a page with control must not be thrown out */
	c.send_wait_timeout = 1;
	c.stack_size = 8192;
	ESP_ERROR_CHECK(httpd_start(&server, &c));
	const httpd_uri_t u[] = {
		{ .uri = "/", .method = HTTP_GET, .handler = get_page },
		{ .uri = "/ws", .method = HTTP_GET, .handler = ws, .is_websocket = true },
		{ .uri = "/api/info", .method = HTTP_GET, .handler = get_info },
		{ .uri = "/api/wifi", .method = HTTP_POST, .handler = post_wifi },
	};
	for (size_t i = 0; i < sizeof u / sizeof u[0]; i++)
		ESP_ERROR_CHECK(httpd_register_uri_handler(server, &u[i]));
}

/* -------------------------------------------------------------------- start */

static void settings(void)
{
	nvs_handle_t h;
	size_t n = sizeof ssid, k = sizeof pass;
	uint8_t mac[6];
	uint16_t kbit;

	esp_err_t e = nvs_flash_init();
	if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_ERROR_CHECK(nvs_flash_erase());
		e = nvs_flash_init();
	}
	ESP_ERROR_CHECK(e);
	/* the BOOT pin held low for five seconds after the start: back to the factory password */
	gpio_set_pull_mode(PIN_BOOT, GPIO_PULLUP_ONLY);
	gpio_set_direction(PIN_BOOT, GPIO_MODE_INPUT);
	for (int i = 0; gpio_get_level(PIN_BOOT) == 0; i++) {
		if (i == 50) {
			ESP_ERROR_CHECK(nvs_flash_erase());
			ESP_ERROR_CHECK(nvs_flash_init());
			break;
		}
		vTaskDelay(pdMS_TO_TICKS(100));
	}
	if (nvs_open("station", NVS_READONLY, &h) == ESP_OK) {
		if (nvs_get_str(h, "ssid", ssid, &n) != ESP_OK || nvs_get_str(h, "pass", pass, &k) != ESP_OK)
			ssid[0] = pass[0] = 0;
		if (nvs_get_u16(h, "can", &kbit) == ESP_OK)
			br.can_kbit = kbit;
		nvs_close(h);
	}
	if (!ssid[0] || bridge_wifi_error(ssid, pass, FACTORY_PASS)) {
		esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
		snprintf(ssid, sizeof ssid, "Jetcu-%02X%02X", mac[4], mac[5]);
		strcpy(pass, FACTORY_PASS);
	}
}

static void wifi(void)
{
	wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
	wifi_config_t c = { .ap = { .channel = 6, .max_connection = 4, .authmode = WIFI_AUTH_WPA2_WPA3_PSK, .pmf_cfg = { .capable = true } } };

	ESP_ERROR_CHECK(esp_netif_init());
	ESP_ERROR_CHECK(esp_event_loop_create_default());
	esp_netif_create_default_wifi_ap();
	ESP_ERROR_CHECK(esp_wifi_init(&init));
	memcpy(c.ap.ssid, ssid, strlen(ssid));
	c.ap.ssid_len = (uint8_t)strlen(ssid);
	memcpy(c.ap.password, pass, strlen(pass));
	ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
	ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
	ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &c));
	ESP_ERROR_CHECK(esp_wifi_start());
	ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
}

static void lines(void)
{
	uart_config_t u = { .baud_rate = BAUD, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1, .source_clk = UART_SCLK_DEFAULT };

	ESP_ERROR_CHECK(uart_driver_install(LINE, 4096, 4096, 0, NULL, 0));
	ESP_ERROR_CHECK(uart_param_config(LINE, &u));
	ESP_ERROR_CHECK(uart_set_pin(LINE, PIN_TX, PIN_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
	gpio_set_direction(PIN_CAN_STANDBY, GPIO_MODE_OUTPUT);
	gpio_set_level(PIN_CAN_STANDBY, 1);      /* off, see can_open() */
}

void app_main(void)
{
	lock = xSemaphoreCreateMutex();
	outbox = xQueueCreate(24, sizeof(packet));
	bridge_init(&br, true, to_ecu, NULL);
	settings();
	br.locked = strcmp(pass, FACTORY_PASS) == 0;
	lines();
	wifi();
	web();
	xTaskCreatePinnedToCore(ecu_task, "ecu", 4096, NULL, 15, NULL, 1);
	xTaskCreatePinnedToCore(page_task, "pages", 4096, NULL, 10, NULL, 1);
	ESP_LOGI(TAG, "network %s, http://192.168.4.1", ssid);
}
