# FanControl Case Variants

Generated STL files are organized under `case/stl/<variant>/` as `base.stl` and `lid.stl`.

| Variant folder | OLED | LEDs | Nominal body size | Notes |
|----------------|------|------|-------------------|-------|
| `final_oled096_encoder` | 0.96 inch 128x64, lid | blue status LED | 66 x 48 x 29.2 mm | Final hardware: 0.96 OLED, KY-040 rotary encoder, internal ZB128 4-way fan connector, small fan-wire side hole, lid-mounted status LED near the knob, DC jack, vented DHT22 side bay, M3 screw lid. |
| `final_oled096_encoder_pwm_header` | 0.96 inch 128x64, lid | blue status LED | 66 x 48 x 29.2 mm | Experimental four-pin side header holder with individual 2.54 mm pin bores and M3 screw lid. |
| `final_oled096_encoder_pwm_connector` | 0.96 inch 128x64, lid | blue status LED | 66 x 48 x 29.2 mm | Recommended no-cut fan cable variant: replaces the fan-wire pass-through with a right-side rectangular PWM connector window and uses an M3 screw lid. |

No current variant includes external mounting tabs.

Regenerate all STL files with:

```bash
python case/generate_stl.py
```

Mechanical assumptions:

- 0.96 inch OLED board: 27.3 x 27.3 mm, viewport cutout 23.0 x 13.0 mm. The lid has a three-sided alignment pocket and four plastic screw bosses for common corner-hole OLED modules; use small self-tapping screws directly into the plastic bosses, with no heated inserts.
- DC jack: circular 12.0 mm panel hole, plus internal clearance for a 13.7 mm body and solder lugs.
- ESP32-C3 SuperMini: 23 x 18 mm, with a front 9.6 x 4.4 mm rounded USB-C tunnel through the wall and tray area so the connector path stays rounded instead of becoming a square relief cut.
- Status LED: cylindrical underside holder near the rotary encoder knob for a 5 mm blue through-hole LED. The outside aperture is 4.4 mm nominal, the internal bore is 5.4 mm nominal, and the holder cylinder is 8.6 mm OD x 6.0 mm tall so the LED body stays captured inside and only the rounded lens tip shows.
- Buck converter: 17 x 12 mm.
- Controls: KY-040 rotary encoder module, assumed 31 x 19 mm PCB with 7.4 mm shaft clearance. No extra front-panel buttons are used.
- Perfboard: no generic board rails are printed in the base. Use a hand-cut perfboard only as needed for the bornier and soldered jumper wires.
- Fan connector, wire-hole variant: the KRE ZB128 4-way bornier stays inside the case. The side wall has one 4.8 mm round wire pass-through for the four fan wires; connect the wires before closing the lid.
- Fan connector, PWM-header variant: the right side wall has four 1.4 mm pin bores at 2.54 mm pitch, backed by a floor-grown internal holder block. Insert/solder a 4-pin male header so the fan connector plugs into the case without cutting the fan cable.
- Fan connector, PWM-connector-window variant: the right side wall has a rectangular 14.0 x 6.8 mm opening sized for a standard 4-pin PWM fan connector housing. Use this when mounting a real PWM connector in the case instead of exposing individual pins.
- Temperature sensor: DHT22 module mounts in the left-side vented bay, with the sensing face toward the outside vertical slots. The bay is sized for the Mercado Livre DHT22 module listed as 25 x 15 x 7 mm without terminals, with 26 x 15.4 x 8 mm internal clearance. The wires stay inside the enclosure; there is no loose sensor cable pass-through.
- Base floor: solid, with no bottom vent holes. The DHT22 side vents are the only environmental air openings.
- Lid retention: four M3 screws through the lid into floor-grown plastic posts joined into the case corners. The lid has 3.4 mm clearance holes plus 6.4 mm head recesses; the base posts have 2.6 mm pilot holes for direct plastic threading, with no heated inserts.

There is only one DC jack panel hole: the circular 12 mm jack opening on the rear wall. Fan output is the small round side pass-through in `final_oled096_encoder`, the four-pin side header holder in `final_oled096_encoder_pwm_header`, or the rectangular connector window in `final_oled096_encoder_pwm_connector`. The DHT22 uses the left-side vented sensor bay.

Print orientation: print the base bottom-down with the open side up, and print the lid outside-face down. The current STL set is designed to avoid supports inside the enclosure: the OLED is screw-boss mounted, the DHT bay has no roof shelf, and the DHT rails grow from the floor. Base panel holes are allowed to bridge normally; the internal cavity should not need support material.

Firmware note: the current firmware target is `final_oled096_encoder` with a 0.96 inch 128x64 OLED and rotary-encoder menu.
