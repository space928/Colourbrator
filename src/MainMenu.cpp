#include "MainMenu.h"

#include "AppList.h"
#include "Config.h"
#include "Globals.h"
#include "TurnOffApp.h"
#include "debug.h"

const ulong exit_shutdown_time = 1500;
const int view_size = 5;

// ===================================
// GLOBALS

// ===================================
// LOCALS
static int menu_pos = 0;
static int scroll_pos = 0;
static ulong exit_start_time = 0;
static bool booted = false;

// ===================================
// METHODS
const char* MainMenu::get_name() const { return "MainMenu"; }

const char* MainMenu::get_short_name() const { return "Mnu"; }

void MainMenu::setup() {
    exit_start_time = millis();
    innactivity_timeout_time_ms = INNACTIVITY_TIMEOUT;

    if (!booted) {
        dbg_log_info("  installed apps:");
        for (int i = 0; i < COUNTOF(app_list); i++)
            dbg_log_info("     %s", app_list[i]->get_name());
    }

    booted = true;
}

IApp* MainMenu::tick() {
    if (!wifiSetupApp.isConnected())
        return &wifiSetupApp;
    else
        return &measurementApp;
}

/*IApp* MainMenu::tick_menu() {
    // Draw the title
    display.setDrawColor(2);
    display.setFontMode(1);
    display.setFont(u8g2_font_luBIS12_tr);
    display.drawStr(0, 12, "Colourbrator");
    display.drawVLine(2, menu_pos == 0 ? 13 : 14, 51);

    // Draw the app list
    // TODO: Add scrolling to app list
    display.setFont(u8g2_font_luBIS08_tr);
    int end_pos = min(scroll_pos + view_size, (int)COUNTOF(app_list));
    for (int i = scroll_pos; i < end_pos; i++) {
        // display.setDrawColor(1);
        auto app = app_list[i];
        int xPos = 8;
        auto app_name = app->get_name();
        if (i == menu_pos) {
            auto w = display.getStrWidth(app_name);
            display.drawBox(2, 13 + (i - scroll_pos) * 11, w + 10, 11);
            // display.setDrawColor(0);
            xPos += sin(millis() * 0.005f) * 2.1 + 2.2;
        }
        display.drawStr(xPos, 22 + (i - scroll_pos) * 11, app_name);
    }
    // display.drawLine(0, 0, 40, 60);

    // Update the menu position from the encoder
    auto dir = encoder_dir;
    encoder_dir = 0;
    menu_pos += dir;
    menu_pos = max(min(menu_pos, (int)(COUNTOF(app_list) - 1)), 0);

    // Scrolling
    if (menu_pos >= scroll_pos + view_size - 1)
        scroll_pos = menu_pos - view_size + 2;
    else if (menu_pos < scroll_pos)
        scroll_pos = menu_pos;

    // Hold exit to shutdown
    if (exit_down) {
        if (millis() - exit_start_time > exit_shutdown_time) shutdown();
    } else {
        exit_start_time = millis();
    }

    // Launch the selected app
    if (switch_enter || encoder_pressed) {
        dbg_log_info("Launching: %s", app_list[menu_pos]->get_name());
        return app_list[menu_pos];
    }

    return nullptr;
}*/
