/*
 * The web server: the page, the WebSocket and what belongs to the station itself.
 *
 * Control messages come through the same server as everything else, and the engine goes to idle
 * if they stop for a second. So nothing in the server task may wait for a slow phone: whole
 * files go through tasks of their own, and a page that takes nothing is left out at once.
 */
#include "station.h"
#include <stdatomic.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "cJSON.h"
#include "driver/temperature_sensor.h"
#include "esp_app_desc.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/message_buffer.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#define PART 4096                            /* sent at once; less than what select() promises, see push() */
#define HICCUP_MS 300u                       /* all pages wait that long for one */
#define DEAF_MS 3000u                        /* a page that takes nothing for this time is closed */

static const char *TAG = "web";
extern const uint8_t page_start[] asm("_binary_station_html_gz_start");
extern const uint8_t page_end[] asm("_binary_station_html_gz_end");

static httpd_handle_t server;
static struct { int fd; bool tell, closing; uint32_t slow; } pages[BRIDGE_CLIENTS];   /* only the server task */
static MessageBufferHandle_t out;            /* from the task of the lines to the server task */
static atomic_bool queued, waiting;
static atomic_int open_pages, holder = -1;
static atomic_uint beat_ms;
static temperature_sensor_handle_t thermometer;

typedef struct { httpd_req_t *r; void (*fn)(httpd_req_t *r); } job;
static QueueHandle_t jobs;

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000) | 1u; }

/* ------------------------------------------------------------ ECU to pages */

void web_message(const uint8_t *frame, uint32_t n)
{
	if (atomic_load(&open_pages) > 0)
		(void)xMessageBufferSend(out, frame, n, 0);     /* full: the page asks again for what is missing */
}

/* Bit k: page k takes data now. lwIP says so only if half of its sending memory is free. */
static unsigned writable(void)
{
	struct timeval none = { 0 };
	unsigned ready = 0;
	fd_set s;
	int top = -1;

	FD_ZERO(&s);
	for (int i = 0; i < BRIDGE_CLIENTS; i++)
		if (pages[i].fd >= 0) {
			FD_SET(pages[i].fd, &s);
			top = pages[i].fd > top ? pages[i].fd : top;
		}
	if (top >= 0 && select(top + 1, NULL, &s, NULL, &none) > 0)
		for (int i = 0; i < BRIDGE_CLIENTS; i++)
			if (pages[i].fd >= 0 && FD_ISSET(pages[i].fd, &s))
				ready |= 1u << i;
	return ready;
}

/*
 * httpd_sess_trigger_close() closes later, and by then the place may belong to somebody else.
 * After this the server finds the end of the connection by itself.
 */
static void hang_up(int i)
{
	pages[i].closing = true;
	ESP_LOGW(TAG, "page %d takes no data, closed", i);
	shutdown(pages[i].fd, SHUT_RDWR);
}

static void send_page(int i, httpd_ws_type_t type, const void *d, size_t n)
{
	httpd_ws_frame_t f = { .final = true, .type = type, .payload = (uint8_t *)d, .len = n };
	if (httpd_ws_send_frame_async(server, pages[i].fd, &f) != ESP_OK)
		hang_up(i);
}

