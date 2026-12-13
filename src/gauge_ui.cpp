#include "gauge_ui.h"
#include <Arduino.h>
#include <lvgl.h>
#include "battery.h"

LV_FONT_DECLARE(font_memory_150);

static const lv_color_t COLOR_P1 = lv_color_hex(0x1E6BFF);
static const lv_color_t COLOR_P2 = lv_color_hex(0xFF2D2D);
static const lv_color_t COLOR_DIM = lv_color_hex(0x8A9199);
static const lv_color_t COLOR_LOW = lv_color_hex(0xFF5A36);

static int memory = 0;

static lv_obj_t *ring_left;
static lv_obj_t *ring_right;
static lv_obj_t *number_label;
static lv_obj_t *bat_body;
static lv_obj_t *bat_nub;
static lv_obj_t *bat_bars[3];

static lv_obj_t *make_half_ring(lv_obj_t *parent, uint16_t start, uint16_t end) {
    lv_obj_t *arc = lv_arc_create(parent);
    lv_obj_set_size(arc, 352, 352);
    lv_obj_center(arc);
    lv_arc_set_bg_angles(arc, start, end);
    lv_obj_set_style_arc_width(arc, 26, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, false, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    return arc;
}

static lv_obj_t *make_box(lv_obj_t *parent) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

// Battery outline with three level bars and a terminal nub.
static void make_battery_icon(lv_obj_t *parent) {
    lv_obj_t *icon = make_box(parent);
    lv_obj_set_size(icon, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(icon, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(icon, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(icon, 1, 0);
    lv_obj_align(icon, LV_ALIGN_BOTTOM_MID, 0, -52);

    bat_body = make_box(icon);
    lv_obj_set_size(bat_body, 38, 20);
    lv_obj_set_style_border_width(bat_body, 2, 0);
    lv_obj_set_style_radius(bat_body, 4, 0);
    lv_obj_set_style_pad_all(bat_body, 3, 0);
    lv_obj_set_style_pad_column(bat_body, 2, 0);
    lv_obj_set_flex_flow(bat_body, LV_FLEX_FLOW_ROW);

    for (auto &bar : bat_bars) {
        bar = make_box(bat_body);
        lv_obj_set_height(bar, LV_PCT(100));
        lv_obj_set_flex_grow(bar, 1);
        lv_obj_set_style_radius(bar, 1, 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    }

    bat_nub = make_box(icon);
    lv_obj_set_size(bat_nub, 3, 8);
    lv_obj_set_style_radius(bat_nub, 1, 0);
    lv_obj_set_style_bg_opa(bat_nub, LV_OPA_COVER, 0);
}

// Full ring in the active player's colour; half blue, half red at 0.
static void render() {
    lv_color_t left = COLOR_P1, right = COLOR_P2;
    if (memory < 0) right = COLOR_P1;
    if (memory > 0) left = COLOR_P2;
    lv_obj_set_style_arc_color(ring_left, left, LV_PART_MAIN);
    lv_obj_set_style_arc_color(ring_right, right, LV_PART_MAIN);
    lv_label_set_text_fmt(number_label, "%d", abs(memory));
}

// High (>60%): 3 bars, medium (>25%): 2 bars, low: 1 bar in red.
static void update_battery(lv_timer_t *) {
    int p = battery_percent();
    int bars = p > 60 ? 3 : p > 25 ? 2 : 1;
    lv_color_t c = bars == 1 ? COLOR_LOW : COLOR_DIM;
    lv_obj_set_style_border_color(bat_body, c, 0);
    lv_obj_set_style_bg_color(bat_nub, c, 0);
    for (int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(bat_bars[i], c, 0);
        lv_obj_set_style_bg_opa(bat_bars[i], i < bars ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
}

static void on_long_press(lv_event_t *) {
    gauge_ui_reset();
}

void gauge_ui_init() {
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(scr, on_long_press, LV_EVENT_LONG_PRESSED, nullptr);

    // LVGL angles start at 3 o'clock and run clockwise.
    ring_left = make_half_ring(scr, 90, 270);
    ring_right = make_half_ring(scr, 270, 90);

    number_label = lv_label_create(scr);
    lv_obj_set_style_text_font(number_label, &font_memory_150, 0);
    lv_obj_set_style_text_color(number_label, lv_color_white(), 0);
    lv_obj_align(number_label, LV_ALIGN_CENTER, 0, 4);

    make_battery_icon(scr);

    render();
    update_battery(nullptr);
    lv_timer_create(update_battery, 5000, nullptr);
}

void gauge_ui_adjust(int delta) {
    int m = constrain(memory + delta, -MEMORY_LIMIT, MEMORY_LIMIT);
    if (m == memory) return;
    memory = m;
    render();
}

void gauge_ui_reset() {
    memory = 0;
    render();
}
