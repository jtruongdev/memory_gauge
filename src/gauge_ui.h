#pragma once

// Memory: negative = Player 1 (blue), positive = Player 2 (red).
static const int MEMORY_LIMIT = 10;

void gauge_ui_init();
void gauge_ui_adjust(int delta);
void gauge_ui_reset();
