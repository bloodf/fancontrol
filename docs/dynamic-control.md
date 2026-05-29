# Dynamic Fan Control

The default control mode in firmware v1.2.0+. Replaces the "set fixed % per °C threshold" approach with a continuous, parameterised curve that stays quiet around the target and then ramps naturally toward the ceiling.

## Formula

```
rampStart = max(minTempC, targetC + hysteresisC)
norm      = clamp((tempC - rampStart) / (maxTempC - rampStart), 0, 1)
smooth    = norm * norm * (3 - 2 * norm)
curve     = smooth ^ exponent
speed = minSpeed + (maxSpeed - minSpeed) * curve
```

Below `rampStart`, the fan holds at `minSpeed`. Above `rampStart`, the smoothstep curve starts gently, becomes more responsive in the middle, and eases into `maxSpeed`. This removes the abrupt jump that a simple power curve can create near the target.

A `rampStep` cap (% per 250 ms tick) prevents abrupt PWM jumps — the fan accelerates and decelerates linearly toward the calculated target.

## Parameters

| Parameter | Default | Range | Effect |
|-----------|---------|-------|--------|
| `minTempC` | 24 °C | 0–80 | Low bound used for curve preview/tuning. |
| `maxTempC` | 45 °C | `minTempC+1` – 100 | At or above: fan stays at `maxSpeed`. |
| `targetC` | 30 °C | `minTempC` – `maxTempC` | Quiet target; ramp starts at `targetC + hysteresisC`. |
| `minSpeed` | 20 % | 0–100 | Floor speed. Set to 0 to allow full stop, >= 10 to keep airflow. |
| `maxSpeed` | 85 % | 0–100 | Ceiling speed. Default avoids full blast unless you choose it. |
| `exponent` | 1.2 | 0.2–5.0 | < 1 = earlier response; > 1 = quieter/later response. |
| `hysteresisC` | 0.7 °C | 0–5 | Dead band above `targetC` before the ramp begins. |
| `rampStep` | 1 %/tick | 1–50 | Max change per fan-update tick (every 250 ms). 1 = ~4 %/sec slew. |

## Curve Examples

| Goal | Exponent | minSpeed | maxSpeed |
|------|---------:|---------:|---------:|
| **Very quiet** | 1.8 | 10 | 75 |
| **Natural** *(default)* | 1.2 | 20 | 85 |
| **Earlier cooling** | 0.8 | 25 | 100 |
| **Fixed slow** | 1.0 | 30 | 30 (force constant) |

## API

### REST

`GET /api/dynamic` → current config JSON.

`POST /api/dynamic` with any subset of the parameters above, e.g.
```json
{ "targetC": 32.0, "exponent": 1.2, "rampStep": 5 }
```
Persists to LittleFS at `/dynamic.json`. Bounds are enforced server-side.

### MQTT (Home Assistant)

- `fancontrol/<clientId>/cmd/target` — payload = `°C` float (e.g. `33.5`)
- `fancontrol/<clientId>/cmd/speed` — payload = fan speed percentage from `0` to `100`
- `fancontrol/<clientId>/cmd/fan_power` — payload = `ON` or `OFF` for the native Home Assistant fan entity
- `fancontrol/<clientId>/cmd/mode` — payload `dynamic` to engage this controller, `manual` for encoder/web speed control, or `auto` for the active preset curve
- `fancontrol/<clientId>/state` JSON includes fan state, percentage, mode, telemetry, and all dynamic fields

## Coexistence with Presets

The local OLED menu exposes this as `Auto`: it applies the active temperature preset curve. The older internal preset modes still exist for compatibility, but the user-facing local menu is Manual / Auto / Dynamic.

| Use Dynamic when… | Use Preset when… |
|---|---|
| Cabinet has a single thermal hotspot | Fan must respond differently to humidity |
| You want one number to retune (`targetC`) | You want explicit `(temp, %)` waypoints |
| You want smooth ramps without dead steps | You want a flat plateau in a specific range |

## Tuning Procedure

1. Set `minTempC` to your idle cabinet temperature (often ambient + 2 °C).
2. Set `maxTempC` to "danger zone" (50–60 °C for SSD / VRM).
3. Choose `targetC` slightly above `minTempC` (e.g. ambient + 5 °C).
4. Start with `exponent = 1.2`. If the fan feels noisy too early, raise toward 1.6–2.0. If it under-cools, drop toward 0.8–1.0.
5. Watch the live curve preview in the **Dynamic** tab of the web UI. The dashed yellow line marks `targetC`; the green line marks the actual ramp start.
6. Save. The board persists settings across reboots.

## Implementation

- `include/fan_controller.h` — `DynamicConfig`, `setDynamicConfig`, `getDynamicConfig`
- `src/fan_controller.cpp::dynamicSpeed()` — smoothstep formula and bounds
- `src/fan_controller.cpp::rampToward()` — smooth slew limiter
- `src/fan_controller.cpp::loadDynamic()` / `saveDynamic()` — `/dynamic.json` persistence
- `src/web_server.cpp` — `GET/POST /api/dynamic`
- `src/mqtt_ha.cpp` — native HA fan entity, MQTT commands, state fields, and dynamic config entities
