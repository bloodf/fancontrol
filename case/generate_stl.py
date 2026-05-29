#!/usr/bin/env python3
"""Generate STL files for FanControl ESP32-C3 enclosure variants."""

import os
import shutil
import numpy as np
from manifold3d import Manifold, CrossSection

OUT_DIR = os.path.dirname(os.path.abspath(__file__))
STL_DIR = os.path.join(OUT_DIR, "stl")

# --- Tolerances ---
TOL = 0.3

# --- Wall & Structure ---
WALL = 2.0
FLOOR = 1.6
FLOOR_JOIN = 0.05
LID_T = 1.6
LID_JOIN = 0.06
CORNER_R = 3.0
M3_CLEARANCE_D = 3.4
M3_HEAD_D = 6.4
M3_HEAD_RECESS_H = 1.0
M3_POST_D = 7.0
M3_PILOT_D = 2.6
POST_CORNER_PAD = 9.0
LIP_H = 2.0
LIP_W = 1.4

# --- ESP32-C3 SuperMini ---
ESP_W = 18.0
ESP_L = 23.0
ESP_SUPPORT_H = 1.2
ESP_RAIL_H = 3.2
ESP_RAIL_T = 1.1
USB_W = 8.8
USB_H = 3.6
USB_CLEARANCE = 0.8
USB_TUNNEL_DEPTH = 10.0

# --- DC-022 barrel jack from supplied drawing ---
DC_PANEL_HOLE_D = 12.0
DC_BODY_D = 13.7
DC_CLEARANCE_L = 19.0

# --- 3A mini buck module from linked listing ---
BUCK_W = 12.0
BUCK_L = 17.0
BUCK_H = 5.5

# --- Perforated prototype board / terminal-board reference ---
PERF_T = 1.6

# --- 0.96" 128x64 OLED module ---
OLED096_PCB_L = 27.3
OLED096_PCB_W = 27.3
OLED096_VIEW_L = 23.0
OLED096_VIEW_W = 13.0
OLED_PCB_T = 1.6
OLED_CAPTURE_CLEARANCE = 0.35
OLED_MOUNT_INSET = 2.5
OLED_MOUNT_BOSS_D = 4.2
OLED_MOUNT_PILOT_D = 1.5
OLED_MOUNT_BOSS_H = 2.2

# --- KY-040 rotary encoder module ---
ENC_PCB_L = 31.0
ENC_PCB_W = 19.0
ENC_SHAFT_D = 7.4

# --- Fan wire side pass-through ---
FAN_WIRE_HOLE_D = 4.8

# --- 4-pin PWM fan header holder ---
FAN_HEADER_PIN_COUNT = 4
FAN_HEADER_PITCH = 2.54
FAN_HEADER_PIN_HOLE_D = 1.4
FAN_HEADER_HOLDER_DEPTH = 6.0
FAN_HEADER_HOLDER_Y_MARGIN = 2.0
FAN_HEADER_HOLDER_Z_MARGIN = 2.8

# --- 4-pin PWM fan connector window ---
FAN_PWM_CONNECTOR_WINDOW_Y = 14.0
FAN_PWM_CONNECTOR_WINDOW_Z = 6.8

# --- Lid status LED ---
# Standard 5 mm through-hole LED. The front aperture is smaller than the body
# bore so the lens dome can peek through while the cylindrical body stays inside.
STATUS_LED_TIP_HOLE_D = 4.4
STATUS_LED_BODY_BORE_D = 5.4
STATUS_LED_HOLDER_OD = 8.6
STATUS_LED_HOLDER_H = 6.0
STATUS_LED_MASK_T = 0.8
STATUS_LED_LID_Y = 8.5

