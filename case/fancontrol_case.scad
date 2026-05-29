// ============================================
// FanControl ESP32-C3 Final Case Preview
// ============================================
// Components:
//   - ESP32-C3 SuperMini, 23 x 18 mm
//   - 0.96" SSD1306 OLED, 27.3 x 27.3 mm PCB
//   - KY-040 rotary encoder module, 31 x 19 mm PCB
//   - 3A mini buck module, 17 x 12 mm
//   - DC-022 barrel jack, 12 mm panel hole
//   - 5 mm blue status LED in lid near rotary encoder
//   - small hand-wired perfboard for the fan terminal
//   - 1 x KRE ZB128 4-way 5.08 mm fan terminal block
//   - optional right-side 4-pin PWM fan header holder
//   - DHT22 sensor in left-side vented bay
//   - no extra buttons, no external mounting tabs
// ============================================

show_base = true;
show_lid = true;
explode = 10; // mm separation for preview (0 = assembled)
fan_output = "wire_hole"; // "wire_hole", "pwm_header", or "pwm_connector"

tol = 0.3;
wall = 2.0;
floor_t = 1.6;
floor_join = 0.05;
lid_t = 1.6;
lid_join = 0.06;
corner_r = 3.0;
m3_clearance_d = 3.4;
m3_head_d = 6.4;
m3_head_recess_h = 1.0;
m3_post_d = 7.0;
m3_pilot_d = 2.6;
post_corner_pad = 9.0;
lip_h = 2.0;
lip_w = 1.4;

ext_w = 66.0;
ext_l = 48.0;
inner_h = 26.0;
ext_h = inner_h + floor_t + lid_t;
base_h = ext_h - lid_t;
inner_w = ext_w - wall * 2;
inner_l = ext_l - wall * 2;
screw_positions = [
    [wall + m3_post_d / 2, wall + m3_post_d / 2],
    [ext_w - wall - m3_post_d / 2, wall + m3_post_d / 2],
    [wall + m3_post_d / 2, ext_l - wall - m3_post_d / 2],
    [ext_w - wall - m3_post_d / 2, ext_l - wall - m3_post_d / 2]
];

esp_w = 18.0;
esp_l = 23.0;
esp_x = 12.0;
esp_y = 3.0;
usb_w = 8.8;
usb_h = 3.6;
usb_clearance = 0.8;
usb_cut_w = usb_w + usb_clearance;
usb_cut_h = usb_h + usb_clearance;
usb_r = usb_cut_h / 2;
usb_tunnel_depth = 10.0;

buck_w = 12.0;
buck_l = 17.0;
buck_h = 5.5;
buck_x = 36.0;
buck_y = 7.0;

dc_panel_hole_d = 12.0;
dc_body_d = 13.7;
dc_clearance_l = 19.0;
dc_z = floor_t + inner_h / 2;

fan_wire_hole_d = 4.8;
fan_wire_y = 28.5;
fan_header_pin_count = 4;
fan_header_pitch = 2.54;
fan_header_pin_hole_d = 1.4;
fan_header_holder_depth = 6.0;
fan_header_holder_y_margin = 2.0;
fan_header_holder_z_margin = 2.8;
fan_header_y = 28.5;
fan_header_z = floor_t + inner_h / 2;
fan_pwm_connector_window_y = 14.0;
fan_pwm_connector_window_z = 6.8;
fan_pwm_connector_y = 28.5;
fan_pwm_connector_z = floor_t + inner_h / 2;
status_led_tip_hole_d = 4.4;
status_led_body_bore_d = 5.4;
status_led_holder_od = 8.6;
status_led_holder_h = 6.0;
status_led_mask_t = 0.8;
status_led_x = 47.5;
status_led_y = 8.5;
// Mercado Livre DHT22 module is listed as 25 x 15 x 7 mm without terminals.
dht_bay_y = 26.0;
dht_bay_z = 15.4;
dht_holder_depth = 8.0;
dht_rail_t = 0.9;
dht_tab_x = 0.8;
dht_tab_y = 4.0;
dht_tab_z = 3.0;
dht_tab_overlap = 0.2;
dht_vent_span_y = 20.0;
dht_vent_slot_y = 1.3;
dht_vent_slot_z = 12.0;
dht_vent_count = 7;
dht_sensor_y = 26.5;
dht_sensor_z = floor_t + dht_bay_z / 2;

