#include "TurnOffApp.h"

#include "Config.h"
#include "DeepSleep.h"
#include "Globals.h"
#include "debug.h"

void shutdown() {
    while (enter_down) {
        delay(20);
    }
    display.setDrawColor(0);
    for (int i = 0; i < DISPLAY_HEIGHT / 2; i += 4) {
        display.drawHLine(0, i, DISPLAY_WIDTH);
        display.drawHLine(0, i+1, DISPLAY_WIDTH);
        display.drawHLine(0, i+2, DISPLAY_WIDTH);
        display.drawHLine(0, i+3, DISPLAY_WIDTH);
        display.drawHLine(0, DISPLAY_HEIGHT - 1 - i, DISPLAY_WIDTH);
        display.drawHLine(0, DISPLAY_HEIGHT - 2 - i, DISPLAY_WIDTH);
        display.drawHLine(0, DISPLAY_HEIGHT - 3 - i, DISPLAY_WIDTH);
        display.drawHLine(0, DISPLAY_HEIGHT - 4 - i, DISPLAY_WIDTH);
        display.sendBuffer();
    }
    dbg_log_info("Going to deep sleep...");
    delay(50);  // Debounce
    deepSleep();
}

const char* TurnOffApp::get_name() const { return "Turn Off"; }

const char* TurnOffApp::get_short_name() const { return "Off"; }

void TurnOffApp::setup() {
    auto_clear_display = false;
}

void TurnOffApp::teardown() {}

bool TurnOffApp::tick() {
    if (enter_down) {
        return false;
    }
    display.setDrawColor(0);
    for (int i = 0; i < DISPLAY_HEIGHT / 2; i += 4) {
        display.drawHLine(0, i, DISPLAY_WIDTH);
        display.drawHLine(0, i+1, DISPLAY_WIDTH);
        display.drawHLine(0, i+2, DISPLAY_WIDTH);
        display.drawHLine(0, i+3, DISPLAY_WIDTH);
        display.drawHLine(0, DISPLAY_HEIGHT - 1 - i, DISPLAY_WIDTH);
        display.drawHLine(0, DISPLAY_HEIGHT - 2 - i, DISPLAY_WIDTH);
        display.drawHLine(0, DISPLAY_HEIGHT - 3 - i, DISPLAY_WIDTH);
        display.drawHLine(0, DISPLAY_HEIGHT - 4 - i, DISPLAY_WIDTH);
        display.sendBuffer();
    }
    dbg_log_info("Going to deep sleep...");
    delay(50);  // Debounce
    deepSleep();
    return true;
}
