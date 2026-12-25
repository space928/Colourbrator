#include "WebServerManager.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "Config.h"
#include "Display.h"
#include "Globals.h"
#include "StringBuilder.h"
#include "debug.h"

// ===================================
// LOCALS
static bool is_running;
static TaskHandle_t webserver_task;
static WebServer webserver(80);
static Preferences prefs;

static void vWebServerTask(void* _arg);
static void handleRoot();
static void handleGetData();
static void handleConfig();
static void handleNotFound();
static void handleStartRecording();
static void handleStopRecording();
static void handleGetRecording();
static void handleCalibrate6500K();
static void handleCalibrateGain();
static void handleCalibrateBlack();
static void handleEnableFullSpectrum();
static void handleDisableFullSpectrum();
static void handleEnableCalibration();
static void handleDisableCalibration();
static void handleEnableLED();
static void handleDisableLED();
static void handlePing();

void WebServerManager::run() {
    if (is_running) return;
    is_running = true;

    prefs.begin("colourbrator", false);
    if (MDNS.begin("colourbrator")) {
        dbg_log_info("MDNS responder started");
    }
    xTaskCreatePinnedToCore(vWebServerTask, "WebServer", 8192, nullptr, 3,
                            &webserver_task, 0);
}

void WebServerManager::stop() { is_running = false; }

bool WebServerManager::isRunning() { return is_running; }