/* In the server task: sends what the ECU said, several messages in one piece. */
static void push(void *arg)
{
	static uint8_t d[PART];
	static size_t n;
	bool more;
	(void)arg;

	atomic_store(&queued, false);
	for (;;) {
		unsigned ready = writable();
		bool wait = false;
		size_t k;

		while ((k = xStreamBufferNextMessageLengthBytes(out)) > 0 && n + k <= sizeof d)
			n += xMessageBufferReceive(out, d + n, sizeof d - n, 0);
		for (int i = 0; i < BRIDGE_CLIENTS; i++) {
			if (pages[i].fd < 0 || pages[i].closing)
				continue;
			if (!(ready >> i & 1u)) {
				uint32_t now = now_ms();
				if (!pages[i].slow)
					pages[i].slow = now;
				if (now - pages[i].slow < HICCUP_MS)
					wait = true;
				else if (now - pages[i].slow > DEAF_MS)
					hang_up(i);
				continue;
			}
			pages[i].slow = 0;
			if (pages[i].tell) {
				char s[48];
				xSemaphoreTake(lock, portMAX_DELAY);
				int c = snprintf(s, sizeof s, "{\"control\":%s,\"locked\":%s}", br.holder == i ? "true" : "false", br.locked ? "true" : "false");
				xSemaphoreGive(lock);
				pages[i].tell = false;
				send_page(i, HTTPD_WS_TYPE_TEXT, s, (size_t)c);
			}
		}
		if (n == 0 || wait)
			break;
		for (int i = 0; i < BRIDGE_CLIENTS; i++)
			if (pages[i].fd >= 0 && !pages[i].closing && ready >> i & 1u)
				send_page(i, HTTPD_WS_TYPE_BINARY, d, n);
		n = 0;
	}
	if (atomic_load(&open_pages) == 0)
		n = 0;
	more = n > 0;
	for (int i = 0; i < BRIDGE_CLIENTS; i++)
		more |= pages[i].fd >= 0 && pages[i].tell;
	atomic_store(&waiting, more);            /* web_flush() calls again */
}

void web_flush(void)
{
	if ((xStreamBufferIsEmpty(out) && !atomic_load(&waiting)) || atomic_exchange(&queued, true))
		return;
	if (httpd_queue_work(server, push, NULL) != ESP_OK)
		atomic_store(&queued, false);
}

/* Every page has to hear who has control now. In the server task. */
static void changed(void)
{
	int n = 0;
	for (int i = 0; i < BRIDGE_CLIENTS; i++)
		if (pages[i].fd >= 0) {
			pages[i].tell = true;
			n++;
		}
	atomic_store(&open_pages, n);
	xSemaphoreTake(lock, portMAX_DELAY);
	atomic_store(&holder, br.holder);
	xSemaphoreGive(lock);
	push(NULL);
}

int web_pages(bool *control)
{
	*control = atomic_load(&holder) >= 0;
	return atomic_load(&open_pages);
}

/* ------------------------------------------------------------ pages to ECU */

static bool same_origin(httpd_req_t *r)
{
	char host[48], origin[64];
	return httpd_req_get_hdr_value_str(r, "Host", host, sizeof host) == ESP_OK &&
		httpd_req_get_hdr_value_str(r, "Origin", origin, sizeof origin) == ESP_OK && bridge_origin_ok(host, origin);
}

static int page_of(int fd)
{
	for (int i = 0; i < BRIDGE_CLIENTS; i++)
		if (pages[i].fd == fd)
			return i;
	return -1;
}

static esp_err_t ws(httpd_req_t *r)
{
	static uint8_t buf[1100];                /* one server task */
	int fd = httpd_req_to_sockfd(r), k;
	httpd_ws_frame_t f = { 0 };

	if (r->method == HTTP_GET) {             /* the handshake is done; a stranger is thrown out */
		if (!same_origin(r))
			return ESP_FAIL;
		k = page_of(-1);
		if (k < 0) {
			static char full[] = "{\"full\":true}";
			f = (httpd_ws_frame_t){ .final = true, .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)full, .len = sizeof full - 1 };
			(void)httpd_ws_send_frame(r, &f);
			return ESP_FAIL;
		}
		pages[k].fd = fd;
		pages[k].closing = false;
		pages[k].slow = 0;
		xSemaphoreTake(lock, portMAX_DELAY);
		bridge_open(&br, k);
		xSemaphoreGive(lock);
		changed();
		return ESP_OK;
	}
	if (httpd_ws_recv_frame(r, &f, 0) != ESP_OK || f.len > sizeof buf)
		return ESP_FAIL;
	f.payload = buf;
	if (f.len && httpd_ws_recv_frame(r, &f, sizeof buf) != ESP_OK)
		return ESP_FAIL;
	k = page_of(fd);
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
		changed();
	}
	return ESP_OK;
}

