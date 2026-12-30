# SmartThings Hub V2 local Zigbee + Z-Wave gateway

Repurpose a SmartThings Hub V2 (tested PGC 431 RevE) into a standalone Ethernet-connected Zigbee and Z-Wave coordinator. Tested with unattended power cycling, Zigbee2MQTT, Z-Wave JS UI, and Home Assistant.

**Warning:** Advanced firmware modification, LVM and LUKS operations can render a hub unbootable. Back up your own device first. Do not publish OTP keys, network credentials, coordinator backups, or firmware images. The TCP bridges have no authentication; restrict them to a trusted LAN.

## Working configuration

| Radio | UART | TCP | Serial settings | Reset release |
| --- | --- | --- | --- | --- |
| Zigbee EM3587, EZSP v8 | `/dev/ttymxc2` | 6638 | 115200, RTS/CTS | GPIO 9 LOW |
| Z-Wave 500 Series | `/dev/ttymxc1` | 6639 | 115200, no flow control | GPIO 22 HIGH |

- Zigbee2MQTT 2.14.4: use the legacy `ezsp` adapter, not `ember`, with this radio's EZSP v8 firmware.
- Z-Wave JS UI: connect to `tcp://HUB_IP:6639`.
- Network: `eth0` with DHCP; reserve the hub's address on your router.
- Original signed kernel and initramfs remain in place; a custom LUKS-backed SquashFS root starts the bridges.

## Documentation

- [Hardware and serial console](docs/hardware.md)
- [Build and installation](docs/installation.md)
- [Home Assistant integration](docs/home-assistant.md)
- [Troubleshooting and recovery](docs/troubleshooting.md)

## Source

- [`src/serialbridge.c`](src/serialbridge.c): raw bidirectional TCP/serial bridge
- [`scripts/radio-gateway`](scripts/radio-gateway): SysV service and radio reset GPIOs
- [`scripts/radio-supervisor`](scripts/radio-supervisor): restart crashed bridge processes

No proprietary Samsung firmware, device images, photos, or credentials are distributed here.

## Status

One Hub V2 PGC 431 RevE has passed an unattended power-cycle test with both radios. Other board revisions have not been validated. Source scripts were reconstructed from the tested configuration; validate on your own hub.

## Automated rootfs preparation

Run `sudo sh scripts/prepare-rootfs.sh squashfs-custom ./serialbridge` after extracting your own SquashFS. See the [complete root-filesystem change manifest](docs/installation.md#complete-root-filesystem-change-manifest).

## UART pinout

![Confirmed UART TX, RX and GND pins](images/smartthings-v2-uart-pinout.png)
