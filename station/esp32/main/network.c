/* The network of the station: 192.168.4.1, without a way to anywhere else. */
#include "station.h"
#include <string.h>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "sdkconfig.h"

static const char *TAG = "network";

#ifndef CONFIG_STATION_EMULATOR
#include "esp_wifi.h"

void network_start(void)
{
	wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
	wifi_config_t c = { .ap = { .channel = cfg.channel, .max_connection = BRIDGE_CLIENTS, .authmode = WIFI_AUTH_WPA2_WPA3_PSK, .pmf_cfg = { .capable = true } } };

	ESP_ERROR_CHECK(esp_netif_init());
	ESP_ERROR_CHECK(esp_event_loop_create_default());
	esp_netif_create_default_wifi_ap();
	ESP_ERROR_CHECK(esp_wifi_init(&init));
	c.ap.ssid_len = (uint8_t)strlen(cfg.ssid);
	memcpy(c.ap.ssid, cfg.ssid, c.ap.ssid_len);
	memcpy(c.ap.password, cfg.pass, strlen(cfg.pass));
	ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
	ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
	ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &c));
	ESP_ERROR_CHECK(esp_wifi_start());
	ESP_LOGI(TAG, "network %s, http://192.168.4.1", cfg.ssid);
}

void network_off(void)
{
	ESP_LOGI(TAG, "nobody is here: Wi-Fi off until the next start");
	esp_wifi_stop();
}

#else
#include "esp_eth.h"

static esp_eth_handle_t eth;

void network_start(void)
{
	esp_netif_config_t nc = ESP_NETIF_DEFAULT_ETH();
	eth_mac_config_t mc = ETH_MAC_DEFAULT_CONFIG();
	eth_phy_config_t pc = ETH_PHY_DEFAULT_CONFIG();
	esp_netif_ip_info_t ip = { 0 };
	esp_netif_t *n;

	ESP_ERROR_CHECK(esp_netif_init());
	ESP_ERROR_CHECK(esp_event_loop_create_default());
	n = esp_netif_new(&nc);
	ip.ip.addr = ESP_IP4TOADDR(192, 168, 4, 1);
	ip.gw.addr = ESP_IP4TOADDR(192, 168, 4, 2);
	ip.netmask.addr = ESP_IP4TOADDR(255, 255, 255, 0);
	esp_netif_dhcpc_stop(n);
	ESP_ERROR_CHECK(esp_netif_set_ip_info(n, &ip));
	pc.autonego_timeout_ms = 100;
	esp_eth_config_t c = ETH_DEFAULT_CONFIG(esp_eth_mac_new_openeth(&mc), esp_eth_phy_new_dp83848(&pc));
	ESP_ERROR_CHECK(esp_eth_driver_install(&c, &eth));
	ESP_ERROR_CHECK(esp_netif_attach(n, esp_eth_new_netif_glue(eth)));
	ESP_ERROR_CHECK(esp_eth_start(eth));
	ESP_LOGI(TAG, "network %s, http://192.168.4.1", cfg.ssid);
}

void network_off(void)
{
	ESP_LOGI(TAG, "nobody is here: Wi-Fi off until the next start");
	esp_eth_stop(eth);
}
#endif