oled_pcb_l = 27.3;
oled_pcb_w = 27.3;
oled_view_l = 23.0;
oled_view_w = 13.0;
oled_pcb_t = 1.6;
oled_capture_clearance = 0.35;
oled_mount_inset = 2.5;
oled_mount_boss_d = 4.2;
oled_mount_pilot_d = 1.5;
oled_mount_boss_h = 2.2;
oled_x = 3.4;
oled_y = 9.5;
oled_view_x = oled_x + (oled_pcb_l - oled_view_l) / 2;
oled_view_y = oled_y + (oled_pcb_w - oled_view_w) / 2;

enc_pcb_l = 31.0;
enc_pcb_w = 19.0;
enc_x = 47.5;
enc_y = 24.0;
enc_shaft_d = 7.4;

module rounded_box(w, l, h, r) {
    hull() {
        for (x = [r, w - r], y = [r, l - r]) {
            translate([x, y, 0]) cylinder(h = h, r = r, $fn = 32);
        }
    }
}

module lid_screw_post(px, py) {
    x0 = px < ext_w / 2 ? 0 : ext_w - post_corner_pad;
    y0 = py < ext_l / 2 ? 0 : ext_l - post_corner_pad;
    intersection() {
        union() {
            translate([x0, y0, floor_t])
                cube([post_corner_pad, post_corner_pad, inner_h]);
            translate([px, py, floor_t])
                cylinder(h = inner_h, d = m3_post_d, $fn = 32);
        }
        rounded_box(ext_w, ext_l, base_h, corner_r);
    }
}

module sensor_bay() {
    x = wall;
    y0 = dht_sensor_y - dht_bay_y / 2;
    z0 = dht_sensor_z - dht_bay_z / 2;
    tab_x = x + dht_holder_depth - dht_tab_x;
    lower_tab_z = z0 - dht_tab_overlap;
    tab_h = dht_tab_z + dht_tab_overlap;

    translate([x, y0, floor_t - floor_join])
        cube([dht_holder_depth, dht_bay_y, z0 - floor_t + floor_join]);
    side_h = z0 + dht_bay_z - floor_t;
    translate([x, y0 - dht_rail_t, floor_t - floor_join])
        cube([dht_holder_depth, dht_rail_t, side_h + floor_join]);
    translate([x, y0 + dht_bay_y, floor_t - floor_join])
        cube([dht_holder_depth, dht_rail_t, side_h + floor_join]);

    for (ty = [y0 + 2.0, y0 + dht_bay_y - dht_tab_y - 2.0]) {
        translate([tab_x, ty, lower_tab_z])
            cube([dht_tab_x, dht_tab_y, tab_h]);
    }
}

module fan_header_holder() {
    holder_len = fan_header_pitch * (fan_header_pin_count - 1) + fan_header_holder_y_margin * 2;
    holder_top = fan_header_z + fan_header_holder_z_margin;
    translate([ext_w - wall - fan_header_holder_depth,
               fan_header_y - holder_len / 2,
               floor_t - floor_join])
        cube([fan_header_holder_depth + wall,
              holder_len,
              holder_top - floor_t + floor_join]);
}

