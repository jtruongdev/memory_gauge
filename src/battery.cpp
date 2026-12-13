#include "battery.h"
#include <Arduino.h>
#include "board_pins.h"

static float read_volts() {
    uint32_t mv = 0;
    for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);
    return (mv / 16) * 2.0f / 1000.0f;
}

void battery_init() {
    analogReadResolution(12);
}

// Approximate single-cell Li-ion discharge curve.
int battery_percent() {
    static const float volts[] = {3.30f, 3.40f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const int pct[]     = {0,     5,     10,    20,    35,    50,    65,    80,    90,    100};
    float v = read_volts();
    if (v <= volts[0]) return 0;
    for (int i = 1; i < 10; i++) {
        if (v <= volts[i]) {
            float t = (v - volts[i - 1]) / (volts[i] - volts[i - 1]);
            return pct[i - 1] + (int)(t * (pct[i] - pct[i - 1]));
        }
    }
    return 100;
}
