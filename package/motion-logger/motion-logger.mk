MOTION_LOGGER_VERSION = 1.0
MOTION_LOGGER_SITE = $(BR2_EXTERNAL_MOTION_LOGGER_PATH)/package/motion-logger
MOTION_LOGGER_SITE_METHOD = local

define MOTION_LOGGER_BUILD_CMDS
  $(MAKE) CC="$(TARGET_CC)" CFLAGS="$(TARGET_CFLAGS) -Wall -I. -Iinclude" \
    LDFLAGS="$(TARGET_LDFLAGS)" -C $(@D)
endef

define MOTION_LOGGER_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/build/motion_logger \
		$(TARGET_DIR)/usr/bin/motion_logger
	$(INSTALL) -D -m 0755 $(MOTION_LOGGER_PKGDIR)/motion_run.sh \
		$(TARGET_DIR)/usr/bin/motion_run.sh
endef

# autostart
define MOTION_LOGGER_INSTALL_INITTAB
  grep -q motion_run.sh $(TARGET_DIR)/etc/inittab || \
    echo '::respawn:/usr/bin/motion_run.sh' >> $(TARGET_DIR)/etc/inittab
endef
MOTION_LOGGER_POST_INSTALL_TARGET_HOOKS += MOTION_LOGGER_INSTALL_INITTAB

$(eval $(generic-package))
