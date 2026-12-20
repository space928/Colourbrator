#pragma once

#include <U8g2lib.h>

#include "Config.h"
#include "Globals.h"

// ===================================
// METHODS
inline void setupDisplay() {
#if defined(DISPLAY_SSD1309)
    U8G2_SSD1309_128X64_NONAME0_F_HW_I2C display_(
        U8G2_R2, PIN_DISPLAY_RST, PIN_DISPLAY_SCL, PIN_DISPLAY_SDA);
#elif defined(DISPLAY_SSD1306)
    U8G2_SSD1306_128X64_NONAME_F_HW_I2C display_(
        U8G2_R0, PIN_DISPLAY_RST, PIN_DISPLAY_SCL, PIN_DISPLAY_SDA);
#else
#error No valid display defined!
#endif

#ifdef WIFIKI32
    pinMode(21, OUTPUT);
    digitalWrite(21, LOW);
#endif

    display = display_;
    display.begin();
}

/// @brief Draws an input field which can be incremented and decremented by the
/// rotary encoder.
/// @tparam T A numeric type (supports addition) of the value being controlled.
/// @param is_selected Whether this spin box is selected. If selected, it will
/// consume input.
/// @param is_editing A mutable reference to whether this spin box is currently
/// being edited.
/// @param x The coordinates to draw the spin box at.
/// @param y The coordinates to draw the spin box at.
/// @param current_value The current value of the spin box.
/// @param minVal The minimum value this spin box can have.
/// @param maxVal The maximum value this spin box can have.
/// @param to_string A function which takes a value of type T and returns a
/// string representing that value.
/// @return The width of the spin box.
template <typename T>
inline uint16_t drawSpinBox(bool is_selected, bool& is_editing, uint16_t x,
                            uint16_t y, T& current_value, T minVal, T maxVal,
                            const char* (*to_string)(T)) {
    uint16_t out_width = display.drawStr(x, y, to_string(current_value));

    if (!is_selected) {
        return out_width;
    }

    int8_t a = display.getAscent();
    int8_t d = display.getDescent();
    if (is_editing && (millis() & 512) == 0)
        display.drawHLine(x - 1, y, out_width + 2);
    else
        display.drawBox(x - 1, y - a, out_width + 2, a - d);

    if (!is_editing) {
        if (switch_enter || encoder_pressed) is_editing = true;
        return out_width;
    }

    if (switch_exit || switch_enter || encoder_pressed) {
        is_editing = false;
        switch_exit = false;
        return out_width;
    }

    current_value += encoder_dir;
    encoder_dir = 0;
    current_value = max(min(current_value, maxVal), minVal);

    return out_width;
}

/// @brief Draws an input field which can be incremented and decremented by the
/// rotary encoder.
/// @tparam T A numeric type (supports addition) of the value being controlled.
/// @param is_selected Whether this spin box is selected. If selected, it will
/// consume input.
/// @param is_editing A mutable reference to whether this spin box is currently
/// being edited.
/// @param x The coordinates to draw the spin box at.
/// @param y The coordinates to draw the spin box at.
/// @param current_value The current value of the spin box.
/// @param minVal The minimum value this spin box can have.
/// @param maxVal The maximum value this spin box can have.
/// @param increment The size of each step when incrementing the spin box.
/// @param to_string A function which takes a value of type T and returns a
/// string representing that value.
/// @return The width of the spin box.
template <typename T>
inline uint16_t drawSpinBox(bool is_selected, bool& is_editing, uint16_t x,
                            uint16_t y, T& current_value, T minVal, T maxVal,
                            T increment, const char* (*to_string)(T)) {
    uint16_t out_width = display.drawStr(x, y, to_string(current_value));

    if (!is_selected) {
        return out_width;
    }

    int8_t a = display.getAscent();
    int8_t d = display.getDescent();
    if (is_editing && (millis() & 512) == 0)
        display.drawHLine(x - 1, y, out_width + 2);
    else
        display.drawBox(x - 1, y - a, out_width + 2, a - d);

    if (!is_editing) {
        if (switch_enter || encoder_pressed) is_editing = true;
        return out_width;
    }

    if (switch_exit || switch_enter || encoder_pressed) {
        is_editing = false;
        switch_exit = false;
        return out_width;
    }

    current_value += encoder_dir * increment;
    encoder_dir = 0;
    current_value = max(min(current_value, maxVal), minVal);

    return out_width;
}

