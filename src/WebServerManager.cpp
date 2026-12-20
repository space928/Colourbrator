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
static Preferences ws_prefs;

void vWebServerTask(void* _arg);
void handleRoot();
void handleGetData();
void handleGetSpectrum();
void handleConfig();
void handleNotFound();
void handleStartRecording();
void handleStopRecording();
void handleGetRecording();
void handleCalibrate6500K();
void handleCalibrateGain();
void handleCalibrateBlack();
void handleEnableCalibration();
void handleDisableCalibration();
void handleEnableLED();
void handleDisableLED();
void handlePing();

void WebServerManager::run() {
    if (is_running) return;
    is_running = true;

    ws_prefs.begin("wifi-settings", false);
    if (MDNS.begin("colourbrator")) {
        dbg_log_info("MDNS responder started");
    }
    xTaskCreatePinnedToCore(vWebServerTask, "WebServer", 4096, nullptr, 3,
                            &webserver_task, 0);
}

void WebServerManager::stop() { is_running = false; }

bool WebServerManager::isRunning() { return is_running; }

void vWebServerTask(void* _arg) {
    webserver.on("/", handleRoot);
    webserver.on("/getData", handleGetData);
    webserver.on("/getSpectrum", handleGetSpectrum);
    webserver.on("/config", handleConfig);
    webserver.on("/startRecording", handleStartRecording);
    webserver.on("/stopRecording", handleStopRecording);
    webserver.on("/getRecording", handleGetRecording);
    webserver.on("/calibrate6500K", handleCalibrate6500K);
    webserver.on("/calibrateGain", handleCalibrateGain);
    webserver.on("/calibrateBlack", handleCalibrateBlack);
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
    ws_prefs.end();
    vTaskDelete(nullptr);
}