# --- Vented DHT22 side bay ---
# Mercado Livre DHT22 module is listed as 25 x 15 x 7 mm without terminals.
DHT_BAY_Y = 26.0
DHT_BAY_Z = 15.4
DHT_HOLDER_DEPTH = 8.0
DHT_RAIL_T = 0.9
DHT_TAB_X = 0.8
DHT_TAB_Y = 4.0
DHT_TAB_Z = 3.0
DHT_TAB_OVERLAP = 0.2
DHT_VENT_SPAN_Y = 20.0
DHT_VENT_SLOT_Y = 1.3
DHT_VENT_SLOT_Z = 12.0
DHT_VENT_COUNT = 7
PAD = 4.0
CYL_N = 32


VARIANTS = [
    {
        "slug": "final_oled096_encoder",
        "label": "Final 0.96 OLED + rotary encoder",
        "size": (66.0, 48.0, 26.0),
        "esp": {"x": 12.0, "y": 3.0, "rotated": False, "usb": "front"},
        "buck": {"x": 36.0, "y": 7.0},
        "dc_y": 34.0,
        "fan_wire_hole": {"y": 28.5},
        "status_led": {},
        "sensor_bay": {"side": "left", "y": 26.5},
        "top_oled": {"kind": "096", "x": 3.4, "y": 9.5},
        "top_encoder": {"x": 47.5, "y": 24.0},
    },
    {
        "slug": "final_oled096_encoder_pwm_header",
        "label": "Final 0.96 OLED + rotary encoder + PWM fan header",
        "size": (66.0, 48.0, 26.0),
        "esp": {"x": 12.0, "y": 3.0, "rotated": False, "usb": "front"},
        "buck": {"x": 36.0, "y": 7.0},
        "dc_y": 34.0,
        "fan_header": {"side": "right", "y": 28.5},
        "status_led": {},
        "sensor_bay": {"side": "left", "y": 26.5},
        "top_oled": {"kind": "096", "x": 3.4, "y": 9.5},
        "top_encoder": {"x": 47.5, "y": 24.0},
    },
    {
        "slug": "final_oled096_encoder_pwm_connector",
        "label": "Final 0.96 OLED + rotary encoder + PWM fan connector window",
        "size": (66.0, 48.0, 26.0),
        "esp": {"x": 12.0, "y": 3.0, "rotated": False, "usb": "front"},
        "buck": {"x": 36.0, "y": 7.0},
        "dc_y": 34.0,
        "fan_connector_window": {"side": "right", "y": 28.5},
        "status_led": {},
        "sensor_bay": {"side": "left", "y": 26.5},
        "top_oled": {"kind": "096", "x": 3.4, "y": 9.5},
        "top_encoder": {"x": 47.5, "y": 24.0},
    },
]


def rounded_box(w, l, h, r):
    """Box with rounded vertical edges using hull of four cylinders."""
    r = min(r, w / 2 - 0.01, l / 2 - 0.01)
    cs = CrossSection.circle(r, CYL_N)
    corners = Manifold()
    for x, y in [(r, r), (w - r, r), (r, l - r), (w - r, l - r)]:
        corners += Manifold.extrude(cs, h).translate([x, y, 0])
    return corners.hull()


def cylinder_at(x, y, z, d, h, n=CYL_N):
    cs = CrossSection.circle(d / 2, n)
    return Manifold.extrude(cs, h).translate([x, y, z])


def box_at(x, y, z, w, l, h):
    return Manifold.cube([w, l, h]).translate([x, y, z])


def lid_screw_positions(ext_w, ext_l):
    margin = WALL + M3_POST_D / 2
    return [
        (margin, margin),
        (ext_w - margin, margin),
        (margin, ext_l - margin),
        (ext_w - margin, ext_l - margin),
    ]


def corner_post_pad(px, py, ext_w, ext_l, inner_h, outer_clip):
    x = 0 if px < ext_w / 2 else ext_w - POST_CORNER_PAD
    y = 0 if py < ext_l / 2 else ext_l - POST_CORNER_PAD
    return box_at(x, y, FLOOR, POST_CORNER_PAD, POST_CORNER_PAD, inner_h) ^ outer_clip


