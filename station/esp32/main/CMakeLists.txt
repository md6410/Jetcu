set(lib ${CMAKE_CURRENT_LIST_DIR}/../../../firmware/lib)
idf_component_register(SRCS main.c store.c network.c lines.c web.c update.c bridge.c ${lib}/comm/jl_link.c ${lib}/comm/jl_proto.c
	INCLUDE_DIRS . ${lib}
	REQUIRES esp_http_server esp_wifi esp_eth nvs_flash json driver esp_driver_tsens esp_driver_usb_serial_jtag app_update esp_app_format
		bootloader_support esp_timer esp_event esp_netif
	EMBED_FILES ${CMAKE_CURRENT_LIST_DIR}/../../dist/station.html.gz)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
