# FanControl Wiring Diagram

> Firmware v1.4.0 — 0.96 OLED, rotary-encoder menu, vented DHT22 temperature sensor bay, blue status LED, and M3 screw lid.

## Power Flow

```
                     +12V                          +5V         +3.3V
   +------+  +12V   +----------+  +5V   +-------------+  +---> ESP32-C3 VIN(5V)
   | PSU  |-------->| DC Jack  |---+--->| Buck MP1584 |--+
   | 12V  |  GND    | DC-022   |   |    | Vout=5.0V   |
   +------+----+    +----------+   |    +-------------+
             |                     |           |
             |                     v           v
             |                FAN +12V     Common GND
             |
             +-------------------------------------------> COMMON GND
```

All grounds must be tied together: PSU, buck OUT-, ESP32 GND, fan GND, OLED GND, DHT GND, encoder GND, and status LED cathode.

## Buck Converter

| Pin | Connect to |
|-----|------------|
| IN+ | DC jack center pin, +12 V |
| IN- | DC jack ring, GND |
| OUT+ | ESP32-C3 5V/VIN |
| OUT- | Common GND |

Tune the buck to 5.00 V before plugging in the ESP32.

## ESP32-C3 SuperMini

| ESP32 Pin | Connect to | Purpose |
|-----------|------------|---------|
| 5V / VIN | Buck OUT+ | Power in |
| GND | Common GND | Reference |
| 3.3V | DHT22 VCC, OLED VCC, KY-040 `+` | Sensor, display, encoder module power |
| GPIO 4 | Fan PWM, blue wire | 25 kHz PWM output |
| GPIO 5 | Fan TACH, green wire | RPM sense, `INPUT_PULLUP`, falling edge |
| GPIO 6 | DHT22 DATA | DHT22 in vented side bay |
| GPIO 7 | OLED SCL | I2C clock |
| GPIO 8 | OLED SDA | I2C data |
| GPIO 0 | KY-040 CLK | Encoder A |
| GPIO 1 | KY-040 DT | Encoder B |
| GPIO 3 | KY-040 SW | Encoder push button |
| GPIO 10 | Status LED anode through resistor | Blue lid-mounted status LED |

GPIO 9 stays unused because it is the ESP32-C3 BOOT strapping pin.

## Fan Connectors

The KRE ZB128 4-way, 5.08 mm pitch, 14 mm screw-terminal block stays inside the case. The side wall has one 4.8 mm round pass-through for the four fan wires; feed the wires through, land them in the bornier, then close the lid:

| Terminal | Pin | Fan Wire | Color | Connect to |
|----------|-----|----------|-------|------------|
| `J_FAN` | 1 | GND | Black | Common GND |
| `J_FAN` | 2 | +12V | Yellow | DC jack +12 V |
| `J_FAN` | 3 | TACH | Green | GPIO 5 |
| `J_FAN` | 4 | PWM | Blue | GPIO 4 |

Keep the terminal labels visible on the perfboard silkscreen or marker: `GND`, `+12V`, `TACH`, `PWM`.

Mechanical mounting: cut only as much perfboard as you need to hold the ZB128 and solder jumper wires. The ZB128 pins use every second 2.54 mm perfboard hole, giving the required 5.08 mm pitch. The ESP32, buck, OLED, encoder, and DHT22 connect with wires.

## Optional Side PWM Fan Header Variant

The `final_oled096_encoder_pwm_header` case variant replaces the round fan-wire pass-through with four side pin bores for a 2.54 mm pitch male header. This lets a standard 4-pin PWM fan connector plug into the case without cutting the fan cable.

Pin order is front-to-rear when looking at the right side of the case from outside:

| Side pin | Fan signal | Connect inside to |
|----------|------------|-------------------|
| 1, front-most | GND | Common GND |
| 2 | +12V | DC jack +12 V |
| 3 | TACH | GPIO 5 |
| 4, rear-most | PWM | GPIO 4 |

Use heat-shrink or epoxy on the inside after soldering if the header pins feel loose in the printed bores.

## Recommended Side PWM Connector Window Variant

The `final_oled096_encoder_pwm_connector` case variant is the cleaner no-cut fan cable option. It uses a right-side rectangular window for a real 4-pin PWM fan connector housing instead of individual printed pin bores.

Window size:

| Dimension | Size |
|-----------|------|
| Along connector pins | 14.0 mm |
| Vertical opening | 6.8 mm |

Wire the mounted PWM connector to the same signals:

