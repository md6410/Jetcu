/* Settings of the station in the flash. Without a working flash it runs with the factory network. */
#include "station.h"
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_mac.h"
#include "nvs_flash.h"

#define SPACE "station"

station_settings cfg;
static const char *TAG = "store";

static bool open_flash(void)
{
	esp_err_t e = nvs_flash_init();
	if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		if (nvs_flash_erase() != ESP_OK)
			return false;
		e = nvs_flash_init();
	}
	return e == ESP_OK;
}

void store_start(void)
{
	station_settings s = { .channel = 6 };
	size_t n = sizeof s.ssid, k = sizeof s.pass;
	uint8_t mac[6] = { 0 };
	nvs_handle_t h;

	if (!open_flash())
		ESP_LOGE(TAG, "no settings, the flash does not answer");
	else if (nvs_open(SPACE, NVS_READONLY, &h) == ESP_OK) {
		if (nvs_get_str(h, "ssid", s.ssid, &n) != ESP_OK || nvs_get_str(h, "pass", s.pass, &k) != ESP_OK)
			s.ssid[0] = s.pass[0] = 0;
		(void)nvs_get_u8(h, "channel", &s.channel);
		(void)nvs_get_u8(h, "off_min", &s.radio_off_min);
		(void)nvs_get_u16(h, "can", &s.can_kbit);
		nvs_close(h);
	}
	if (bridge_wifi_error(s.ssid, s.pass, FACTORY_PASS)) {
		(void)esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
		snprintf(s.ssid, sizeof s.ssid, "Jetcu-%02X%02X", mac[4], mac[5]);
		strcpy(s.pass, FACTORY_PASS);
	}
	if (s.channel < 1 || s.channel > 11)
		s.channel = 6;
	cfg = s;
}

bool store_wifi(const station_settings *s)
{
	nvs_handle_t h;
	bool ok;

	if (nvs_open(SPACE, NVS_READWRITE, &h) != ESP_OK)
		return false;
	ok = nvs_set_str(h, "ssid", s->ssid) == ESP_OK && nvs_set_str(h, "pass", s->pass) == ESP_OK &&
		nvs_set_u8(h, "channel", s->channel) == ESP_OK && nvs_set_u8(h, "off_min", s->radio_off_min) == ESP_OK &&
		nvs_commit(h) == ESP_OK;
	nvs_close(h);
	return ok;
}

void store_can(uint16_t kbit)
{
	nvs_handle_t h;
	if (kbit == cfg.can_kbit)
		return;
	cfg.can_kbit = kbit;                     /* also if the flash fails: once, not again and again */
	if (nvs_open(SPACE, NVS_READWRITE, &h) != ESP_OK)
		return;
	if (nvs_set_u16(h, "can", kbit) == ESP_OK)
		nvs_commit(h);
	nvs_close(h);
}

void store_forget(void)
{
	nvs_handle_t h;
	if (nvs_open(SPACE, NVS_READWRITE, &h) != ESP_OK)
		return;
	nvs_erase_key(h, "ssid");
	nvs_erase_key(h, "pass");
	nvs_commit(h);
	nvs_close(h);
}
