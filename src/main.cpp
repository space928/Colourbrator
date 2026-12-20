#include <Arduino.h>

#include "Config.h"
#include "Display.h"
#include "EncoderKeysIO.h"
#include "Globals.h"
#include "MainMenu.h"
#include "debug.h"

// ===================================
// GLOBALS
bool woke_from_sleep;
U8G2 display;
bool auto_clear_display = true;

// ===================================
// LOCALS
static MainMenu main_menu;
static IApp* current_app = nullptr;

// ===================================
// METHODS
void setup() {
    setupDebug();
    dbg_log_info("Starting Colourbrator " VERSION_STRING);

    woke_from_sleep = false;
    auto wake_cause = esp_sleep_get_wakeup_cause();
    switch (wake_cause) {
        case ESP_SLEEP_WAKEUP_EXT0:
        case ESP_SLEEP_WAKEUP_EXT1:
            dbg_log_info("Waking up from deep sleep...");
            woke_from_sleep = true;
            break;
        default:
            break;
    }
    dbg_log_info("Woke up because: %d", wake_cause);

    dbg_log_info("  setup IO...");
    setupIO();
    dbg_log_info("  setup display...");
    setupDisplay();
    //dbg_log_info("  setup DMX...");
    //setupDMX();
    dbg_log_info("  setup main menu...");
    main_menu.setup();

    dbg_log_info("Setup complete!");

    disableCore0WDT();
}

void loop() {
    tickIO();

    if (auto_clear_display)
        display.clearBuffer();
    if (current_app != nullptr) {
        bool should_quit = current_app->tick();

        if (should_quit) {
            current_app->teardown();
            current_app = nullptr;
            main_menu.setup();
            auto_clear_display = true;
        }
    } else {
        current_app = main_menu.tick();
        if (current_app != nullptr) {
            current_app->setup();
            innactivity_timeout_time_ms = -1;
        }
    }
    display.sendBuffer();

    delay(20);
}