| Connector signal | Connect inside to |
|------------------|-------------------|
| GND | Common GND |
| +12V | DC jack +12 V |
| TACH | GPIO 5 |
| PWM | GPIO 4 |

## KY-040 Rotary Encoder

| KY-040 Pin | ESP32 Pin |
|------------|-----------|
| `CLK` | GPIO 0 |
| `DT` | GPIO 1 |
| `SW` | GPIO 3 |
| `+` | 3.3 V |
| `GND` | Common GND |

Local UI behavior:

- Rotate in Manual mode: change fan speed from 0 to 100%.
- Press: open/select OLED menu.
- Menu entries: Manual, Auto, Dynamic, WiFi.
- Long press: clear saved WiFi and reboot into setup AP mode.

## DHT22 Sensor

| Module Pin | ESP32 Pin |
|------------|-----------|
| `+` / VCC | 3.3 V |
| Data | GPIO 6 |
| `-` / GND | Common GND |

The DHT22 module mounts in the left-side vented bay with the sensing face toward the outside vertical slots. The printed bay is sized for the Mercado Livre DHT22 module listed as 25 x 15 x 7 mm without terminals, with 26 x 15.4 x 8 mm internal clearance. This keeps the sensor exposed to outside air instead of the heated electronics volume, while keeping the three wires inside the enclosure. The 3-pin breakout module normally includes the pullup, so do not add another unless you switch to a bare sensor.

## SSD1306 0.96 OLED

| OLED Pin | ESP32 Pin |
|----------|-----------|
| VCC | 3.3 V |
| GND | Common GND |
| SCL | GPIO 7 |
| SDA | GPIO 8 |

Firmware is configured for a 128x64 display at I2C address `0x3C`.

Mechanical mounting: place the OLED PCB in the lid pocket with the display facing the lid window, then use small self-tapping screws through the OLED corner holes into the printed plastic bosses. The design does not use heated inserts or overhanging capture lips.

## Blue Status LED

Use a simple 5 mm blue LED in the cylindrical holder near the rotary encoder knob. Insert it from inside the lid; the printed cylinder holds the LED body and the small outside aperture lets only the rounded tip show.

| LED Lead | Connect to |
|----------|------------|
| Anode `+` | ESP32 GPIO 10 through a 220 ohm to 330 ohm resistor |
| Cathode `-` | Common GND |

Firmware behavior:

- Solid on: WiFi connected and normal operation.
- Fast blink: setup AP / pairing mode.
- Slow blink: not connected / trying to reconnect.

## Bill Of Materials

| Qty | Part | Notes |
|----:|------|-------|
| 1 | ESP32-C3 SuperMini / DevKitM-1 | USB-C, native USB-Serial-JTAG |
| 1 | MP1584EN buck module | Adjust to 5.00 V before connecting ESP32 |
| 1 | DC-022 5.5 x 2.1 mm barrel jack | 12 V input |
| 1 | 12 V / >= 2 A PSU | Center positive |
| 1 | 4-pin PWM fan | 120 mm Noctua or similar |
| 1 | KRE ZB128 4-way terminal block, 5.08 mm pitch, 14 mm | Fan `GND`, `+12V`, `TACH`, and `PWM` |
| 1 | DHT22 3-pin module, 25 x 15 x 7 mm without terminals | Mounted in the case's left-side vented sensor bay |
| 1 | SSD1306 0.96 inch OLED 128x64 I2C | Lid-mounted |
| 1 | KY-040 rotary encoder module | Encoder + push button |
| 1 | 5 mm blue LED + 220 ohm to 330 ohm resistor | Lid status LED near rotary encoder knob |
| 1 | Perforated prototype board | Cut as needed for the ZB128 terminal and jumper wires |
| - | Hookup wire | As needed |

## Firmware Behavior

- Dynamic mode: natural smoothstep temperature curve using target/range/exponent/hysteresis.
- Auto mode: uses the active preset temperature curve.
- Manual mode: rotary encoder or web/MQTT sets fan speed from 0 to 100%.
- OLED menu: press encoder to open, rotate to select Manual/Auto/Dynamic/WiFi, press to confirm.
- Status LED: solid when connected, fast blink in pairing/AP mode, slow blink while disconnected.
- WiFi reset: hold encoder for 5 seconds.
- Home Assistant: MQTT auto-discovery publishes a native fan entity, temperature, humidity, RPM, fan mode, active preset, diagnostics, and dynamic configuration values.
