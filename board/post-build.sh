#!/bin/sh
set -e

TARGET_DIR="$1"
BOARD_DIR=$(cd "$(dirname "$0")" && pwd)
CONF="$BOARD_DIR/system.conf"
EXTLINUX_DST="$BINARIES_DIR/extlinux/extlinux.conf"

install -m 0644 -D "$BOARD_DIR/extlinux.conf" "$EXTLINUX_DST"
# --- wifi status=okay ---
if grep -q '^BR2_PACKAGE_WIFI=y$' "$BR2_CONFIG"; then
    install -m 0644 -D "$TARGET_DIR/boot/wifi.dtbo" "$BINARIES_DIR/wifi.dtbo"
    sed -i 's|@FDTOVERLAYS@|fdtoverlays /wifi.dtbo|' "$EXTLINUX_DST"
else
    : >"$BINARIES_DIR/wifi.dtbo"
    sed -i '/@FDTOVERLAYS@/d' "$EXTLINUX_DST"
    rm -f "$TARGET_DIR/etc/init.d/S40wifi" \
        "$TARGET_DIR/etc/wpa_supplicant.conf" \
        "$TARGET_DIR/boot/wifi.dtbo" \
        "$TARGET_DIR/usr/share/motion-logger/wifi-enabled"
    rm -f "$TARGET_DIR/usr/bin/iw" \
        "$TARGET_DIR/usr/bin/wpa_cli" \
        "$TARGET_DIR/usr/sbin/wpa_supplicant" \
        "$TARGET_DIR/etc/network/if-up.d/wpasupplicant"
    rm -f "$TARGET_DIR/etc/init.d/S50dropbear" \
        "$TARGET_DIR/usr/sbin/dropbear"
    rm -rf "$TARGET_DIR/etc/dropbear"
fi

# --- root password ---
ROOT_PASSWORD=""
if [ -f "$CONF" ]; then
    . "$CONF"
fi

SHADOW="$TARGET_DIR/etc/shadow"

if [ -f "$SHADOW" ]; then
    if [ -n "$ROOT_PASSWORD" ]; then
        HASH=$(printf '%s' "$ROOT_PASSWORD" | openssl passwd -6 -stdin)
        sed -i "s|^root:[^:]*:|root:${HASH}:|" "$SHADOW"
        echo "post-build: root password applied"
    else
        sed -i 's|^root:[^:]*:|root::|' "$SHADOW"
        echo "post-build: ROOT_PASSWORD not set, root password left empty"
    fi
fi
