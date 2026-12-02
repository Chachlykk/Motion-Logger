WIFI_VERSION = 1.0
WIFI_SITE = $(BR2_EXTERNAL_MOTION_LOGGER_PATH)/package/wifi
WIFI_SITE_METHOD = local
WIFI_DEPENDENCIES = host-dtc dropbear iw wpa_supplicant

WIFI_CREDS = $(BR2_EXTERNAL_MOTION_LOGGER_PATH)/board/system.conf

define WIFI_BUILD_CMDS
	$(HOST_DIR)/bin/dtc -@ -I dts -O dtb \
		-o $(@D)/wifi.dtbo $(@D)/wifi.dtso
endef

define WIFI_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/S40wifi \
		$(TARGET_DIR)/etc/init.d/S40wifi

	$(INSTALL) -D -m 0644 $(@D)/wifi.dtbo \
		$(TARGET_DIR)/boot/wifi.dtbo

	rm -f $(TARGET_DIR)/etc/wpa_supplicant.conf

	if [ -f "$(WIFI_CREDS)" ]; then \
		. "$(WIFI_CREDS)"; \
		umask 077; \
		printf 'ctrl_interface=/var/run/wpa_supplicant\nupdate_config=1\nnetwork={\n\tssid="%s"\n\tpsk="%s"\n}\n' \
			"$$WIFI_SSID" "$$WIFI_PSK" \
			> $(TARGET_DIR)/etc/wpa_supplicant.conf; \
	fi
	mkdir -p $(TARGET_DIR)/usr/share/motion-logger
	touch $(TARGET_DIR)/usr/share/motion-logger/wifi-enabled
endef

$(eval $(generic-package))
