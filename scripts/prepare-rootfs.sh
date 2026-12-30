#!/bin/sh
# Apply tested SmartThings V2 rootfs changes to an EXTRACTED SquashFS tree.
# Run from repository root: sudo sh scripts/prepare-rootfs.sh /path/to/squashfs-custom /path/to/serialbridge
set -eu
[ "$#" -eq 2 ] || { echo "Usage: $0 EXTRACTED_ROOTFS ARM_SERIALBRIDGE" >&2; exit 2; }
ROOT=${1%/}; BIN=$2
[ -d "$ROOT/etc/rc5.d" ] && [ -d "$ROOT/etc/watchdog.d" ] && [ -f "$ROOT/etc/gpio.toml" ] || { echo "Not an extracted SmartThings root filesystem" >&2; exit 1; }
[ -f "$BIN" ] || { echo "Missing compiled serialbridge" >&2; exit 1; }
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
install -D -m 755 "$BIN" "$ROOT/usr/local/bin/serialbridge"
install -D -m 755 "$SCRIPT_DIR/radio-supervisor" "$ROOT/usr/local/bin/radio-supervisor"
install -D -m 755 "$SCRIPT_DIR/radio-gateway" "$ROOT/etc/init.d/radio-gateway"
for level in 2 3 4 5; do
    rm -f "$ROOT/etc/rc${level}.d/S99hubcore" "$ROOT/etc/rc${level}.d/S24updater"
done
rm -f "$ROOT/etc/watchdog.d/hubcore-watchdog.sh" "$ROOT/etc/watchdog.d/updater-watchdog.sh"
ln -sfn ../init.d/radio-gateway "$ROOT/etc/rc5.d/S98radio-gateway"
ln -sfn ../init.d/radio-gateway "$ROOT/etc/rc0.d/K20radio-gateway"
ln -sfn ../init.d/radio-gateway "$ROOT/etc/rc6.d/K20radio-gateway"
sh -n "$ROOT/etc/init.d/radio-gateway"
sh -n "$ROOT/usr/local/bin/radio-supervisor"
echo "Prepared extracted rootfs: $ROOT"