static void vWebServerTask(void* _arg) {
    webserver.on("/", handleRoot);
    webserver.on("/getData", handleGetData);
    webserver.on("/config", handleConfig);
    webserver.on("/startRecording", handleStartRecording);
    webserver.on("/stopRecording", handleStopRecording);
    webserver.on("/getRecording", handleGetRecording);
    webserver.on("/calibrate6500K", handleCalibrate6500K);
    webserver.on("/calibrateGain", handleCalibrateGain);
    webserver.on("/calibrateBlack", handleCalibrateBlack);
    webserver.on("/enableFullSpectrum", handleEnableFullSpectrum);
    webserver.on("/disableFullSpectrum", handleDisableFullSpectrum);
    webserver.on("/enableCalibration", handleEnableCalibration);
    webserver.on("/disableCalibration", handleDisableCalibration);
    webserver.on("/enableLED", handleEnableLED);
    webserver.on("/disableLED", handleDisableLED);
    webserver.on("/ping", handlePing);
    webserver.onNotFound(handleNotFound);
    webserver.enableDelay(false);
    webserver.begin();
    // webserver.streamFile
    dbg_log_info("Web server started");

    while (is_running) {
        webserver.handleClient();
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    webserver_task = nullptr;
    prefs.end();
    vTaskDelete(nullptr);
}

static StringBuilder startHTML(const char* title,
                               const char* extra_head = nullptr) {
    StringBuilder sb(1024);
    sb.append("<html><head><title>");
    sb.append(title);
    sb.append("</title>");
    sb.append(R"===(<style>
body { background-color: #223; font-family: Arial, Helvetica, Sans-Serif; Color: #ccc; }
.button, button { padding: .4rem 1rem;border: 1px dashed;border-radius: 5px;color: #ddd;background-color: #334;border-color: #556;text-decoration: none;cursor: pointer;font-size: medium;margin: 5px;}
.button:hover, button:hover { background-color: #445; }
form { display: grid; grid-template-columns: 1fr 1fr; align-items: center; column-gap: 8px; justify-items: stretch; grid-auto-rows: 0.4fr; }
label { text-align: end; }
.flex { display: flex; }
em { color: #aaa; }
main { display: flex; flex-direction: column; flex-wrap: nowrap; align-items: center; }
input[type=text] { padding: .3rem .5rem; border: 1px dashed; border-radius: 5px; color: #ddd; cursor: text; background-color: #334; border-color: #556; font-size: medium; margin: 2px 5px; }
input[type=text]:hover { background-color: #445; }
</style>)===");
    if (extra_head) sb.append(extra_head);
    sb.append("</head><body><main>");
    return sb;
}

static void endHTML(StringBuilder& sb, int status = 200) {
    sb.append("</main></body></html>");
    webserver.send(status, "text/html", sb.toString());
}

static void handleRoot() {
    auto sb = startHTML("Colourbrator");
    sb.append(R"===(<h1>Measured Colour</h1>
    <p><em>Colour values are in CIE 1931 (xyY) space.</em></p>
    <p class='measurement'>
        <span>x: </span><span id='x'>#</span><span>&emsp;y: </span><span id='y'>#</span><span>&emsp;Y: </span><span id='Y'>#</span>
    </p>
    <p/>
    <p/>
    <div>
        <a class='button' href='/config'>Configuration</a>
    </div> 
    <script>
        async function updateData() {
            try {
                const response = await fetch('/getData');
                const contentType = response.headers.get('content-type');
                if (!contentType || !contentType.includes('application/json')) {
                    throw new TypeError('Expected JSON response!');
                }
                var data = await response.json();
                document.getElementById('x').innerText = data.x.toFixed(3);
                document.getElementById('y').innerText = data.y.toFixed(3);
                document.getElementById('Y').innerText = data.Y.toFixed(3);
            } catch (error) {
                console.error('Couldn\'t fetch data:', error);
            }
            setTimeout(updateData, 10);
        }
        updateData();
    </script>)===");
    endHTML(sb);
}

static void handleGetData() {
    char jsonDataBuff[512];
    if (cie_data.has_full_spectrum) {
        snprintf(jsonDataBuff, sizeof(jsonDataBuff),
                 "{\
\"x\":%.5f,\
\"y\":%.5f,\
\"Y\":%.5f,\
\"too_bright\":%s,\
\"too_dark\":%s,\
\"has_full_spectrum\":%s,\
\"fx\":%.5f,\
\"fy\":%.5f,\
\"fz\":%.5f,\
\"f1\":%.5f,\
\"f2\":%.5f,\
\"f3\":%.5f,\
\"f4\":%.5f,\
\"f5\":%.5f,\
\"f6\":%.5f,\
\"f7\":%.5f,\
\"f8\":%.5f,\
\"nir\":%.5f,\
\"vis\":%.5f,\
\"fd\":%.5f}",
                 cie_data.x, cie_data.y, cie_data.Y,
                 getBoolStr(cie_data.too_bright), getBoolStr(cie_data.too_dark),
                 getBoolStr(cie_data.has_full_spectrum),
                 cie_data.spectral_data.xl, cie_data.spectral_data.y,
                 cie_data.spectral_data.z, cie_data.spectral_data.f1,
                 cie_data.spectral_data.f2, cie_data.spectral_data.f3,
                 cie_data.spectral_data.f4, cie_data.spectral_data.f5,
                 cie_data.spectral_data.f6, cie_data.spectral_data.f7,
                 cie_data.spectral_data.f8, cie_data.spectral_data.nir,
                 cie_data.spectral_data.vis, cie_data.spectral_data.fd);
    } else {
        snprintf(jsonDataBuff, sizeof(jsonDataBuff),
                 "{\
\"x\":%.5f,\
\"y\":%.5f,\
\"Y\":%.5f,\
\"too_bright\":%s,\
\"too_dark\":%s,\
\"has_full_spectrum\":%s}",
                 cie_data.x, cie_data.y, cie_data.Y,
                 getBoolStr(cie_data.too_bright), getBoolStr(cie_data.too_dark),
                 getBoolStr(cie_data.has_full_spectrum));
    }

    webserver.send(200, "application/json", jsonDataBuff);
}

static void storeConfigParamStr(const char* name, bool& needs_reboot) {
    String arg_str;
    if (webserver.hasArg(name) && (arg_str = webserver.arg(name)) &&
        !prefs.getString(name).equals(arg_str)) {
        prefs.putString(name, arg_str);
        needs_reboot = true;
    }
}

static void storeConfigParamFloat(const char* name, bool& needs_reboot) {
    if (webserver.hasArg(name)) {
        float arg_float = atoff(webserver.arg(name).c_str()); 
        if (prefs.getFloat(name) != arg_float){
            prefs.putFloat(name, arg_float);
            needs_reboot = true;
        }
    }
}

static void storeConfigParamBool(const char* name, bool& needs_reboot) {
    bool arg_val = webserver.hasArg(name);
    if (prefs.getBool(name) != arg_val) {
        prefs.putBool(name, arg_val);
        needs_reboot = true;
    }
}

static void appendConfigParam(StringBuilder& sb, const char* param_name,
                              const char* label, const char* type = "text",
                              bool required = false) {
    /*
    <div class='form-example'>
        <label for='ssid1'>Primary SSID</label>
        <input type='text' name='ssid1' id='ssid1' required/>
    </div>
    */
    sb.append("<label for='")
        ->append(param_name)
        ->append("'>")
        ->append(label)
        ->append("</label><input type='")
        ->append(type)
        ->append("' name='")
        ->append(param_name)
        ->append("' id='")
        ->append(param_name)
        ->append(required ? "' required " : "' ");
    if (type == "checkbox") {
        if (prefs.getBool(param_name)) sb.append("checked");
    } else if (type == "number" || type == "range") {
        float f = prefs.getFloat(param_name);
        if (!isnan(f))
            sb.append("value='")->append(f)->append("'");
    }
    else {
        String s = prefs.getString(param_name);
        if (!s.isEmpty()) sb.append("value='")->append(s)->append("'");
    }
    sb.append("/>");
}

static void handleConfig() {
    if (webserver.method() == HTTPMethod::HTTP_POST) {
        // Handle configuration parameters
        bool needs_reboot = false;
        bool notify_measurement_app = false;
        storeConfigParamStr(PREF_SSID1, needs_reboot);
        storeConfigParamStr(PREF_PWD1, needs_reboot);
        storeConfigParamStr(PREF_SSID2, needs_reboot);
        storeConfigParamStr(PREF_PWD2, needs_reboot);
        storeConfigParamBool(PREF_STATIC_IP, needs_reboot);
        storeConfigParamStr(PREF_IP_ADDRESS, needs_reboot);
        storeConfigParamStr(PREF_SUBNET, needs_reboot);
        storeConfigParamStr(PREF_GATEWAY, needs_reboot);
        storeConfigParamFloat(PREF_INTEGRATION_TIME, notify_measurement_app);
        storeConfigParamBool(PREF_ENABLE_SPECTRAL, notify_measurement_app);
        storeConfigParamBool(PREF_ENABLE_CALIBRATION, notify_measurement_app);
        storeConfigParamBool(PREF_ENABLE_LED, notify_measurement_app);

        if (needs_reboot) {
            ESP.restart();
        }
        if (notify_measurement_app) {
            enable_spectral = prefs.getBool(PREF_ENABLE_SPECTRAL);
            apply_calibration = prefs.getBool(PREF_ENABLE_CALIBRATION);
            enable_led = prefs.getBool(PREF_ENABLE_LED);
            requested_integration_time = max(0.f, prefs.getFloat(PREF_INTEGRATION_TIME));
        }
    }

    StringBuilder sb = startHTML("Colourbrator - Configuration");
    sb.append(R"===(<h1>Configuration</h1>
    <p><em>Ooooo so many exciting settings to configure here!</em></p>
    <form action='' method='post'>)===");
    appendConfigParam(sb, PREF_SSID1, "Primary SSID", "text", true);
    appendConfigParam(sb, PREF_PWD1, "Password");
    appendConfigParam(sb, PREF_SSID2, "Backup SSID");
    appendConfigParam(sb, PREF_PWD2, "Password");
    appendConfigParam(sb, PREF_STATIC_IP, "Use Static IP", "checkbox");
    appendConfigParam(sb, PREF_IP_ADDRESS, "IP Address");
    appendConfigParam(sb, PREF_SUBNET, "Subnet Mask");
    appendConfigParam(sb, PREF_GATEWAY, "Gateway");
    sb.append("<p></p><p></p>");
    appendConfigParam(sb, PREF_INTEGRATION_TIME, "Integration Time", "number");
    appendConfigParam(sb, PREF_ENABLE_SPECTRAL, "Enable Spectral", "checkbox");
    appendConfigParam(sb, PREF_ENABLE_CALIBRATION, "Enable Calibration", "checkbox");
    appendConfigParam(sb, PREF_ENABLE_LED, "Enable LED", "checkbox");
     sb.append(
        "<input class='button' type='submit' name='SUBMIT' "
        "value='Save'/></form><p/><p/>");
    sb.append(
        "<div class='flex'>\
<a class='button' onclick='fetch(\"/calibrate6500K\")'>Calibrate 6500K</a>\
<a class='button' onclick='fetch(\"/calibrateBlack\")'>Calibrate Black</a>\
<a class='button' onclick='fetch(\"/calibrateGain\")'>Calibrate Gain</a>\
</div><div class='flex'>\
<a class='button' href='/getData'>View Data</a>\
</div><div class='flex'>\
<a class='button' onclick='fetch(\"/startRecording\")'>Start Recording</a>\
<a class='button' onclick='fetch(\"/stopRecording\")'>Stop Recording</a>\
<a class='button' href='/getRecording'>View Recording</a>\
</div class='flex'>\
<p/><div class='flex'><a class='button' href='/..'>Home</a></div>");
    endHTML(sb);
}

static void handleNotFound() {
    auto sb =
        startHTML("Colourbrator - Not Found",
                  "<style>body {background-color: #600 !important;}</style>");
    sb.append(
        "<h1>Page Not Found</h1><p/><p/><p/><div><a class='button' "
        "href='./'>Home</a></div>");
    endHTML(sb, 404);
}

static void handleStartRecording() {
    if (cie_recording.state != CIEDataRecordingState::IN_PROGRESS) {
        request_recording = true;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

static void handleStopRecording() {
    if (cie_recording.state == CIEDataRecordingState::IN_PROGRESS) {
        request_recording = false;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

static void handleGetRecording() {
    if (cie_recording.state != CIEDataRecordingState::DONE) {
        webserver.send(503);
        return;
    }

    StringBuilder sb;
    sb.append("{\"num_samples\":");
    sb.append(cie_recording.num_samples);
    sb.append(",\"duration_ms\":");
    sb.append(cie_recording.duration_ms);
    sb.append(",[");
    for (int i = 0; i < cie_recording.num_samples; i++) {
        auto s = cie_recording.samples[i];
        sb.append("{\"x\":");
        sb.append(s.x, 5);
        sb.append(",\"y\":");
        sb.append(s.y, 5);
        sb.append(",\"Y\":");
        sb.append(s.Y, 5);
        sb.append(",\"ch\":");
        sb.append(s.too_bright);
        sb.append(",\"cl\":");
        sb.append(s.too_dark);
        sb.append("},");
    }
    sb.append("]}");

    webserver.send(200, "application/json", sb.toString());
}

static void handleCalibrate6500K() {
    if (!request_white_calibration) {
        request_white_calibration = true;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

static void handleCalibrateGain() {
    if (!request_gain_calibration) {
        request_gain_calibration = true;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

static void handleCalibrateBlack() {
    if (!request_black_calibration) {
        request_black_calibration = true;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

static void handleEnableFullSpectrum() {
    enable_spectral = true;
    webserver.send(200);
}

static void handleDisableFullSpectrum() {
    enable_spectral = false;
    webserver.send(200);
}

static void handleEnableCalibration() {
    apply_calibration = true;
    webserver.send(200);
}

static void handleDisableCalibration() {
    apply_calibration = false;
    webserver.send(200);
}

static void handleEnableLED() {
    enable_led = true;
    webserver.send(200);
}

static void handleDisableLED() {
    enable_led = false;
    webserver.send(200);
}

static void handlePing() { webserver.send(200); }
