/* A new program for the ESP32 over the network. The old one stays in the other half of the flash. */
#include "station.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include "esp_app_desc.h"
#include "esp_app_format.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_ota_ops.h"

#define PIECE 4096
#define HEAD (sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(esp_app_desc_t))

static const char *TAG = "update";
static atomic_bool busy;

bool update_busy(void) { return atomic_load(&busy); }

/* Reads n bytes, less only at the end or if the page is gone */
static int read_all(httpd_req_t *r, uint8_t *d, size_t n)
{
	size_t at = 0;
	while (at < n) {
		int k = httpd_req_recv(r, (char *)d + at, n - at);     /* waits 10 s, see file_task() */
		if (k <= 0)
			break;
		at += (size_t)k;
	}
	return (int)at;
}

/* Is this the program of the station, and not some other file? */
static const char *look_at(const uint8_t *d, size_t n)
{
	const esp_app_desc_t *a = (const void *)(d + sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t));
	if (n < HEAD || d[0] != ESP_IMAGE_HEADER_MAGIC || a->magic_word != ESP_APP_DESC_MAGIC_WORD)
		return "this is not a program for the station";
	if (strncmp(a->project_name, esp_app_get_description()->project_name, sizeof a->project_name) != 0)
		return "this is not a program for the station";
	return NULL;
}

static const char *store(httpd_req_t *r, uint8_t *d, size_t *left)
{
	const esp_partition_t *p = esp_ota_get_next_update_partition(NULL);
	const char *error = NULL;
	esp_ota_handle_t h;
	bool first = true;

	if (!p || *left > p->size)
		return "the file is too large";
	if (esp_ota_begin(p, OTA_WITH_SEQUENTIAL_WRITES, &h) != ESP_OK)
		return "the memory does not answer";
	while (*left && !error) {
		size_t want = *left < PIECE ? *left : PIECE;
		int n = read_all(r, d, want);
		*left -= (size_t)n;
		if (n < (int)want)
			error = "the file did not arrive completely";
		else if (first)
			error = look_at(d, (size_t)n);
		first = false;
		if (!error && esp_ota_write(h, d, (size_t)n) != ESP_OK)
			error = "the memory does not answer";
	}
	if (error) {
		esp_ota_abort(h);
		return error;
	}
	if (esp_ota_end(h) != ESP_OK)            /* checks the whole program */
		return "the file is damaged";
	return esp_ota_set_boot_partition(p) == ESP_OK ? NULL : "the memory does not answer";
}

int update_receive(httpd_req_t *r, const char **error)
{
	size_t left = r->content_len;
	uint8_t *d;
	int status = 400;

	if (!restart_allowed()) {
		*error = "the engine is running";
		status = 409;
	} else if (atomic_exchange(&busy, true)) {
		*error = "an update is running";
		status = 409;
	} else {
		d = malloc(PIECE);
		*error = d ? store(r, d, &left) : "no memory";
		free(d);
		if (!*error)
			return 200;                      /* busy stays until the restart */
		atomic_store(&busy, false);
	}
	ESP_LOGW(TAG, "refused: %s", *error);
	/* a browser reads the answer only after it has sent everything */
	uint8_t bin[256];
	while (left) {
		int n = read_all(r, bin, left < sizeof bin ? left : sizeof bin);
		if (n <= 0)
			break;
		left -= (size_t)n;
	}
	return status;
}

void update_good(void)
{
	esp_ota_img_states_t s;
	if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &s) == ESP_OK && s == ESP_OTA_IMG_PENDING_VERIFY) {
		esp_ota_mark_app_valid_cancel_rollback();
		ESP_LOGI(TAG, "the new program works and stays");
	}
}