void handleRoot() {
    webserver.send(200, "text/html",
                   R"===(
<html>
  <head>
    <title>Colourbrator</title>
    <style>
        body { background-color: #223; font-family: Arial, Helvetica, Sans-Serif; Color: #ccc; /*max-width: 50rem;*/ }
        .button { padding: .4rem 1rem;border: 1px dashed;border-radius: 5px;color: #ddd;background-color: #334;border-color: #556;text-decoration: none;cursor: pointer;font-size: medium;margin: 5px;}
        .button:hover { background-color: #445; }
        .form-example { padding: 2px; }
        em { color: #aaa; }
        main { display: flex; flex-direction: column; flex-wrap: nowrap; align-items: center; }
        input[type=text] { padding: .3rem .5rem; border: 1px dashed; border-radius: 5px; color: #ddd; cursor: text; background-color: #334; border-color: #556; font-size: medium; margin: 2px 5px; }
        input[type=text]:hover { background-color: #445; }
    </style>
  </head>
  <body>
  <main>
    <h1>Measured Colour</h1>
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
    </script>
    </main>
  </body>
</html>)===");
}

void handleGetData() {
    char jsonDataBuff[256];
    snprintf(jsonDataBuff, sizeof(jsonDataBuff),
             "{\
            \"x\":%.5f,\
            \"y\":%.5f,\
            \"Y\":%.5f,\
            \"too_bright\":%s,\
            \"too_dark\":%s\
        }",
             cie_data.x, cie_data.y, cie_data.Y,
             getBoolStr(cie_data.too_bright), getBoolStr(cie_data.too_dark));
    webserver.send(200, "application/json", jsonDataBuff);
}

void handleGetSpectrum() {
    request_spectral_data = true;
    while (request_spectral_data) {
        delay(1);
    }
    char jsonDataBuff[256];
    snprintf(jsonDataBuff, sizeof(jsonDataBuff),
             "{\
\"x\":%.5f,\
\"y\":%.5f,\
\"z\":%.5f,\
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
\"fd\":%.5f,}",
             spectral_data.xl, spectral_data.y, spectral_data.z,
             spectral_data.f1, spectral_data.f2, spectral_data.f3,
             spectral_data.f4, spectral_data.f5, spectral_data.f6,
             spectral_data.f7, spectral_data.f8, spectral_data.nir,
             spectral_data.vis, spectral_data.fd);
    webserver.send(200, "application/json", jsonDataBuff);
}

#define STORE_CONFIG_PARAM_REBOOT(name, needs_reboot)  \
    if (webserver.hasArg(name)) {                      \
        ws_prefs.putString(name, webserver.arg(name)); \
        needs_reboot = true;                           \
    }

void handleConfig() {
    if (webserver.method() == HTTPMethod::HTTP_POST) {
        // Handle configuration parameters
        bool needs_reboot = false;
        STORE_CONFIG_PARAM_REBOOT("ssid1", needs_reboot)
        STORE_CONFIG_PARAM_REBOOT("ssid2", needs_reboot)
        STORE_CONFIG_PARAM_REBOOT("pwd1", needs_reboot)
        STORE_CONFIG_PARAM_REBOOT("pwd2", needs_reboot)

        if (needs_reboot) {
            ESP.restart();
        }
    }

    webserver.send(200, "text/html",
                   R"===(
<html>
  <head>
    <title>Colourbrator - Setup</title>
    <style>
        body { background-color: #223; font-family: Arial, Helvetica, Sans-Serif; Color: #ccc; }
        .button, button { padding: .4rem 1rem;border: 1px dashed;border-radius: 5px;color: #ddd;background-color: #334;border-color: #556;text-decoration: none;cursor: pointer;font-size: medium;margin: 5px;}
        .button:hover { background-color: #445; }
        .form-example { padding: 2px; }
        em { color: #aaa; }
        main { display: flex; flex-direction: column; flex-wrap: nowrap; align-items: center; }
        input[type=text] { padding: .3rem .5rem; border: 1px dashed; border-radius: 5px; color: #ddd; cursor: text; background-color: #334; border-color: #556; font-size: medium; margin: 2px 5px; }
        input[type=text]:hover { background-color: #445; }
    </style>
  </head>
  <body>
  <main>
    <h1>Configuration</h1>
    <p><em>Ooooo so many exciting settings to configure here!</em></p>
    <form action='' method='post'>
        <div class='form-example'>
            <label for='ssid1'>Primary SSID</label>
            <input type='text' name='ssid1' id='ssid1' required/>
        </div>
        <div class='form-example'>
            <label for='pwd1'>Password</label>
            <input type='text' name='pwd1' id='pwd1'/>
        </div>
        <br/>
        <div class='form-example'>
            <label for='ssid2'>Backup SSID</label>
            <input type='text' name='ssid2' id='ssid2'/>
        </div>
        <div class='form-example'>
            <label for='pwd2'>Password</label>
            <input type='text' name='pwd2' id='pwd2'/>
        </div>
        <br/>
        <div class='form-example'>
            <label for='dhcp'>Use DHCP</label>
            <input type='checkbox' name='dhcp' id='dhcp'/>
        </div>
        <div class='form-example'>
            <label for='ipaddr'>IP Address</label>
            <input type='text' name='ipaddr' id='ipaddr'/>
        </div>
        <div class='form-example'>
            <label for='subnet'>Subnet Mask</label>
            <input type='text' name='subnet' id='subnet'/>
        </div>
        <div class='form-example'>
            <label for='gateway'>Gateway</label>
            <input type='text' name='gateway' id='gateway'/>
        </div>
        <input type='submit' name='SUBMIT' value='Submit'>
    </form>
    <p/>
    <p/>
    <div>
        <a class='button' href='/..'>Home</a>
        <a class='button' href='/calibrate6500K'>Calibrate 6500K</a>
    </div>
  </main>
  </body>
</html>)===");
}

void handleNotFound() {
    webserver.send(404, "text/html",
                   R"===(
<html>
  <head>
    <title>Colourbrator - Not Found</title>
        <style>
        body { background-color: #600; font-family: Arial, Helvetica, Sans-Serif; Color: #ccc; }
        .button { padding: .4rem 1rem;border: 1px dashed;border-radius: 5px;color: #ddd;background-color: #334;border-color: #556;text-decoration: none;cursor: pointer;font-size: medium;margin: 5px;}
        .button:hover { background-color: #445; }
        .form-example { padding: 2px; }
        em { color: #aaa; }
        main { display: flex; flex-direction: column; flex-wrap: nowrap; align-items: center; }
        input[type=text] { padding: .3rem .5rem; border: 1px dashed; border-radius: 5px; color: #ddd; cursor: text; background-color: #334; border-color: #556; font-size: medium; margin: 2px 5px; }
        input[type=text]:hover { background-color: #445; }
    </style>
  </head>
  <body>
  <main>
    <h1>Page Not Found</h1>
    <p/>
    <p/>
    <p/>
    <div>
        <a class='button' href='./'>Home</a>
    </div>
  </main>
  </body>
</html>)===");
}

void handleStartRecording() {
    if (cie_recording.state != CIEDataRecordingState::IN_PROGRESS) {
        request_recording = true;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

void handleStopRecording() {
    if (cie_recording.state == CIEDataRecordingState::IN_PROGRESS) {
        request_recording = false;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

void handleGetRecording() {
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

void handleCalibrate6500K() {
    if (!request_6500K_calibration) {
        request_6500K_calibration = true;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

void handleCalibrateGain() {
    if (!request_gain_calibration) {
        request_gain_calibration = true;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

void handleCalibrateBlack() {
    if (!request_black_calibration) {
        request_black_calibration = true;
        webserver.send(200);
    } else {
        webserver.send(503);
    }
}

void handleEnableCalibration() {
    apply_calibration = true;
    webserver.send(200);
}

void handleDisableCalibration() {
    apply_calibration = false;
    webserver.send(200);
}

void handleEnableLED() {
    enable_led = true;
    webserver.send(200);
}

void handleDisableLED() {
    enable_led = false;
    webserver.send(200);
}

void handlePing() { webserver.send(200); }
