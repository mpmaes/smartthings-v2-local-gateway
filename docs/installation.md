# Build and installation

**High risk:** This changes persistent encrypted root volumes. Ensure you have independent off-device backups of your original root image, FIT boot files, and LVM metadata, and know how to access U-Boot over serial. Never flash an image from another hub.

## 1. Enter U-Boot and reach the `HUBV2>` prompt

Open the serial console and press a key immediately when powering on the hub. The easiest way is to hold a key down while plugging in the hub's power; for example, hold Enter or any letter key until the `HUBV2>` prompt appears. If the hub finishes booting without stopping, power it off and try again while holding the key from before power is applied.

## 2. Get a diagnostic shell

At `HUBV2>`:

```sh
setenv bootargs 'console=ttymxc0,115200 lvmroot=vg_emmc:lv_root:ext4 init=/bin/sh'
run bootcmd
```

Bring up Ethernet if needed:

```sh
ip link set eth0 up
udhcpc -i eth0 -n -q
```

## 3. Build the serial bridge on Ubuntu / WSL

```sh
sudo apt install gcc-arm-linux-gnueabihf squashfs-tools u-boot-tools cpio
arm-linux-gnueabihf-gcc -O2 -Wall -o serialbridge src/serialbridge.c
file serialbridge
```

The result should be an ARM hard-float ELF with interpreter `/lib/ld-linux-armhf.so.3`.

## 4. Extract your own root filesystem

On the hub, the decrypted original root is `/dev/mapper/hub_root`:

```sh
dd if=/dev/mapper/hub_root of=/hub/data/rootfs-original.img bs=1M
```

Transfer it to your workstation over a trusted LAN and verify its SHA-256 against the hub copy. In WSL:

```sh
sudo unsquashfs -d squashfs-root rootfs-original.img
sudo cp -a squashfs-root squashfs-custom
sudo install -m 755 serialbridge squashfs-custom/usr/local/bin/serialbridge
sudo install -m 755 scripts/radio-supervisor squashfs-custom/usr/local/bin/radio-supervisor
sudo install -m 755 scripts/radio-gateway squashfs-custom/etc/init.d/radio-gateway
```

## 5. Change SysV startup

Remove the HubCore and updater **start** links in runlevels 2 through 5, and remove their watchdog health checks. Keep the watchdog daemon itself running.

```sh
for level in 2 3 4 5; do
  sudo rm -f "squashfs-custom/etc/rc${level}.d/S99hubcore"
  sudo rm -f "squashfs-custom/etc/rc${level}.d/S24updater"
done
sudo rm -f squashfs-custom/etc/watchdog.d/hubcore-watchdog.sh
sudo rm -f squashfs-custom/etc/watchdog.d/updater-watchdog.sh
sudo ln -s ../init.d/radio-gateway squashfs-custom/etc/rc5.d/S98radio-gateway
sudo ln -s ../init.d/radio-gateway squashfs-custom/etc/rc0.d/K20radio-gateway
sudo ln -s ../init.d/radio-gateway squashfs-custom/etc/rc6.d/K20radio-gateway
sudo mksquashfs squashfs-custom rootfs-custom-v3.img -comp lzo -b 131072 -noappend -no-xattrs
```

The tested root filesystem used SquashFS 4, LZO, 131072-byte blocks. Ensure the image fits in the decrypted replacement LV.

## 6. Install to a NEW LUKS volume

On the hub, create a uniquely named **inactive** 80 MiB LV, never the currently mounted `lv_root`. The example uses `lv_root.v3`; use a free name on your system. Keep the OTP-derived passphrase entirely on the hub.

```sh
lvcreate --config 'global { locking_type = 0 }' -L 80M -n lv_root.v3 vg_emmc
/usr/sbin/get_key | cryptsetup luksFormat --type luks1 --batch-mode --cipher aes-xts-plain64 --key-size 256 --key-file - /dev/vg_emmc/lv_root.v3
/usr/sbin/get_key | cryptsetup luksOpen --key-file - /dev/vg_emmc/lv_root.v3 hub_root_v3
```

