#include "gauge_ui.h"
#include <Arduino.h>
#include <lvgl.h>
#include "battery.h"

LV_FONT_DECLARE(font_memory_150);

static const lv_color_t COLOR_P1 = lv_color_hex(0x1E6BFF);
static const lv_color_t COLOR_P2 = lv_color_hex(0xFF2D2D);
static const lv_color_t COLOR_DIM = lv_color_hex(0x8A9199);
static const lv_color_t COLOR_LOW = lv_color_hex(0xFF5A36);
static const lv_color_t COLOR_CHARGE = lv_color_hex(0x34C759);

// How long the change indicator stays up after the knob stops turning.
static const uint32_t DELTA_HIDE_MS = 2000;

static int memory = 0;
static int pending_delta = 0;  // net change since the knob started turning

// Turn tracking. Whose turn it is follows which side memory is on; 0 means not yet known.
static int active = 0;  // -1 = Player 1, +1 = Player 2
static int turn = 1;    // every turn in the game: 1 = first player's first turn, 2 = second player's first
// One continuous turn of the knob is one action: it can pass the turn at most once.
static bool in_action = false;
static int action_start_active, action_start_turn;

static lv_obj_t *ring_left;
static lv_obj_t *ring_right;
static lv_obj_t *number_label;
static lv_obj_t *delta_label;
static lv_obj_t *player_label;
static lv_obj_t *turn_label;
static lv_timer_t *delta_timer;
static lv_coord_t delta_inner_x;  // distance from centre to the indicator's inner edge
static lv_obj_t *bat_body;
static lv_obj_t *bat_nub;
static lv_obj_t *bat_bars[3];
static lv_obj_t *bat_bolt;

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

    bat_bolt = lv_label_create(bat_body);
    lv_obj_add_flag(bat_bolt, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_set_style_text_font(bat_bolt, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(bat_bolt, COLOR_CHARGE, 0);
    lv_label_set_text(bat_bolt, LV_SYMBOL_CHARGE);
    lv_obj_center(bat_bolt);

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

    if (active == 0) {
        lv_obj_add_flag(player_label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_label_set_text_fmt(player_label, "PLAYER %d", active < 0 ? 1 : 2);
        lv_obj_set_style_text_color(player_label, active < 0 ? COLOR_P1 : COLOR_P2, 0);
        lv_obj_clear_flag(player_label, LV_OBJ_FLAG_HIDDEN);
    }
    // Each player's own turn count: turns 1 and 2 are both players' first turn.
    lv_label_set_text_fmt(turn_label, "TURN %d", (turn + 1) / 2);

    // Change indicator: "+N" right of the number, "-N" left of it.
    if (pending_delta == 0) {
        lv_obj_add_flag(delta_label, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_label_set_text_fmt(delta_label, "%+d", pending_delta);
    // Fixed spot just outside where "10" would be, whatever number is showing.
    lv_obj_update_layout(delta_label);
    lv_coord_t x = delta_inner_x + lv_obj_get_width(delta_label) / 2;
    lv_obj_align(delta_label, LV_ALIGN_CENTER, pending_delta > 0 ? x : -x, 4);
    lv_obj_clear_flag(delta_label, LV_OBJ_FLAG_HIDDEN);
}

static void hide_delta(lv_timer_t *t) {
    lv_timer_pause(t);
    pending_delta = 0;
    in_action = false;
    render();
}

// High (>60%): 3 bars, medium (>25%): 2 bars, low: 1 bar in red.
// Charging: green outline with a lightning bolt in place of the bars.
static void update_battery(lv_timer_t *) {
    battery_update();
    bool charging = battery_charging();
    int p = battery_percent();
    int bars = charging ? 0 : p > 60 ? 3 : p > 25 ? 2 : 1;
    lv_color_t c = charging ? COLOR_CHARGE : bars == 1 ? COLOR_LOW : COLOR_DIM;
    lv_obj_set_style_border_color(bat_body, c, 0);
    lv_obj_set_style_bg_color(bat_nub, c, 0);
    for (int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(bat_bars[i], c, 0);
        lv_obj_set_style_bg_opa(bat_bars[i], i < bars ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
    if (charging) lv_obj_clear_flag(bat_bolt, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(bat_bolt, LV_OBJ_FLAG_HIDDEN);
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

    // Player and turn stacked above the digits (the number's box is the digit height).
    player_label = lv_label_create(scr);
    lv_obj_set_style_text_font(player_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_letter_space(player_label, 1, 0);
    lv_obj_align(player_label, LV_ALIGN_CENTER, 0, -92);

    turn_label = lv_label_create(scr);
    lv_obj_set_style_text_font(turn_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(turn_label, lv_color_white(), 0);
    lv_obj_set_style_text_letter_space(turn_label, 1, 0);
    lv_obj_align(turn_label, LV_ALIGN_CENTER, 0, -70);

    delta_label = lv_label_create(scr);
    lv_obj_set_style_text_font(delta_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(delta_label, lv_color_white(), 0);
    lv_obj_add_flag(delta_label, LV_OBJ_FLAG_HIDDEN);

    lv_point_t widest;
    lv_txt_get_size(&widest, "10", &font_memory_150, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    delta_inner_x = widest.x / 2 + 6;

    delta_timer = lv_timer_create(hide_delta, DELTA_HIDE_MS, nullptr);
    lv_timer_pause(delta_timer);

    make_battery_icon(scr);

    render();
    update_battery(nullptr);
    lv_timer_create(update_battery, 5000, nullptr);
}

void gauge_ui_adjust(int delta) {
    int m = constrain(memory + delta, -MEMORY_LIMIT, MEMORY_LIMIT);
    if (m == memory) return;
    if (!in_action) {
        in_action = true;
        action_start_active = active;
        action_start_turn = turn;
    }
    pending_delta += m - memory;
    memory = m;

    // Memory on the other player's side passes the turn. Returning to the
    // starting side (or 0) within the same action undoes it.
    int side = (memory > 0) - (memory < 0);
    if (side == 0 || side == action_start_active) {
        active = action_start_active;
        turn = action_start_turn;
    } else {
        active = side;
        turn = action_start_turn + 1;
    }
    lv_timer_reset(delta_timer);
    lv_timer_resume(delta_timer);
    render();
}

void gauge_ui_reset() {
    memory = 0;
    pending_delta = 0;
    active = 0;
    turn = 1;
    in_action = false;
    lv_timer_pause(delta_timer);
    render();
}