module base() {
    difference() {
        union() {
            difference() {
                rounded_box(ext_w, ext_l, base_h, corner_r);
                translate([wall, wall, floor_t])
                    rounded_box(inner_w, inner_l, base_h + 0.2, corner_r - wall / 2);
            }

            mount_z = floor_t - floor_join;
            translate([esp_x, esp_y, mount_z]) cube([esp_w, esp_l, 1.2 + floor_join]);
            translate([esp_x - 1.1, esp_y, mount_z]) cube([1.1, esp_l, 3.2 + floor_join]);
            translate([esp_x + esp_w, esp_y, mount_z]) cube([1.1, esp_l, 3.2 + floor_join]);
            translate([esp_x - 1.1, esp_y + esp_l, mount_z]) cube([esp_w + 2.2, 1.1, 3.2 + floor_join]);

            translate([buck_x - 1.2, buck_y, mount_z]) cube([1.2, buck_l, buck_h + 1.0 + floor_join]);
            translate([buck_x + buck_w, buck_y, mount_z]) cube([1.2, buck_l, buck_h + 1.0 + floor_join]);
            translate([buck_x - 1.2, buck_y - 1.2, mount_z]) cube([buck_w + 2.4, 1.2, buck_h + 1.0 + floor_join]);

            sensor_bay();
            if (fan_output == "pwm_header")
                fan_header_holder();
            for (p = screw_positions)
                difference() {
                    lid_screw_post(p[0], p[1]);
                    translate([p[0], p[1], floor_t - 0.1])
                        cylinder(h = inner_h + 0.2, d = m3_pilot_d, $fn = 32);
                }
        }

        translate([esp_x + esp_w / 2 - usb_cut_w / 2 + usb_r,
                   -0.2,
                   floor_t + 0.6])
            cube([usb_cut_w - usb_cut_h, usb_tunnel_depth, usb_cut_h]);
        translate([esp_x + esp_w / 2 - usb_cut_w / 2 + usb_r,
                   -0.2,
                   floor_t + 0.6 + usb_r])
            rotate([-90, 0, 0])
                cylinder(h = usb_tunnel_depth, d = usb_cut_h, $fn = 24);
        translate([esp_x + esp_w / 2 + usb_cut_w / 2 - usb_r,
                   -0.2,
                   floor_t + 0.6 + usb_r])
            rotate([-90, 0, 0])
                cylinder(h = usb_tunnel_depth, d = usb_cut_h, $fn = 24);

        translate([ext_w / 2, ext_l + 0.2, dc_z])
            rotate([90, 0, 0])
                cylinder(h = wall + 0.6, d = dc_panel_hole_d + tol, $fn = 32);

        dc_clearance_z = floor_t + 1.0;
        translate([ext_w / 2 - dc_body_d / 2 - 1.0,
                   ext_l - wall - dc_clearance_l,
                   dc_clearance_z])
            cube([dc_body_d + 2.0, dc_clearance_l, base_h - dc_clearance_z + 0.2]);

        if (fan_output == "wire_hole")
            translate([ext_w - wall - 0.3, fan_wire_y, floor_t + inner_h / 2])
                rotate([0, 90, 0])
                    cylinder(h = wall + 0.6, d = fan_wire_hole_d + tol, $fn = 32);

        if (fan_output == "pwm_header") {
            for (i = [0:fan_header_pin_count - 1]) {
                pin_y = fan_header_y - fan_header_pitch * (fan_header_pin_count - 1) / 2 + i * fan_header_pitch;
                translate([ext_w - wall - fan_header_holder_depth - 0.4, pin_y, fan_header_z])
                    rotate([0, 90, 0])
                        cylinder(h = fan_header_holder_depth + wall + 0.8, d = fan_header_pin_hole_d, $fn = 16);
            }
        }

        if (fan_output == "pwm_connector")
            translate([ext_w - wall - 0.4,
                       fan_pwm_connector_y - fan_pwm_connector_window_y / 2,
                       fan_pwm_connector_z - fan_pwm_connector_window_z / 2])
                cube([wall + 0.8, fan_pwm_connector_window_y, fan_pwm_connector_window_z]);

        for (i = [0:dht_vent_count - 1]) {
            y_pitch = (dht_vent_span_y - dht_vent_slot_y) / max(dht_vent_count - 1, 1);
            translate([-0.2,
                       dht_sensor_y - dht_vent_span_y / 2 + i * y_pitch,
                       dht_sensor_z - dht_vent_slot_z / 2])
                cube([wall + 0.5, dht_vent_slot_y, dht_vent_slot_z]);
        }

    }
}

module lid_lip() {
    difference() {
        translate([wall + tol, wall + tol, lid_t - lid_join])
            rounded_box(inner_w - tol * 2, inner_l - tol * 2, lip_h + lid_join, corner_r - wall / 2);
        translate([wall + tol + lip_w, wall + tol + lip_w, lid_t - 0.1])
            rounded_box(inner_w - tol * 2 - lip_w * 2,
                        inner_l - tol * 2 - lip_w * 2,
                        lip_h + 0.2,
                        max(corner_r - wall / 2 - lip_w, 0.5));
    }
}