Transfer `rootfs-custom-v3.img` to `/hub/data/rootfs-custom-v3.img` and compare hashes. Write to the **decrypted** mapping only:

```sh
dd if=/hub/data/rootfs-custom-v3.img of=/dev/mapper/hub_root_v3 bs=1M conv=fsync
cmp -n "$(wc -c < /hub/data/rootfs-custom-v3.img)" /hub/data/rootfs-custom-v3.img /dev/mapper/hub_root_v3
sync
cryptsetup luksClose hub_root_v3
```

## 7. Switch root from signed initramfs

Do not rename the mounted root. Reboot to U-Boot and enter the built-in early initramfs shell:

```sh
setenv bootargs 'console=ttymxc0,115200 lvmroot=vg_emmc:lv_root:ext4 shell=before:mountcrypto'
run bootcmd
```

At `Starting shell before mountcrypto`:

```sh
mkdir -p /run/lock
lvm vgscan --mknodes
lvm vgchange -ay vg_emmc
lvm lvs -o lv_name,lv_size,lv_attr vg_emmc
```

Confirm the original root is not mounted and that your backup LV name is unused. Preserve the original, promote the new LV, then resume boot:

```sh
lvm lvrename vg_emmc lv_root lv_root.backup_custom
lvm lvrename vg_emmc lv_root.v3 lv_root
exit
```

**Adapt the backup name to your actual LVM layout.** If a rename fails, do not exit the maintenance shell until you have restored a valid `lv_root` name. The original signed bootloader/kernel/initramfs are not replaced.

## 8. Validate unattended boot

Confirm the boot log reports `Starting SmartThings Radio Gateway`, both TCP ports are reachable, and Zigbee2MQTT and Z-Wave JS UI reconnect. Test an unattended power cycle only after both services work.

## Complete root-filesystem change manifest

The preparation script applies **all changes made to the extracted root filesystem** in the tested V3 build. No changes to `/etc/network/interfaces`, `/etc/gpio.toml`, `/etc/inittab`, `/etc/default/watchdog`, or `/etc/watchdog.conf` were needed.

### Added regular files (3)

| Path in root filesystem | Purpose |
| --- | --- |
| `/usr/local/bin/serialbridge` | Cross-compiled ARMv7 TCP-to-UART bridge (built from `src/serialbridge.c`) |
| `/usr/local/bin/radio-supervisor` | Supervises and restarts each bridge |
| `/etc/init.d/radio-gateway` | Releases GPIO 9 LOW and GPIO 22 HIGH, starts both bridges, handles stop/restart |

### Added SysV symbolic links (3)

- `/etc/rc5.d/S98radio-gateway` → `../init.d/radio-gateway`
- `/etc/rc0.d/K20radio-gateway` → `../init.d/radio-gateway`
- `/etc/rc6.d/K20radio-gateway` → `../init.d/radio-gateway`

### Removed SysV start links (8)

- `/etc/rc2.d/S99hubcore`
- `/etc/rc3.d/S99hubcore`
- `/etc/rc4.d/S99hubcore`
- `/etc/rc5.d/S99hubcore`
- `/etc/rc2.d/S24updater`
- `/etc/rc3.d/S24updater`
- `/etc/rc4.d/S24updater`
- `/etc/rc5.d/S24updater`

### Removed watchdog health-check scripts (2)

- `/etc/watchdog.d/hubcore-watchdog.sh`
- `/etc/watchdog.d/updater-watchdog.sh`

The **hardware watchdog daemon remains enabled** (`/etc/rc5.d/S25watchdog` and `/etc/default/watchdog` are preserved). Other original services and shutdown links remain unchanged. The preparation script does not edit encrypted volumes, FIT images, or LVM metadata; those are separate installation operations.

### Reproducible preparation

After extracting your own original root filesystem and compiling `serialbridge`, run from the repository root:

```sh
sudo sh scripts/prepare-rootfs.sh squashfs-custom ./serialbridge
sudo mksquashfs squashfs-custom rootfs-custom-v3.img -comp lzo -b 131072 -noappend -no-xattrs
```

The script only modifies the specified extracted directory and is repeatable. Do not point it at the hub's live `/` filesystem.
