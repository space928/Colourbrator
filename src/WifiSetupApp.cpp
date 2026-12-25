#include "WifiSetupApp.h"

#include <Preferences.h>
#include <Wifi.h>

#include "Config.h"
#include "Display.h"
#include "Globals.h"
#include "WebServerManager.h"
#include "debug.h"

// ===================================
// LOCALS
static Preferences prefs;
static String ssid1;
static String ssid2;
static String pwd1;
static String pwd2;
static bool use_static_ip;
static IPAddress pref_ip_addr;
static IPAddress pref_subnet;
static IPAddress pref_gateway;
static uint32_t start_time;
static bool connecting_to1 = false;
static bool connecting_to2 = false;
static bool is_ap = false;
static WebServerManager web_server;

const char* WifiSetupApp::get_name() const { return "Setup WiFi"; }

const char* WifiSetupApp::get_short_name() const { return "WiFi"; }

void WifiSetupApp::setup() {
    display.setDrawColor(2);
    display.setFontMode(1);
    display.setFont(u8g2_font_luBIS08_tr);
    display.drawStr(0, 8, "Wifi Setup");

    dbg_log_info("Loading previous WiFi settings...");

    // Start Preferences
    prefs.begin("colourbrator", false);

    // Persisted values
    ssid1 = prefs.getString(PREF_SSID1);
    ssid2 = prefs.getString(PREF_SSID2);
    pwd1 = prefs.getString(PREF_PWD1);
    pwd2 = prefs.getString(PREF_PWD2);
    use_static_ip = prefs.getBool(PREF_STATIC_IP);
    if (use_static_ip) {
        pref_ip_addr.fromString(prefs.getString(PREF_IP_ADDRESS));
        pref_subnet.fromString(prefs.getString(PREF_SUBNET));
        pref_gateway.fromString(prefs.getString(PREF_GATEWAY));

        WiFi.config(pref_ip_addr, pref_gateway, pref_subnet);
    }

    dbg_log_info("Attempting to connect to previously known networks...");
    start_time = millis();
    WiFi.scanNetworks(true);
}

void WifiSetupApp::teardown() { prefs.end(); }

void checkScanResults() {
    if (WiFi.scanComplete() >= 0) {
        bool ssid1_found = false;
        bool ssid2_found = false;
        for (int i = 0; i < WiFi.scanComplete(); i++) {
            String scan_ssid;
            uint8_t encryption_type;
            int32_t rssi;
            uint8_t* bssid;
            int32_t channel;
            if (!WiFi.getNetworkInfo(i, scan_ssid, encryption_type, rssi, bssid,
                                     channel))
                break;
            if (scan_ssid == ssid1) {
                ssid1_found = true;
                break;
            } else if (scan_ssid == ssid2) {
                ssid2_found = true;
            }
        }

        WiFi.scanDelete();

        if (ssid1_found) {
            dbg_log_info("Connecting to %s...", ssid1);
            start_time = millis();
            WiFi.begin(ssid1, pwd1);
            connecting_to1 = true;
        } else if (ssid2_found) {
            dbg_log_info("Connecting to %s...", ssid2);
            start_time = millis();
            WiFi.begin(ssid2, pwd2);
            connecting_to2 = true;
        } else {
            dbg_log_info("Restarting scan...");
            WiFi.scanNetworks(true);
        }
    }
}

void setupAP() {
    WiFi.scanDelete();

    dbg_log_info("Starting local AP...");
    WiFi.softAP(WIFI_SETUP_SSID);
    is_ap = true;
}

bool WifiSetupApp::isConnected() const {
    return (WiFi.status() == WL_CONNECTED || is_ap) && web_server.isRunning();
}

bool WifiSetupApp::tick() {
    // If the WiFi is connected, we have nothing to do
    if (WiFi.status() == WL_CONNECTED ||
        (is_ap && WiFi.softAPgetStationNum() > 0)) {
        if (!web_server.isRunning()) {
            dbg_log_info("Starting web server...");
            web_server.run();
        }
        return true;
    }

    uint32_t elapsed_time = millis() - start_time;
    float remaining_time =
        (WIFI_CONNECTION_ATTEMPT_TIMEOUT -
         min(elapsed_time, (uint32_t)WIFI_CONNECTION_ATTEMPT_TIMEOUT)) /
        1000.0;

    display.setDrawColor(2);
    display.setFontMode(1);
    display.setFont(u8g2_font_luBIS08_tr);
    display.drawStr(0, 8, "Wifi Setup");

    display.setFont(u8g2_font_5x8_tr);
    if (ssid1.length() > 0 && remaining_time > 0) {
        checkScanResults();

        display.drawStr(3, 20, "Searching for known networks:");
        int x = 3;
        int y = 30;
        if (connecting_to1)
            x += display.drawStr(x, y, "*");
        else
            x += display.drawStr(x, y, " ");
        x += display.drawStr(x, y, "SSID1: ");
        x += display.drawStr(x, y, ssid1.c_str());
        if (ssid2.length() > 0) {
            x = 3;
            y = 40;
            if (connecting_to2)
                x += display.drawStr(x, y, "*");
            else
                x += display.drawStr(x, y, " ");
            x += display.drawStr(x, y, "SSID2: ");
            x += display.drawStr(x, y, ssid2.c_str());
        }
        x = 3;
        y = 50;
        x += display.drawStr(x, y, "Giving up in: ");
        x += display.drawStr(x, y, getFloatStr(remaining_time));
    } else {
        if (!is_ap) setupAP();
        display.drawStr(3, 20, "Connect to the ");
        display.drawStr(3, 30, "'" WIFI_SETUP_SSID "' network");
        display.drawStr(3, 40, "to configure the device.");
        int x = display.drawStr(3, 50, "IP: ");
        display.drawStr(x, 50, WiFi.softAPIP().toString().c_str());
    }
    drawLoadingSpinner(1, DISPLAY_HEIGHT, 22);

    return false;
}