/// @brief Draws a checkbox which can be checked with the enter button.
/// @param is_selected Whether this checkbox is selected. If selected, it will
/// consume input.
/// @param is_editing A mutable reference to whether this checkbox is currently
/// being edited.
/// @param x The coordinates to draw the checkbox at.
/// @param y The coordinates to draw the checkbox at.
/// @param current_value The current value of the checkbox.
/// @return The width of the checkbox.
inline uint16_t drawCheckBox(bool is_selected, bool& is_editing, uint16_t x,
                             uint16_t y, bool& current_value) {
    uint16_t out_width = 5;
    display.drawFrame(x, y - 5, 5, 5);
    if (current_value) {
        display.drawPixel(x + 1, y - 4);
        display.drawPixel(x + 2, y - 3);
        display.drawPixel(x + 3, y - 2);
    }

    if (!is_selected) {
        return out_width;
    } else {
        if ((millis() & 512) == 0) display.drawBox(x + 1, y - 4, 3, 3);
    }

    if (switch_enter || encoder_pressed) current_value = !current_value;

    return out_width;
}

/// @brief Draws a combo box field which can be incremented and decremented by
/// the rotary encoder.
/// @tparam T An enum of the value being controlled. This type must have a
/// member called '_COUNT' wih a value equal to the number of items in the
/// enumeration.
/// @param is_selected Whether this combo box is selected. If selected, it will
/// consume input.
/// @param is_editing A mutable reference to whether this combo box is currently
/// being edited.
/// @param x The coordinates to draw the combo box at.
/// @param y The coordinates to draw the combo box at.
/// @param current_value The current value of the combo box.
/// @param to_string A function which takes a value of type T and returns a
/// string representing that value.
/// @return The width of the combo box.
template <typename T>
inline uint16_t drawComboBox(bool is_selected, bool& is_editing, uint16_t x,
                             uint16_t y, T& current_value,
                             const char* (*to_string)(T)) {
    static auto to_string_int = [to_string](int x) { return to_string((T)x); };
    return drawSpinBox<int>(is_selected, is_editing, x, y, (int&)current_value,
                            0, (int)(T::_COUNT)-1,
                            [](int x) { return to_string_int(x); });
}

inline uint8_t drawLoadingSpinner(uint8_t x, uint8_t y, uint8_t width = 1) {
    if (width == 0) return 0;

    uint32_t t = millis() / 80;

    const char* spin_chars = "-\\|/";
    if (width == 1) return display.drawGlyph(x, y, spin_chars[t % 4]);

    const char* bar_chars = "  --==##";
    uint8_t w = 0;
    for (int i = 0; i < width; i++) {
        w += display.drawGlyph(x + w, y, bar_chars[(i - t) % 8]);
    }
    return w;
}

typedef enum class DMXDisplayMode_ {
    Percent,
    Raw,
    Signed,
    _COUNT
} DMXDisplayMode;
typedef enum class YesNo_ { No, Yes, _COUNT } YesNo;

inline const char* getDisplayName(DMXDisplayMode mode) {
    switch (mode) {
        case DMXDisplayMode::Percent:
            return "Percent";
        case DMXDisplayMode::Raw:
            return "Raw";
        case DMXDisplayMode::Signed:
            return "Signed";
        default:
            return "Null";
    }
}

inline char sprint_buff[32];

inline const char* getFloatStr(float t) {
    sprintf(sprint_buff, "%.2f", t);
    return sprint_buff;
}

inline const char* getFloatStr(float t, int decimalPlaces) {
    dtostrf(t, 0, decimalPlaces, sprint_buff);
    return sprint_buff;
}

inline const char* getUInt32Str(uint32_t t) {
    sprintf(sprint_buff, "%d", t);
    return sprint_buff;
}

inline const char* getUInt16Str(uint16_t t) {
    sprintf(sprint_buff, "%d", t);
    return sprint_buff;
}

inline const char* getInt16Str(int16_t t) {
    sprintf(sprint_buff, "%d", t);
    return sprint_buff;
}

inline const char* getYesNoName(YesNo val) {
    return val == YesNo::Yes ? "Yes" : " No";
}

inline const char* getBoolStr(bool val) {
    return val ? "true" : "false";
}

inline const char* getTimeStr(int t) {
    sprintf(sprint_buff, "%ds", t);
    return sprint_buff;
}