def add_lid_screw_posts(part, spec):
    ext_w, ext_l, inner_h = spec["size"]
    outer_clip = rounded_box(ext_w, ext_l, FLOOR + inner_h, CORNER_R)
    for px, py in lid_screw_positions(ext_w, ext_l):
        post = cylinder_at(px, py, FLOOR, M3_POST_D, inner_h)
        pilot = cylinder_at(px, py, FLOOR - 0.1, M3_PILOT_D, inner_h + 0.2)
        part += corner_post_pad(px, py, ext_w, ext_l, inner_h, outer_clip)
        part = part + post - pilot
    return part


def add_esp32_tray(part, cfg):
    x = cfg["x"]
    y = cfg["y"]
    z = FLOOR - FLOOR_JOIN
    if cfg.get("rotated"):
        part += box_at(x, y, z, ESP_L, ESP_W, ESP_SUPPORT_H + FLOOR_JOIN)
        part += box_at(x, y - ESP_RAIL_T, z, ESP_L, ESP_RAIL_T, ESP_RAIL_H + FLOOR_JOIN)
        part += box_at(x, y + ESP_W, z, ESP_L, ESP_RAIL_T, ESP_RAIL_H + FLOOR_JOIN)
        part += box_at(x + ESP_L, y - ESP_RAIL_T, z,
                       ESP_RAIL_T, ESP_W + ESP_RAIL_T * 2, ESP_RAIL_H + FLOOR_JOIN)
    else:
        part += box_at(x, y, z, ESP_W, ESP_L, ESP_SUPPORT_H + FLOOR_JOIN)
        part += box_at(x - ESP_RAIL_T, y, z, ESP_RAIL_T, ESP_L, ESP_RAIL_H + FLOOR_JOIN)
        part += box_at(x + ESP_W, y, z, ESP_RAIL_T, ESP_L, ESP_RAIL_H + FLOOR_JOIN)
        part += box_at(x - ESP_RAIL_T, y + ESP_L, z,
                       ESP_W + ESP_RAIL_T * 2, ESP_RAIL_T, ESP_RAIL_H + FLOOR_JOIN)
    return part


def add_buck_tray(part, cfg):
    x = cfg["x"]
    y = cfg["y"]
    z = FLOOR - FLOOR_JOIN
    rail_h = BUCK_H + 1.0 + FLOOR_JOIN
    part += box_at(x - 1.2, y, z, 1.2, BUCK_L, rail_h)
    part += box_at(x + BUCK_W, y, z, 1.2, BUCK_L, rail_h)
    part += box_at(x - 1.2, y - 1.2, z, BUCK_W + 2.4, 1.2, rail_h)
    return part


def cut_usb(part, spec):
    cfg = spec["esp"]
    x = cfg["x"]
    y = cfg["y"]
    depth = USB_TUNNEL_DEPTH
    usb_w = USB_W + USB_CLEARANCE
    usb_h = USB_H + USB_CLEARANCE
    r = usb_h / 2
    if cfg["usb"] == "left":
        cx = -0.2
        cy = y + ESP_W / 2
        cz = FLOOR + 0.6 + usb_h / 2
        slot = box_at(cx, cy - usb_w / 2 + r, cz - r,
                      depth, usb_w - usb_h, usb_h)
        slot += cylinder_at(0, 0, 0, usb_h, depth).rotate([0, 90, 0]).translate(
            [cx, cy - usb_w / 2 + r, cz]
        )
        slot += cylinder_at(0, 0, 0, usb_h, depth).rotate([0, 90, 0]).translate(
            [cx, cy + usb_w / 2 - r, cz]
        )
        part -= slot
    else:
        cx = x + ESP_W / 2
        cy = -0.2
        cz = FLOOR + 0.6 + usb_h / 2
        slot = box_at(cx - usb_w / 2 + r, cy, cz - r,
                      usb_w - usb_h, depth, usb_h)
        slot += cylinder_at(0, 0, 0, usb_h, depth).rotate([-90, 0, 0]).translate(
            [cx - usb_w / 2 + r, cy, cz]
        )
        slot += cylinder_at(0, 0, 0, usb_h, depth).rotate([-90, 0, 0]).translate(
            [cx + usb_w / 2 - r, cy, cz]
        )
        part -= slot
    return part


