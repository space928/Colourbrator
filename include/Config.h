/*
 * Configuration file storing compile time defaults and config variables
 */

#ifndef CONFIG_H
#define CONFIG_H

// ===================================
// Board profile (define only one of these)
// #define WIFIKI32
// #define DMXSQUID
#define COLOURBRATOR

// ===================================
// PINS
#define PIN_ROTA 32
#define PIN_ROTB 33
#define PIN_ENCODER_SWITCH 25
#define PIN_EXIT 34
#define PIN_ENTER 35

#define PIN_DMX_RX 16
#define PIN_DMX_TX 17

#define PIN_ENABLE_PERIPH 23

#if defined(WIFIKI32)
#define PIN_DISPLAY_RST 16
#define PIN_DISPLAY_SDA 4
#define PIN_DISPLAY_SCL 15
#elif defined(DMXSQUID)
#define PIN_DISPLAY_RST 22
#define PIN_DISPLAY_SDA 27
#define PIN_DISPLAY_SCL 26
#elif defined(COLOURBRATOR)
#include <pins_arduino.h>
#define PIN_DISPLAY_RST D2
#define PIN_INT D3
#define PIN_DISPLAY_SDA D4
#define PIN_DISPLAY_SCL D5
#else
#error Must define a board
#endif

// ===================================
// CONSTS
#if defined(WIFIKI32)
#define DISPLAY_SSD1306
#elif defined(DMXSQUID)
#define DISPLAY_SSD1309
#elif defined(COLOURBRATOR)
#define DISPLAY_SSD1306
#else
#error Must define a board
#endif
#define INNACTIVITY_TIMEOUT -1  // 12000 // Display timeout in ms
#define DEFAULT_BRIGHTNESS 128
#define DISPLAY_WIDTH 128
#define DISPLAY_HEIGHT 64
#define VERSION_STRING "1.1"

#define WIFI_CONNECTION_ATTEMPT_TIMEOUT 10000
#define WIFI_SETUP_SSID "Colourbrator"

#define PREF_SSID1 "ssid1"
#define PREF_SSID2 "ssid2"
#define PREF_PWD1 "pwd1"
#define PREF_PWD2 "pwd2"
#define PREF_STATIC_IP "static_ip"
#define PREF_IP_ADDRESS "ipaddr"
#define PREF_SUBNET "subnet"
#define PREF_GATEWAY "gateway"
#define PREF_ENABLE_SPECTRAL "en_spectral"
#define PREF_ENABLE_CALIBRATION "en_calib"
#define PREF_ENABLE_LED "en_led"
#define PREF_INTEGRATION_TIME "int_time"

///////////////////////////////////////
//// DEBUGGING CONSTS
// Serial Logging
#define DEBUG_SERIAL_LOGGING
// #define DEBUG_DISPLAY_ENABLE

// Uncomment whichever level of logging you want
// #define DEBUG_VERBOSE
#define DEBUG_INFO
// #define DEBUG_WARNING
// #define DEBUG_FATAL

#endif  // CONFIG_H
