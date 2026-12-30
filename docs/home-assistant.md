# TrueNAS and Home Assistant

## Zigbee2MQTT

Run a separate Zigbee2MQTT instance, using the legacy `ezsp` adapter for the tested EM3587 EZSP v8 firmware. Example:

```yaml
serial:
  port: tcp://HUB_IP:6638
  adapter: ezsp
  baudrate: 115200
  rtscts: false
mqtt:
  server: mqtt://MQTT_BROKER:1883
  base_topic: zigbee2mqtt_stv2
homeassistant:
  enabled: true
permit_join: false
```

The bridge configures hardware RTS/CTS locally; the TCP client uses `rtscts: false`. MQTT Discovery creates devices in Home Assistant. Use a different MQTT base topic from any existing Zigbee2MQTT instance.

## Z-Wave JS UI

The tested TrueNAS catalog app rejected network serial paths, so a Custom App was used. In Z-Wave JS UI set the serial port to `tcp://HUB_IP:6639`. Use persistent application storage and a private session secret. Connect Home Assistant using the Z-Wave JS integration and the Z-Wave JS UI WebSocket endpoint.

Keep ports 6638 and 6639 on your trusted LAN only. Do not expose them through router port forwarding.