def cut_fan_wire_hole(part, spec):
    cfg = spec.get("fan_wire_hole")
    if not cfg:
        return part

    ext_w, _, inner_h = spec["size"]
    y = cfg["y"]
    z = cfg.get("z", FLOOR + inner_h / 2)

    hole = cylinder_at(0, 0, 0, FAN_WIRE_HOLE_D + TOL, WALL + 0.6, n=32)
    hole = hole.rotate([0, 90, 0]).translate([ext_w - WALL - 0.3, y, z])
    part -= hole

    return part


def fan_header_pin_centers(center_y):
    start = center_y - FAN_HEADER_PITCH * (FAN_HEADER_PIN_COUNT - 1) / 2
    return [start + FAN_HEADER_PITCH * i for i in range(FAN_HEADER_PIN_COUNT)]


def add_fan_header_holder(part, spec):
    cfg = spec.get("fan_header")
    if not cfg:
        return part

    if cfg.get("side", "right") != "right":
        return part

    ext_w, _, inner_h = spec["size"]
    center_y = cfg.get("y", 28.5)
    center_z = cfg.get("z", FLOOR + inner_h / 2)
    depth = cfg.get("depth", FAN_HEADER_HOLDER_DEPTH)
    holder_len = (
        FAN_HEADER_PITCH * (FAN_HEADER_PIN_COUNT - 1) +
        FAN_HEADER_HOLDER_Y_MARGIN * 2
    )
    holder_top = center_z + FAN_HEADER_HOLDER_Z_MARGIN

    # The holder grows from the floor so the base still prints without
    # internal support. Pins slide through the side wall and the tall bore.
    part += box_at(
        ext_w - WALL - depth,
        center_y - holder_len / 2,
        FLOOR - FLOOR_JOIN,
        depth + WALL,
        holder_len,
        holder_top - FLOOR + FLOOR_JOIN,
    )

    hole_len = depth + WALL + 0.8
    hole_x = ext_w - WALL - depth - 0.4
    for pin_y in fan_header_pin_centers(center_y):
        hole = cylinder_at(0, 0, 0, FAN_HEADER_PIN_HOLE_D, hole_len, n=16)
        hole = hole.rotate([0, 90, 0]).translate([hole_x, pin_y, center_z])
        part -= hole

    return part


def cut_fan_connector_window(part, spec):
    cfg = spec.get("fan_connector_window")
    if not cfg:
        return part

    if cfg.get("side", "right") != "right":
        return part

    ext_w, _, inner_h = spec["size"]
    center_y = cfg.get("y", 28.5)
    center_z = cfg.get("z", FLOOR + inner_h / 2)
    window_y = cfg.get("window_y", FAN_PWM_CONNECTOR_WINDOW_Y)
    window_z = cfg.get("window_z", FAN_PWM_CONNECTOR_WINDOW_Z)

    part -= box_at(
        ext_w - WALL - 0.4,
        center_y - window_y / 2,
        center_z - window_z / 2,
        WALL + 0.8,
        window_y,
        window_z,
    )

    return part


def add_status_led_holder(lid, spec):
    cfg = spec.get("status_led")
    if cfg is None:
        return lid

    esp = spec["esp"]
    encoder = spec.get("top_encoder", {})
    x = cfg.get("x", encoder.get("x", esp["x"] + ESP_W / 2))
    y = cfg.get("y", STATUS_LED_LID_Y)

    holder = cylinder_at(x, y, LID_T - LID_JOIN, STATUS_LED_HOLDER_OD,
                         STATUS_LED_HOLDER_H + LID_JOIN, n=32)
    tip = cylinder_at(x, y, -0.1, STATUS_LED_TIP_HOLE_D + TOL,
                      STATUS_LED_MASK_T + 0.2, n=32)
    body = cylinder_at(
        x,
        y,
        STATUS_LED_MASK_T,
        STATUS_LED_BODY_BORE_D + TOL,
        LID_T + STATUS_LED_HOLDER_H - STATUS_LED_MASK_T + 0.2,
        n=32,
    )

    lid = lid + holder - tip - body

    return lid


