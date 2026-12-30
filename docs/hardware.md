# Hardware

Tested: SmartThings Hub V2, PGC 431 RevE, NXP i.MX6SoloLite (ARMv7), Linux 6.6.50.

## Debug UART

A **3.3 V** USB-to-TTL adapter connects to the board's debug console at 115200 baud, 8N1. Connect hub TX to adapter RX, hub RX to adapter TX, and common GND. **Never connect adapter 5 V.** The included confirmed pinout photo labels all three test pads. Confirm the labeled pads against your board before soldering.

## Radio interfaces

| Function | Linux device | Settings |
| --- | --- | --- |
| Debug console | `/dev/ttymxc0` | 115200 8N1 |
| Zigbee | `/dev/ttymxc2` | 115200, hardware RTS/CTS |
| Z-Wave | `/dev/ttymxc1` | 115200, no hardware flow control |

The original `/hub/root/etc/hubcore/stConfig` identifies `zb: ttymxc2` and `zw: ttymxc1`.

## Radio reset GPIOs

- GPIO **9**: Zigbee reset is asserted HIGH. Drive **LOW** to run.
- GPIO **22**: Z-Wave reset is asserted LOW. Drive **HIGH** to run.

These values were verified experimentally on the tested board. Both must be released during boot.

## Confirmed pinout photo

![SmartThings V2 UART pads labeled TX, RX, and GND](../images/smartthings-v2-uart-pinout.png)