static void closed(httpd_handle_t h, int fd)
{
	int k = page_of(fd);
	(void)h;
	if (k >= 0) {
		pages[k].fd = -1;
		xSemaphoreTake(lock, portMAX_DELAY);
		bridge_close(&br, k);
		xSemaphoreGive(lock);
		changed();
	}
	close(fd);
}

/* A request that arrives in pieces holds up the server. The configuration only knows whole seconds. */
static esp_err_t opened(httpd_handle_t h, int fd)
{
	struct timeval t = { .tv_usec = 250000 };
	(void)h;
	setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
	setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
	return ESP_OK;
}

/* ------------------------------------------------- whole files, never in the server task */

static void finish(void *arg)
{
	httpd_req_t *r = arg;
	/*
	 * The few sockets are for the pages; see hang_up(). Never SHUT_WR alone: if the other side has gone
	 * already, lwIP of ESP-IDF 5.3 then frees the connection and still uses it in close().
	 */
	shutdown(httpd_req_to_sockfd(r), SHUT_RDWR);
	httpd_req_async_handler_complete(r);
}

static void file_task(void *arg)
{
	job j;
	(void)arg;
	for (;;) {
		if (xQueueReceive(jobs, &j, portMAX_DELAY) != pdTRUE)
			continue;
		struct timeval patient = { .tv_sec = 10 };
		setsockopt(httpd_req_to_sockfd(j.r), SOL_SOCKET, SO_SNDTIMEO, &patient, sizeof patient);
		setsockopt(httpd_req_to_sockfd(j.r), SOL_SOCKET, SO_RCVTIMEO, &patient, sizeof patient);
		httpd_resp_set_hdr(j.r, "Connection", "close");
		j.fn(j.r);
		while (httpd_queue_work(server, finish, j.r) != ESP_OK)
			vTaskDelay(pdMS_TO_TICKS(100));
	}
}

static esp_err_t later(httpd_req_t *r, void (*fn)(httpd_req_t *r))
{
	job j = { .fn = fn };
	if (uxQueueSpacesAvailable(jobs) == 0 || httpd_req_async_handler_begin(r, &j.r) != ESP_OK) {
		httpd_resp_set_status(r, "503 Busy");
		httpd_resp_set_hdr(r, "Retry-After", "2");
		(void)httpd_resp_sendstr(r, "busy, try again");
		return ESP_FAIL;
	}
	(void)xQueueSend(jobs, &j, 0);
	return ESP_OK;
}

static void send_html(httpd_req_t *r)
{
	httpd_resp_set_type(r, "text/html; charset=utf-8");
	httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
	httpd_resp_set_hdr(r, "Cache-Control", "no-cache");
	httpd_resp_set_hdr(r, "X-Frame-Options", "DENY");
	(void)httpd_resp_send(r, (const char *)page_start, page_end - page_start);
}
static esp_err_t get_page(httpd_req_t *r) { return later(r, send_html); }

static void take_update(httpd_req_t *r)
{
	const char *error = NULL;
	int status = update_receive(r, &error);
	if (status != 200)
		httpd_resp_set_status(r, status == 409 ? "409 Conflict" : "400 Bad Request");
	(void)httpd_resp_sendstr(r, error ? error : "ok");
	if (status == 200)
		restart_soon();
}

static esp_err_t post_update(httpd_req_t *r)
{
	if (!same_origin(r) || br.locked)
		return httpd_resp_send_err(r, HTTPD_403_FORBIDDEN, "refused");
	return later(r, take_update);
}

/* ------------------------------------------------------- the station itself */

