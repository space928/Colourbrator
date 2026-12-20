#pragma once

#include "IApp.h"

class MainMenu {
   public:
    const char* get_name() const;
    const char* get_short_name() const;
    void setup();
    /// @brief Invoked once every tick to run the main menu.
    /// @return The pointer to the next app to be run, or a nullptr to continue
    /// running the main menu.
    IApp* tick();
};