def add_sensor_bay(part, spec, z):
    cfg = spec.get("sensor_bay")
    if not cfg:
        return part

    y = cfg["y"]
    if cfg.get("side", "left") != "left":
        return part

    x = WALL
    y0 = y - DHT_BAY_Y / 2
    z0 = z - DHT_BAY_Z / 2

    # The wall is the outside face of the pocket. The bay is open at the top
    # so it prints without an internal roof over the DHT22 module.
    part += box_at(x, y0, FLOOR - FLOOR_JOIN,
                   DHT_HOLDER_DEPTH, DHT_BAY_Y, z0 - FLOOR + FLOOR_JOIN)
    side_h = z0 + DHT_BAY_Z - FLOOR
    part += box_at(x, y0 - DHT_RAIL_T, FLOOR - FLOOR_JOIN,
                   DHT_HOLDER_DEPTH, DHT_RAIL_T, side_h + FLOOR_JOIN)
    part += box_at(x, y0 + DHT_BAY_Y, FLOOR - FLOOR_JOIN,
                   DHT_HOLDER_DEPTH, DHT_RAIL_T, side_h + FLOOR_JOIN)

    tab_x = x + DHT_HOLDER_DEPTH - DHT_TAB_X
    lower_tab_z = z0 - DHT_TAB_OVERLAP
    tab_h = DHT_TAB_Z + DHT_TAB_OVERLAP
    # Low stops overlap the bottom rail so the bay prints without an internal
    # roof or floating islands. The closed lid prevents the sensor lifting out.
    for ty in (y0 + 2.0, y0 + DHT_BAY_Y - DHT_TAB_Y - 2.0):
        part += box_at(tab_x, ty, lower_tab_z, DHT_TAB_X, DHT_TAB_Y, tab_h)

    return part


def cut_sensor_vents(part, spec, z):
    cfg = spec.get("sensor_bay")
    if not cfg:
        return part

    y = cfg["y"]
    if cfg.get("side", "left") != "left":
        return part

    y_start = y - DHT_VENT_SPAN_Y / 2
    y_pitch = (DHT_VENT_SPAN_Y - DHT_VENT_SLOT_Y) / max(DHT_VENT_COUNT - 1, 1)
    z0 = z - DHT_VENT_SLOT_Z / 2
    for i in range(DHT_VENT_COUNT):
        part -= box_at(
            -0.2,
            y_start + i * y_pitch,
            z0,
            WALL + 0.5,
            DHT_VENT_SLOT_Y,
            DHT_VENT_SLOT_Z,
        )

    return part


def oled_dims(kind):
    return OLED096_PCB_L, OLED096_PCB_W, OLED096_VIEW_L, OLED096_VIEW_W


def make_base(spec):
    ext_w, ext_l, inner_h = spec["size"]
    ext_h = inner_h + FLOOR + LID_T
    base_h = ext_h - LID_T
    inner_w = ext_w - WALL * 2
    inner_l = ext_l - WALL * 2
    dc_z = FLOOR + inner_h / 2
    sensor_z = spec.get("sensor_bay", {}).get("z", FLOOR + DHT_BAY_Z / 2)

    outer = rounded_box(ext_w, ext_l, base_h, CORNER_R)
    cavity = rounded_box(inner_w, inner_l, base_h + 0.2,
                         max(CORNER_R - WALL / 2, 0.5))
    base = outer - cavity.translate([WALL, WALL, FLOOR])

    base = add_esp32_tray(base, spec["esp"])
    base = add_buck_tray(base, spec["buck"])
    base = add_sensor_bay(base, spec, sensor_z)
    base = add_fan_header_holder(base, spec)
    base = add_lid_screw_posts(base, spec)

    base = cut_usb(base, spec)
    base = cut_fan_wire_hole(base, spec)
    base = cut_fan_connector_window(base, spec)
    base = cut_sensor_vents(base, spec, sensor_z)

    dc = cylinder_at(0, 0, 0, DC_PANEL_HOLE_D + TOL, WALL + 0.6)
    # After rotate([90, 0, 0]), the cylinder spans negative Y. Place its
    # endpoint outside the rear wall so it cuts through y=(ext_l-wall)..ext_l.
    dc = dc.rotate([90, 0, 0]).translate([ext_w / 2, ext_l + 0.2, dc_z])
    base -= dc

    dc_clearance_z = FLOOR + 1.0
    base -= box_at(
        ext_w / 2 - DC_BODY_D / 2 - 1.0,
        ext_l - WALL - DC_CLEARANCE_L,
        dc_clearance_z,
        DC_BODY_D + 2.0,
        DC_CLEARANCE_L,
        base_h - dc_clearance_z + 0.2,
    )

    return base