static esp_err_t get_info(httpd_req_t *r)
{
	static const char *const line[] = { "none", "serial", "can" };
	static char s[700];                      /* one server task */
	const esp_app_desc_t *a = esp_app_get_description();
	bool control;
	float c = 0;
	cJSON *o = cJSON_CreateObject();

	cJSON_AddStringToObject(o, "ssid", cfg.ssid);
	cJSON_AddNumberToObject(o, "channel", cfg.channel);
	cJSON_AddNumberToObject(o, "off_min", cfg.radio_off_min);
	cJSON_AddBoolToObject(o, "locked", br.locked);
	cJSON_AddStringToObject(o, "line", line[lines_state()]);
	cJSON_AddNumberToObject(o, "damaged", lines_damaged());
	cJSON_AddBoolToObject(o, "running", !restart_allowed());
	cJSON_AddNumberToObject(o, "pages", web_pages(&control));
	cJSON_AddStringToObject(o, "version", a->version);
	cJSON_AddStringToObject(o, "date", a->date);
	cJSON_AddStringToObject(o, "part", esp_ota_get_running_partition()->label);
	cJSON_AddNumberToObject(o, "seconds", (double)(esp_timer_get_time() / 1000000));
	cJSON_AddNumberToObject(o, "reset", esp_reset_reason());
	cJSON_AddNumberToObject(o, "free", esp_get_minimum_free_heap_size());
	if (thermometer && temperature_sensor_get_celsius(thermometer, &c) == ESP_OK)
		cJSON_AddNumberToObject(o, "chip_c", (int)c);
	bool ok = o && cJSON_PrintPreallocated(o, s, sizeof s, false);
	cJSON_Delete(o);
	httpd_resp_set_type(r, "application/json");
	httpd_resp_set_hdr(r, "Cache-Control", "no-store");
	return ok ? httpd_resp_sendstr(r, s) : httpd_resp_send_500(r);
}

/* {"ssid", "pass" (empty: as before), "channel", "off_min"} */
static const char *wifi_settings(const char *body)
{
	const char *error = "not understood";
	station_settings s = cfg;
	cJSON *o = cJSON_Parse(body), *a = cJSON_GetObjectItem(o, "ssid"), *b = cJSON_GetObjectItem(o, "pass");
	cJSON *c = cJSON_GetObjectItem(o, "channel"), *m = cJSON_GetObjectItem(o, "off_min");

	if (cJSON_IsString(a) && cJSON_IsString(b)) {
		const char *pass = b->valuestring[0] || br.locked ? b->valuestring : cfg.pass;
		error = bridge_wifi_error(a->valuestring, pass, FACTORY_PASS);
		if (!error && ((c && !(c->valuedouble >= 1 && c->valuedouble <= 11)) || (m && !(m->valuedouble >= 0 && m->valuedouble <= 60))))
			error = "channel 1 to 11, minutes 0 to 60";
		if (!error) {
			strlcpy(s.ssid, a->valuestring, sizeof s.ssid);
			if (pass != cfg.pass)
				strlcpy(s.pass, pass, sizeof s.pass);
			s.channel = c ? (uint8_t)c->valuedouble : s.channel;
			s.radio_off_min = m ? (uint8_t)m->valuedouble : s.radio_off_min;
			if (!store_wifi(&s))
				error = "the memory does not answer";
		}
	}
	cJSON_Delete(o);
	return error;
}

/*
 * A request stopped in the middle, for example on a weak radio. While the engine runs the
 * server does not wait for the rest, because it holds up the pilot. Otherwise 1.5 s.
 */
static esp_err_t patience(httpd_req_t *r, httpd_err_code_t error)
{
	static uint32_t begin, last;             /* only the server task comes here, with one request at a time */
	uint32_t now = now_ms();

	(void)r; (void)error;
	if (now - last > 500u)
		begin = now;
	last = now;
	return restart_allowed() && now - begin < 1250u ? ESP_OK : ESP_FAIL;
}

