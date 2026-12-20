#pragma once

/// @brief The base class for all Colourbrator apps
class IApp {
   public:
    /// @brief Gets the friendly name of this app.
    /// @return
    virtual const char* get_name() const = 0;
    /// @brief Gets the short (3-character max) name of this app.
    /// @return
    virtual const char* get_short_name() const = 0;
    /// @brief Invoked when this app is launched.
    virtual void setup() = 0;
    /// @brief Invoked when this app is exited.
    virtual void teardown() = 0;
    /// @brief Invoked repeatedly for the lifetime of this app.
    /// @return true if the app should exit and return to the main menu.
    virtual bool tick() = 0;
};

/*
To implement a new app, simply derive a new class from IApp, and create a new
static instance of the app in AppList.h. See DMXMonitor.cpp as well for details
on implementing menus and scrolling.

### SettingsApp.h
#pragma once

#include "IApp.h"

class SettingsApp : public IApp {
   public:
    const char* get_name() const override;
    const char* get_short_name() const override;
    void setup() override;
    void teardown() override;
    bool tick() override;
};

### SettingsApp.cpp
#include "SettingsApp.h"

#include "Globals.h"

const char* SettingsApp::get_name() const { return "Settings"; }

const char* SettingsApp::get_short_name() const { return "Set"; }

void SettingsApp::setup() {}

void SettingsApp::teardown() {}

bool SettingsApp::tick() {
    display.setDrawColor(2);
    display.setFontMode(1);
    display.setFont(u8g2_font_luBIS08_tr);
    display.drawStr(0, 8, "Settings");

    if (switch_exit) return true;
    return false;
}


*/
