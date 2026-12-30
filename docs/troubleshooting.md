# Troubleshooting

| Symptom | Check |
| --- | --- |
| TCP `ECONNREFUSED` | Hub IP/DHCP, bridge process, TCP listener and firewall. In minimal `init=/bin/sh` boot the service does not start automatically. |
| Zigbee EZSP `sequence:-1` timeout | GPIO 9 must be LOW; HIGH held Zigbee in reset on the tested board. Confirm UART 115200 RTS/CTS and use legacy `ezsp` driver. |
| Z-Wave ACK timeout | GPIO 22 must be HIGH. Confirm UART 115200, flow control `none`. |
| `Permission denied` running from `/hub/data` | The partition is normally mounted `noexec`. Custom root installs the executable under `/usr/local/bin`. |
| `cryptsetup` read-lock error in minimal shell | Mount writable tmpfs on `/run`, create `/run/lock`, and retry. |
| Reboots after disabling HubCore | Remove HubCore-specific watchdog check, but keep hardware watchdog servicing. An automatic root-volume replacement was also observed; its exact trigger was not proven. |
| Normal boot has no shell prompt | Production SysV boot has no console getty. Use U-Boot and the signed initramfs debug hook for maintenance. |

## Recovery notes

Do not boot `recovery.fit` casually: its factory-reset paths can reformat storage and reset radios. Maintain off-device backups of your own original root, FIT images, and LVM metadata. From the early initramfs shell, a preserved original root LV can be renamed back to `lv_root` if necessary. Always check active LV names before renaming.