static esp_err_t post_wifi(httpd_req_t *r)
{
	char body[300];
	const char *error;
	int n = 0, k;

	if (!same_origin(r) || r->content_len >= sizeof body)
		return httpd_resp_send_err(r, HTTPD_403_FORBIDDEN, "refused");
	while (restart_allowed() && n < (int)r->content_len) {
		k = httpd_req_recv(r, body + n, r->content_len - n);
		if (k == HTTPD_SOCK_ERR_TIMEOUT && patience(r, HTTPD_408_REQ_TIMEOUT) == ESP_OK)
			continue;
		if (k <= 0)
			return ESP_FAIL;
		n += k;
	}
	body[n] = 0;
	error = !restart_allowed() || n < (int)r->content_len ? "the engine is running" : update_busy() ? "an update is running" : wifi_settings(body);
	if (error) {
		httpd_resp_set_status(r, "400 Bad Request");
		return httpd_resp_sendstr(r, error);
	}
	restart_soon();
	return httpd_resp_sendstr(r, "ok");
}

static void beat(void *arg) { (void)arg; atomic_store(&beat_ms, now_ms()); }

uint32_t web_alive(void)
{
	(void)httpd_queue_work(server, beat, NULL);
	return (now_ms() - atomic_load(&beat_ms)) / 1000u;
}

void web_start(void)
{
	static const httpd_uri_t u[] = {
		{ .uri = "/", .method = HTTP_GET, .handler = get_page },
		{ .uri = "/ws", .method = HTTP_GET, .handler = ws, .is_websocket = true },
		{ .uri = "/api/info", .method = HTTP_GET, .handler = get_info },
		{ .uri = "/api/wifi", .method = HTTP_POST, .handler = post_wifi },
		{ .uri = "/api/update", .method = HTTP_POST, .handler = post_update },
	};
	httpd_config_t c = HTTPD_DEFAULT_CONFIG();
	temperature_sensor_config_t t = TEMPERATURE_SENSOR_CONFIG_DEFAULT(20, 100);

	for (int i = 0; i < BRIDGE_CLIENTS; i++)
		pages[i].fd = -1;
	out = xMessageBufferCreate(16384);
	jobs = xQueueCreate(4, sizeof(job));
	atomic_store(&beat_ms, now_ms());
#ifndef CONFIG_STATION_EMULATOR              /* the emulator has no thermometer, the driver would wait for ever */
	if (temperature_sensor_install(&t, &thermometer) != ESP_OK || temperature_sensor_enable(thermometer) != ESP_OK)
		thermometer = NULL;
#else
	(void)t;
#endif

	c.open_fn = opened;
	c.close_fn = closed;
	c.max_open_sockets = 12;                 /* 4 pages, the rest for browsers that keep more open than they need */
	c.lru_purge_enable = true;               /* throws out the oldest idle one; a page talks five times per second */
	c.keep_alive_enable = true;              /* finds a phone that went away while the ECU is silent */
	c.keep_alive_idle = 5;
	c.keep_alive_interval = 1;
	c.keep_alive_count = 5;
	c.stack_size = 8192;
	c.task_priority = 10;
	c.core_id = 1;
	if (!out || !jobs || httpd_start(&server, &c) != ESP_OK)
		abort();
	for (size_t i = 0; i < sizeof u / sizeof u[0]; i++)
		ESP_ERROR_CHECK(httpd_register_uri_handler(server, &u[i]));
	ESP_ERROR_CHECK(httpd_register_err_handler(server, HTTPD_408_REQ_TIMEOUT, patience));
	for (int i = 0; i < 2; i++)
		if (xTaskCreate(file_task, "file", 6144, NULL, 4, NULL) != pdPASS)
			abort();
	ESP_LOGI(TAG, "page of %u bytes", (unsigned)(page_end - page_start));
}
