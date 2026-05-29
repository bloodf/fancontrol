# FanControl

ESP32-C3 PWM fan controller for small homelab cabinets, network shelves, router closets, and similar enclosed gear.

The project includes:

- PlatformIO firmware with Wi-Fi setup, OLED status, rotary encoder control, DHT22 sensing, PWM fan control, a local web UI, OTA upload, and MQTT Home Assistant discovery.
- An ESPHome alternative configuration for users who prefer ESPHome Native API.
- Parametric case sources and generated STL variants for the current hardware layout.

## Hardware

- ESP32-C3 SuperMini
- 0.96 inch SSD1306 OLED
- KY-040 rotary encoder with push button
- DHT22 module mounted in the vented side bay
- DC-022 barrel jack input
- Mini buck converter
- 4-pin PWM fan wiring or connector variant
- 5 mm blue status LED

See [docs/wiring.md](docs/wiring.md) for pin wiring and [case/README.md](case/README.md) for enclosure variants.

## Firmware Options

### PlatformIO Firmware

This is the main firmware when using the bundled web UI and MQTT Home Assistant discovery.

```bash
pio run
```

Flash firmware and LittleFS web files:

```bash
./flash.sh --ssid "Your WiFi" --password "Your WiFi Password" --port /dev/cu.usbmodem1101
```

To provision MQTT/Home Assistant discovery during flashing:

```bash
./flash.sh \
  --ssid "Your WiFi" \
  --password "Your WiFi Password" \
  --mqtt-host 192.168.1.10 \
  --mqtt-user homeassistant \
  --mqtt-password "mqtt-password" \
  --port /dev/cu.usbmodem1101
```

The script writes Wi-Fi and MQTT files only temporarily before `uploadfs`, then restores or removes them locally.

### ESPHome Firmware

The ESPHome variant is in [esphome/fancontrol.yaml](esphome/fancontrol.yaml).

```bash
cp esphome/secrets.example.yaml esphome/secrets.yaml
esphome run esphome/fancontrol.yaml
```

Do not commit `esphome/secrets.yaml`.

## Web UI

The local UI is served from `data/www/index.html` by the PlatformIO firmware. It uses the device API directly:

- `/api/status`
- `/api/events`
- `/api/dynamic`
- `/api/presets`
- `/api/mqtt`
- `/api/wifi`
- `/api/ota`

The UI is intentionally dependency-free so it can be uploaded to LittleFS without a build step.

## Home Assistant

The PlatformIO firmware supports MQTT discovery. Configure the MQTT broker from the web UI or through `./flash.sh --mqtt-host ...`. When enabled, the device publishes fan, sensor, diagnostic, dynamic-control, preset, and restart entities under the configured MQTT client ID.

The ESPHome variant uses Home Assistant's ESPHome integration through the Native API.

## Case

Regenerate STL files with:

```bash
python case/generate_stl.py
```

Generated files are written under `case/stl/<variant>/`.

## Repository Hygiene

The repository ignores local credentials, PlatformIO build output, ESPHome build output, OS metadata, and local automation state. Before publishing, verify:

```bash
git status --short
pio run
python case/generate_stl.py
```

## License

MIT. See [LICENSE](LICENSE).