module oled_holder(x, y, w, l) {
    rail_h = oled_pcb_t + oled_capture_clearance;
    rail_t = 1.0;
    c = 0.4;
    translate([x - c - lid_join, y - rail_t - c, lid_t - lid_join])
        cube([w + c * 2 + lid_join, rail_t, rail_h + lid_join]);
    translate([x - c - lid_join, y + l + c, lid_t - lid_join])
        cube([w + c * 2 + lid_join, rail_t, rail_h + lid_join]);
    translate([x - rail_t - c, y - c - lid_join, lid_t - lid_join])
        cube([rail_t, l + c * 2 + lid_join * 2, rail_h + lid_join]);
    for (hx = [x + oled_mount_inset, x + w - oled_mount_inset]) {
        for (hy = [y + oled_mount_inset, y + l - oled_mount_inset]) {
            difference() {
                translate([hx, hy, lid_t - lid_join])
                    cylinder(h = oled_mount_boss_h + lid_join, d = oled_mount_boss_d, $fn = 20);
                translate([hx, hy, lid_t - 0.1])
                    cylinder(h = oled_mount_boss_h + 0.2, d = oled_mount_pilot_d, $fn = 16);
            }
        }
    }
}

module board_holder(x, y, w, l) {
    rail_h = 1.4;
    rail_t = 1.0;
    c = 0.4;
    translate([x - c - lid_join, y - rail_t - c, lid_t - lid_join])
        cube([w + c * 2 + lid_join, rail_t, rail_h + lid_join]);
    translate([x - c - lid_join, y + l + c, lid_t - lid_join])
        cube([w + c * 2 + lid_join, rail_t, rail_h + lid_join]);
    translate([x - rail_t - c, y - c - lid_join, lid_t - lid_join])
        cube([rail_t, l + c * 2 + lid_join * 2, rail_h + lid_join]);
}

module lid() {
    difference() {
        union() {
            rounded_box(ext_w, ext_l, lid_t, corner_r);
            lid_lip();
            difference() {
                translate([status_led_x, status_led_y, lid_t - lid_join])
                    cylinder(h = status_led_holder_h + lid_join, d = status_led_holder_od, $fn = 32);
                translate([status_led_x, status_led_y, status_led_mask_t])
                    cylinder(h = lid_t + status_led_holder_h - status_led_mask_t + 0.2,
                             d = status_led_body_bore_d + tol, $fn = 32);
            }
            oled_holder(oled_x, oled_y, oled_pcb_l, oled_pcb_w);
            board_holder(enc_x - enc_pcb_l / 2, enc_y - enc_pcb_w / 2, enc_pcb_l, enc_pcb_w);
        }

        translate([status_led_x, status_led_y, -0.1])
            cylinder(h = status_led_mask_t + 0.2, d = status_led_tip_hole_d + tol, $fn = 32);

        translate([oled_view_x, oled_view_y, -0.1])
            cube([oled_view_l, oled_view_w, lid_t + 0.2]);

        translate([enc_x, enc_y, -0.1])
            cylinder(h = lid_t + 0.2, d = enc_shaft_d + tol, $fn = 32);

        for (p = screw_positions) {
            translate([p[0], p[1], -0.1])
                cylinder(h = lid_t + 0.2, d = m3_clearance_d, $fn = 32);
            translate([p[0], p[1], -0.1])
                cylinder(h = m3_head_recess_h + 0.1, d = m3_head_d, $fn = 32);
        }
    }
}

if (show_base) base();
if (show_lid) translate([0, 0, ext_h + explode]) lid();

%translate([oled_x, oled_y, ext_h + explode]) color("cyan", 0.35) cube([oled_pcb_l, oled_pcb_w, 1.2]);
%translate([enc_x - enc_pcb_l / 2, enc_y - enc_pcb_w / 2, ext_h + explode]) color("green", 0.35) cube([enc_pcb_l, enc_pcb_w, 1.2]);