def make_lid_lip(spec):
    ext_w, ext_l, _ = spec["size"]
    inner_w = ext_w - WALL * 2
    inner_l = ext_l - WALL * 2
    outer = rounded_box(
        inner_w - TOL * 2,
        inner_l - TOL * 2,
        LIP_H + LID_JOIN,
        max(CORNER_R - WALL / 2, 0.5),
    ).translate([WALL + TOL, WALL + TOL, LID_T - LID_JOIN])
    inner = rounded_box(
        inner_w - TOL * 2 - LIP_W * 2,
        inner_l - TOL * 2 - LIP_W * 2,
        LIP_H + 0.2,
        max(CORNER_R - WALL / 2 - LIP_W, 0.5),
    ).translate([WALL + TOL + LIP_W, WALL + TOL + LIP_W, LID_T - 0.1])
    return outer - inner


def cut_lid_m3_holes(lid, spec):
    ext_w, ext_l, _ = spec["size"]
    for px, py in lid_screw_positions(ext_w, ext_l):
        lid -= cylinder_at(px, py, -0.1, M3_CLEARANCE_D, LID_T + 0.2, n=32)
        lid -= cylinder_at(px, py, -0.1, M3_HEAD_D, M3_HEAD_RECESS_H + 0.1, n=32)
    return lid


def add_top_oled_holder(lid, feature):
    pcb_l, pcb_w, _, _ = oled_dims(feature["kind"])
    rail_h = OLED_PCB_T + OLED_CAPTURE_CLEARANCE
    rail_t = 1.0
    clearance = 0.4
    x = feature["x"]
    y = feature["y"]

    # Three-sided alignment pocket. The OLED PCB is secured by screws into
    # vertical plastic bosses, avoiding printed overhang lips.
    lid += box_at(x - clearance - LID_JOIN,
                  y - rail_t - clearance,
                  LID_T - LID_JOIN,
                  pcb_l + clearance * 2 + LID_JOIN,
                  rail_t,
                  rail_h + LID_JOIN)
    lid += box_at(x - clearance - LID_JOIN,
                  y + pcb_w + clearance,
                  LID_T - LID_JOIN,
                  pcb_l + clearance * 2 + LID_JOIN,
                  rail_t,
                  rail_h + LID_JOIN)
    lid += box_at(x - rail_t - clearance,
                  y - clearance - LID_JOIN,
                  LID_T - LID_JOIN,
                  rail_t,
                  pcb_w + clearance * 2 + LID_JOIN * 2,
                  rail_h + LID_JOIN)

    for hx in (x + OLED_MOUNT_INSET, x + pcb_l - OLED_MOUNT_INSET):
        for hy in (y + OLED_MOUNT_INSET, y + pcb_w - OLED_MOUNT_INSET):
            boss = cylinder_at(hx, hy, LID_T - LID_JOIN, OLED_MOUNT_BOSS_D,
                               OLED_MOUNT_BOSS_H + LID_JOIN, n=20)
            pilot = cylinder_at(hx, hy, LID_T - 0.1, OLED_MOUNT_PILOT_D,
                                OLED_MOUNT_BOSS_H + 0.2, n=16)
            lid += boss - pilot
    return lid


