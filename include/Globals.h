/*
 * Project wide globals
 */

#ifndef GLOBALS_H
#define GLOBALS_H

#include <U8g2lib.h>
#include "CIEData.h"
#include "AS7343.h"

// ===================================
// GLOBALS

/// @brief The number of steps the encoder has turned (positive for clockwise,
/// negative for anticlockwise). The convention is that an app using the encoder
/// should read this value and reset it to zero each tick, adding the value read
/// to the app's own internal counter.
extern int8_t encoder_dir;
/// @brief True the first tick when the encoder button is pressed.
extern bool encoder_pressed;
/// @brief True the first tick when the exit (left) button is pressed.
extern bool switch_exit;
/// @brief True the first tick when the enter (right) button is pressed.
extern bool switch_enter;
/// @brief True while the encoder button is pressed.
extern bool encoder_down;
/// @brief True while the exit (left) button is pressed.
extern bool exit_down;
/// @brief True while the enter (right) button is pressed.
extern bool enter_down;

/// @brief The  U8G2 instance which provides methods for putting stuff on the
/// OLED display.
extern U8G2 display;

/// @brief Whether the device's last boot was caused by a wake from deep sleep.
extern bool woke_from_sleep;

extern ulong innactivity_timeout_time_ms;

/// @brief Whether the display should automatically be cleared every tick.
extern bool auto_clear_display;

/// @brief The measured CIE data from the sensor.
extern CIEData cie_data;
extern AS7343_14CH_Data spectral_data;
/// @brief Whether a recording has been requested from the web server.
extern bool request_recording;
/// @brief The contents of the last recording.
extern CIEDataRecording cie_recording;
extern bool request_black_calibration;
extern bool request_6500K_calibration;
extern bool request_gain_calibration;
extern bool request_spectral_data;
extern bool apply_calibration;
extern bool enable_led;

// Returns the number of elements in a fixed-size array.
#define COUNTOF(arr) (sizeof(arr) / sizeof(arr[0]))

#endif  // GLOBALS_H