def cut_top_oled(lid, feature):
    pcb_l, pcb_w, view_l, view_w = oled_dims(feature["kind"])
    x = feature["x"] + (pcb_l - view_l) / 2
    y = feature["y"] + (pcb_w - view_w) / 2
    lid -= box_at(x, y, -0.1, view_l, view_w, LID_T + 0.2)
    return lid


def add_top_encoder_holder(lid, feature):
    rail_h = 1.4
    rail_t = 1.0
    clearance = 0.4
    x = feature["x"] - ENC_PCB_L / 2
    y = feature["y"] - ENC_PCB_W / 2
    lid += box_at(x - clearance - LID_JOIN,
                  y - rail_t - clearance,
                  LID_T - LID_JOIN,
                  ENC_PCB_L + clearance * 2 + LID_JOIN,
                  rail_t,
                  rail_h + LID_JOIN)
    lid += box_at(x - clearance - LID_JOIN,
                  y + ENC_PCB_W + clearance,
                  LID_T - LID_JOIN,
                  ENC_PCB_L + clearance * 2 + LID_JOIN,
                  rail_t,
                  rail_h + LID_JOIN)
    lid += box_at(x - rail_t - clearance,
                  y - clearance - LID_JOIN,
                  LID_T - LID_JOIN,
                  rail_t,
                  ENC_PCB_W + clearance * 2 + LID_JOIN * 2,
                  rail_h + LID_JOIN)
    return lid


def cut_top_encoder(lid, feature):
    lid -= cylinder_at(feature["x"], feature["y"], -0.1,
                       ENC_SHAFT_D + TOL, LID_T + 0.2, n=32)
    return lid


def make_lid(spec):
    ext_w, ext_l, _ = spec["size"]
    lid = rounded_box(ext_w, ext_l, LID_T, CORNER_R)
    lid += make_lid_lip(spec)
    lid = cut_lid_m3_holes(lid, spec)

    lid = add_status_led_holder(lid, spec)

    if "top_oled" in spec:
        lid = cut_top_oled(lid, spec["top_oled"])
        lid = add_top_oled_holder(lid, spec["top_oled"])

    if "top_encoder" in spec:
        lid = cut_top_encoder(lid, spec["top_encoder"])
        lid = add_top_encoder_holder(lid, spec["top_encoder"])

    return lid


def export_stl(manifold, filepath):
    mesh = manifold.to_mesh()
    verts = mesh.vert_properties[:, :3]
    tris = mesh.tri_verts

    from stl import mesh as stl_mesh

    stl = stl_mesh.Mesh(np.zeros(len(tris), dtype=stl_mesh.Mesh.dtype))
    for i, tri in enumerate(tris):
        for j in range(3):
            stl.vectors[i][j] = verts[tri[j]]
    stl.save(filepath)


def export_variant(spec):
    variant_dir = os.path.join(STL_DIR, spec["slug"])
    os.makedirs(variant_dir, exist_ok=True)

    base_path = os.path.join(variant_dir, "base.stl")
    lid_path = os.path.join(variant_dir, "lid.stl")
    export_stl(make_base(spec), base_path)
    export_stl(make_lid(spec), lid_path)
    return base_path, lid_path


if __name__ == "__main__":
    if os.path.isdir(STL_DIR):
        shutil.rmtree(STL_DIR)
    os.makedirs(STL_DIR, exist_ok=True)

    for spec in VARIANTS:
        ext_w, ext_l, inner_h = spec["size"]
        ext_h = inner_h + FLOOR + LID_T
        print(f"{spec['slug']}: {ext_w:.1f} x {ext_l:.1f} x {ext_h:.1f} mm")
        base_path, lid_path = export_variant(spec)
        print(f"  -> {base_path}")
        print(f"  -> {lid_path}")

    print("Done!")
