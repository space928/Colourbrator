#include "MeasurementApp.h"

#include <AS7343.h>
#include <Preferences.h>
#include <WiFi.h>

#include <algorithm>

#include "Config.h"
#include "Display.h"
#include "Globals.h"
#include "debug.h"

// ===================================
// GLOBALS
CIEData cie_data;
bool request_recording;
CIEDataRecording cie_recording;
bool request_black_calibration;
bool request_white_calibration;
bool request_gain_calibration;
bool enable_spectral;
bool apply_calibration;
bool enable_led;
float requested_integration_time;

// ===================================
// LOCALS
static String ip_addr;
static IPAddress last_ip;

static uint32_t recording_start_time;
static std::vector<CIEData> recording;

static AS7343 as7343;
static AS7343_18CH_Data as7343_data_raw;
static AS7343_14CH_Data as7343_data_calib;
static AS7343_14CH_Data as7343_black;
static AS7343_14CH_Data as7343_calibrations;
static AS7343_14CH_Data as7343_gain[13];

static const float default_integration_time_ms = 20;
static int current_gain;
static bool raw_display = false;
static float integration_time_ms = 0;
static const int astep = 599;
static const float astep_time = 0.00278 * (astep + 1);  // 1.66522;
static int atime = 1;
static int max_raw_counts = 1;
static int dark_min_counts = 0;
static int auto_gain_min_counts = 0;
static int auto_gain_max_counts = 0;

// CIE XYZ contribution factors as measured by the manufacturer.
// x, y, z, 1, 2, 3, 4, 5, 6, 7, 8
static const float cie_x_factors[] = {5.27242,  -0.45419, 1.99879,  -0.07879,
                                      -0.12235, -0.33364, -0.06795, 0.00000,
                                      -0.05072, -0.04666, -0.03931};
static const float cie_y_factors[] = {-0.22956, 5.69083,  -0.04011, -0.03269,
                                      -0.01297, -0.06889, -0.17453, 0.00000,
                                      -0.04762, -0.01295, -0.02797};
static const float cie_z_factors[] = {-0.06132, -0.11077, 10.00197, -0.31295,
                                      -0.57885, -0.31281, -0.19657, 0.00000,
                                      -0.03536, -0.06025, -0.12174};
// 7x AS7343_14CH_Data from GAIN_0.5X to GAIN_2048X, normalised such that 32x
// gain is 1
static const float gain_compensation_05x_2048x[] = {0.977777778, 0.974953618,
                                                    0.976958525, 1.056066176,
                                                    1.003649635, 0.97538742,
                                                    0.977920883, 0.984244671,
                                                    0.97945845,  0.974695408,
                                                    0.993560258, 0.97556391,
                                                    0.989776952, 1,
                                                    0.976851852, 0.974025974,
                                                    0.980645161, 1.001838235,
                                                    1.02919708,  0.976298997,
                                                    0.977920883, 0.989805375,
                                                    0.977591036, 0.973758201,
                                                    0.988960442, 0.97556391,
                                                    1.008364312, 1,
                                                    0.975,       0.97309833,
                                                    0.978801843, 0.995404412,
                                                    0.990875912, 0.97538742,
                                                    0.97700092,  0.979610751,
                                                    0.975723623, 0.972820993,
                                                    0.977920883, 0.97462406,
                                                    0.993494424, 1,
                                                    0.973148148, 0.970315399,
                                                    0.973271889, 0.973345588,
                                                    0.974452555, 0.971741112,
                                                    0.973321067, 0.974050046,
                                                    0.974789916, 0.970946579,
                                                    0.97424103,  0.972744361,
                                                    0.978624535, 1,
                                                    1.011111111, 1.010204082,
                                                    1.010138249, 1.011029412,
                                                    1.011861314, 1.010027347,
                                                    1.011039558, 1.011121409,
                                                    1.010270775, 1.010309278,
                                                    1.011959522, 1.011278195,
                                                    1.011152416, 1,
                                                    1.011111111, 1.010204082,
                                                    1.010138249, 1.010110294,
                                                    1.011861314, 1.010027347,
                                                    1.011039558, 1.011121409,
                                                    1.010270775, 1.010309278,
                                                    1.011959522, 1.010338346,
                                                    1.010223048, 1,
                                                    1,           1,
                                                    1,           1,
                                                    1,           1,
                                                    1,           1,
                                                    1,           1,
                                                    1,           1,
                                                    1,           1,
                                                    0.993518519, 0.994434137,
                                                    0.993548387, 1.004616805,
                                                    0.995437956, 0.993618961,
                                                    0.992640294, 0.993512512,
                                                    0.993464052, 0.995313964,
                                                    0.993560258, 0.993421053,
                                                    0.993494424, 1,
                                                    0.987962963, 0.988868275,
                                                    0.988018433, 1.011152416,
                                                    0.989051095, 0.989061076,
                                                    0.988040478, 0.984244671,
                                                    0.985060691, 0.989690722,
                                                    0.988040478, 0.987781955,
                                                    0.98605948,  1,
                                                    0.97962963,  0.982374768,
                                                    0.979723502, 1.01968135,
                                                    0.979927007, 0.979945305,
                                                    0.978840846, 0.977757183,
                                                    0.97945845,  0.985004686,
                                                    0.978840846, 0.981203008,
                                                    0.978624535, 1,
                                                    0.925925926, 0.927643785,
                                                    0.921658986, 1.088,
                                                    0.912408759, 0.911577028,
                                                    0.919963201, 0.926784059,
                                                    0.933706816, 0.937207123,
                                                    0.919963201, 0.939849624,
                                                    0.92936803,  1,
                                                    0.925925926, 0.927643785,
                                                    0.921658986, 1.088,
                                                    0.912408759, 0.911577028,
                                                    0.919963201, 0.926784059,
                                                    0.933706816, 0.937207123,
                                                    0.919963201, 0.939849624,
                                                    0.92936803,  1,
                                                    0.925925926, 0.927643785,
                                                    0.921658986, 1.088,
                                                    0.912408759, 0.911577028,
                                                    0.919963201, 0.926784059,
                                                    0.933706816, 0.937207123,
                                                    0.919963201, 0.939849624,
                                                    0.92936803,  1};
// Channel response for 2700K: xl, y, z, f1, f2, f3, f4, f5, f6, f7, f8, nir,
// vis, fd
const AS7343_14CH_Data target_2700k = {
    0.130127, 0.118796, 0.020177, 0.004927, 0.005205, 0.015214, 0.032343,
    0.039190, 0.102201, 0.140933, 0.185182, 0.205255, 0.833157, 0.833157};
// Channel response for 2800K: xl, y, z, f1, f2, f3, f4, f5, f6, f7, f8, nir,
// vis, fd
const AS7343_14CH_Data target_2800k = {
    0.136306, 0.127191, 0.023411, 0.006010, 0.006221, 0.017345, 0.035736,
    0.042327, 0.105165, 0.141967, 0.182831, 0.196507, 0.831507, 0.831507};
// Channel response for 3200K: xl, y, z, f1, f2, f3, f4, f5, f6, f7, f8, nir,
// vis, fd
const AS7343_14CH_Data target_3200k = {
    0.156269, 0.157348, 0.037934, 0.011507, 0.011112, 0.026424, 0.048991,
    0.053720, 0.113373, 0.142449, 0.171450, 0.166115, 0.820557, 0.820557};
// Channel response for 6500K: xl, y, z, f1, f2, f3, f4, f5, f6, f7, f8, nir,
// vis, fd
const AS7343_14CH_Data target_6500k = {
    0.170185, 0.230274, 0.140866, 0.075375, 0.056332, 0.076504, 0.098169,
    0.081709, 0.097798, 0.095844, 0.091392, 0.062040, 0.675756, 0.675756};

static Preferences prefs;

const char* MeasurementApp::get_name() const { return "Measurement"; }

const char* MeasurementApp::get_short_name() const { return "Measurement"; }

/// @brief Gets the current IP address of the colourbrator and updates the
/// cached string
static void updateIP() {
    auto ip =
        (WiFi.getMode() & WIFI_MODE_AP) ? WiFi.softAPIP() : WiFi.localIP();
    if (ip != last_ip) ip_addr = (last_ip = ip).toString();
}

/// @brief Sets the integration time (per SMUX slice) in milliseconds. Computes
/// auto gain limits.
/// @param time_ms The integration time in milliseconds, values may be rounded
/// to the closest millisecond.
static void setIntegrationTime(float time_ms) {
    integration_time_ms = time_ms;
    atime = (int)(integration_time_ms / (astep_time + 1));
    max_raw_counts = std::min(65535, (astep + 1) * (atime + 1));
    as7343.setASTEP(astep);
    as7343.setATIME(atime);
    auto_gain_min_counts = (int)(max_raw_counts * 0.1f);
    auto_gain_max_counts = std::max((int)(max_raw_counts * 0.8f), 1);
    dark_min_counts = std::max((int)(max_raw_counts * 0.02f), 1);
}

/// @brief Compares the last measured VIS channel counts to thresholds
/// determined by setIntegrationTime and adjusts the gain by up to one step if
/// needed.
/// @return whether the gain needed adjusting.
static bool applyAutoGain() {
    if (as7343_data_raw.vis < auto_gain_min_counts) {
        current_gain =
            min(current_gain + 1, (int)as7343_gain_t::AS7343_GAIN_2048X);
        as7343.setGain((as7343_gain_t)current_gain);
        return true;
    } else if (as7343_data_raw.vis > auto_gain_max_counts) {
        current_gain =
            max(current_gain - 1, (int)as7343_gain_t::AS7343_GAIN_0_5X);
        as7343.setGain((as7343_gain_t)current_gain);
        return true;
    }
    return false;
}

/// @brief Converts raw integer counts to normalised (gain/time) independent
/// counts;
/// @param src
/// @param dst
static void getBasicCounts(const AS7343_18CH_Data& src, AS7343_14CH_Data& dst) {
    float gain = (1 << current_gain) * 0.5;
    float factor = 1 / (gain * integration_time_ms);
    dst.xl = src.xl * factor;
    dst.y = src.y * factor;
    dst.z = src.z * factor;
    dst.f1 = src.f1 * factor;
    dst.f2 = src.f2 * factor;
    dst.f3 = src.f3 * factor;
    dst.f4 = src.f4 * factor;
    dst.f5 = src.f5 * factor;
    dst.f6 = src.f6 * factor;
    dst.f7 = src.f7 * factor;
    dst.f8 = src.f8 * factor;
    dst.nir = src.nir * factor;
    dst.vis = src.vis * factor;
    dst.fd = src.fd * factor;
}

/// @brief Applies stored calibration data to the given basic counts. This
/// includes black-offset correction (as7343_black), scaling correction
/// (as7343_calibrations), and gain non-linearity correction (gain_corr).
/// @param data the basic counts to apply the corrections to.
static void applyCalibration(AS7343_14CH_Data& d) {
    AS7343_14CH_Data gain_corr = as7343_gain[current_gain];
    d.xl = (d.xl - as7343_black.xl) * as7343_calibrations.xl * gain_corr.xl;
    d.y = (d.y - as7343_black.y) * as7343_calibrations.y * gain_corr.y;
    d.z = (d.z - as7343_black.z) * as7343_calibrations.z * gain_corr.z;
    d.f1 = (d.f1 - as7343_black.f1) * as7343_calibrations.f1 * gain_corr.f1;
    d.f2 = (d.f2 - as7343_black.f2) * as7343_calibrations.f2 * gain_corr.f2;
    d.f3 = (d.f3 - as7343_black.f3) * as7343_calibrations.f3 * gain_corr.f3;
    d.f4 = (d.f4 - as7343_black.f4) * as7343_calibrations.f4 * gain_corr.f4;
    d.f5 = (d.f5 - as7343_black.f5) * as7343_calibrations.f5 * gain_corr.f5;
    d.f6 = (d.f6 - as7343_black.f6) * as7343_calibrations.f6 * gain_corr.f6;
    d.f7 = (d.f7 - as7343_black.f7) * as7343_calibrations.f7 * gain_corr.f7;
    d.f8 = (d.f8 - as7343_black.f8) * as7343_calibrations.f8 * gain_corr.f8;
    d.nir =
        (d.nir - as7343_black.nir) * as7343_calibrations.nir * gain_corr.nir;
    d.vis =
        (d.vis - as7343_black.vis) * as7343_calibrations.vis * gain_corr.vis;
    d.fd = (d.fd - as7343_black.fd) * as7343_calibrations.fd * gain_corr.fd;
}

/// @brief Converts a CIE 1931 XYZ colour to a CIE xyY colour.
/// @param X
/// @param Y
/// @param Z
/// @param x_out
/// @param y_out
/// @param Y_out
static void xyz2xyY(float X, float Y, float Z, float& x_out, float& y_out,
                    float& Y_out) {
    float sum = X + Y + Z;
    if (sum <= 1e-9) {
        x_out = y_out = 0;
        Y_out = Y;
        return;
    }
    float factor = 1 / sum;
    x_out = X * factor;
    y_out = Y * factor;
    Y_out = Y;
}

/// @brief Computes the CIE 1931 XYZ colour from the last measurement in
/// as7343_data_calib.
/// @param full_spectrum whether the whole measured spectrum (not just the xl,
/// y, z channels) should be used.
/// @param src
/// @param x_out
/// @param y_out
/// @param z_out
static void computeXYZColour(bool full_spectrum, AS7343_14CH_Data& src,
                             float& x_out, float& y_out, float& z_out) {
    x_out = 0;
    y_out = 0;
    z_out = 0;
    float* data = (float*)(void*)&src;
    if (full_spectrum) {
        for (int i = 0; i < COUNTOF(cie_x_factors); i++)
            x_out += data[i] * cie_x_factors[i];
        for (int i = 0; i < COUNTOF(cie_x_factors); i++)
            y_out += data[i] * cie_y_factors[i];
        for (int i = 0; i < COUNTOF(cie_x_factors); i++)
            z_out += data[i] * cie_z_factors[i];
    } else {
        for (int i = 0; i < 3; i++) x_out += data[i] * cie_x_factors[i];
        for (int i = 0; i < 3; i++) y_out += data[i] * cie_y_factors[i];
        for (int i = 0; i < 3; i++) z_out += data[i] * cie_z_factors[i];
    }
}

/// @brief Measures the current black levels which will be subtracted from
/// future measurements.
static void calibrateBlack() {
    setIntegrationTime(200);
    as7343.setAutoZeroFrequency(1);
    as7343.setSMUXModeCached(AS7343_SMUX_18CH);

    int i = 0;
    bool gain_changed = false;
    do {
        as7343.readAllChannels((uint16_t*)&as7343_data_raw);
        getBasicCounts(as7343_data_raw, as7343_black);

        gain_changed = applyAutoGain();
        i++;
    } while (i < 12 && gain_changed);

    dbg_log_info("Black calibrations:");
    dbg_log_info("GAIN\t\tF1\tF2\tF3\tF4\tF5\tF6\tF7\tF8\tX \tY \tZ ");
    AS7343_14CH_Data* dst = &as7343_black;
    dbg_log_info(
        "%.1f\t\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%."
        "5f\t%.5f",
        (1 << current_gain) * 0.5, dst->f1, dst->f2, dst->f3, dst->f4, dst->f5,
        dst->f6, dst->f7, dst->f8, dst->xl, dst->y, dst->z);

    prefs.putBytes("calib_black", (void*)&as7343_black, sizeof(as7343_black));

    as7343.setSMUXModeCached(AS7343_SMUX_6CH);
    setIntegrationTime(default_integration_time_ms);
    as7343.setAutoZeroFrequency(255);
}

/// @brief Calibrates the gain non-linearity of the system. Requires a
/// broad-spectrum constant brightness light source.
/// @return Whether the caibration was successful. This can fail, if the light
/// source was too dim or too bright.
static bool calibrateGain() {
    as7343.setAutoZeroFrequency(1);
    as7343.setSMUXModeCached(AS7343_SMUX_18CH);
    bool success = false;

    dbg_log_info("Calibrating gain...");
    float integration_time = 20;
    setIntegrationTime(integration_time);
    /*for (int gain = (int)AS7343_GAIN_2048X; gain >= (int)AS7343_GAIN_32X;
         gain--) {
        current_gain = gain;
        as7343.setGain((as7343_gain_t)gain);
        dbg_log_info("Searching for integration time for gain = %.1fX",
                     (1 << current_gain) * 0.5);
        for (int i = 0; i < 100; i++) {
            as7343.readAllChannels((uint16_t*)&as7343_data_raw);
            // Auto-gain but using integration time
            uint16_t min_counts = std::min(auto_gain_min_counts, 200);
            if (as7343_data_raw.vis < min_counts) {
                integration_time *= 1.5;
                if (integration_time > 2000) goto calib_fail;
                setIntegrationTime(integration_time);
                dbg_log_info("        trying for %f ms (%d < %d)",
                             integration_time, as7343_data_raw.vis, min_counts);
            } else if (as7343_data_raw.vis > auto_gain_max_counts) {
                integration_time *= .75;
                if (integration_time < 1) goto calib_fail;
                setIntegrationTime(integration_time);
                dbg_log_info("        trying for %f ms (%d > %d)",
                             integration_time, as7343_data_raw.vis,
                             auto_gain_max_counts);
            } else {
                break;
            }
        }
        dbg_log_info("    integrating for %f ms", integration_time);

        getBasicCounts(as7343_data_raw, as7343_gain[gain]);
    }*/
    {
        as7343.setGain((as7343_gain_t)current_gain);

        memcpy(
            as7343_gain,
            gain_compensation_05x_2048x, sizeof(gain_compensation_05x_2048x) /*- sizeof(AS7343_14CH_Data) * 2*/);
        /*AS7343_14CH_Data base = as7343_gain[AS7343_GAIN_32X];
        for (int gain = (int)AS7343_GAIN_2048X; gain >= (int)AS7343_GAIN_32X;
             gain--) {
            AS7343_14CH_Data* dst = &as7343_gain[gain];
            dst->f1 /= base.f1;
            dst->f2 /= base.f2;
            dst->f3 /= base.f3;
            dst->f4 /= base.f4;
            dst->f5 /= base.f5;
            dst->f6 /= base.f6;
            dst->f7 /= base.f7;
            dst->f8 /= base.f8;
            dst->xl /= base.xl;
            dst->y /= base.y;
            dst->z /= base.z;
        }*/
        dbg_log_info("Gain calibrations:");
        dbg_log_info("GAIN\t\tF1\tF2\tF3\tF4\tF5\tF6\tF7\tF8\tX \tY \tZ ");
        for (int i = 0; i <= (int)AS7343_GAIN_2048X; i++) {
            AS7343_14CH_Data* dst = &as7343_gain[i];
            dbg_log_info(
                "%.1f\t\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%."
                "3f\t%."
                "3f\t%.3f",
                (1 << i) * 0.5, dst->f1, dst->f2, dst->f3, dst->f4, dst->f5,
                dst->f6, dst->f7, dst->f8, dst->xl, dst->y, dst->z);
        }

        prefs.putBytes("calib_gain", (void*)&as7343_gain, sizeof(as7343_gain));
    }

    success = true;
calib_fail:
    as7343.setSMUXModeCached(AS7343_SMUX_6CH);
    setIntegrationTime(default_integration_time_ms);
    as7343.setAutoZeroFrequency(255);
    return success;
}

static bool calibrate6500K() {
    setIntegrationTime(200);
    as7343.setAutoZeroFrequency(1);
    as7343.setSMUXModeCached(AS7343_SMUX_18CH);

    int i = 0;
    bool gain_changed = false;
    do {
        as7343.readAllChannels((uint16_t*)&as7343_data_raw);
        getBasicCounts(as7343_data_raw, as7343_data_calib);

        gain_changed = applyAutoGain();
        i++;
    } while (i < 12 && gain_changed);
    if (gain_changed) {
        as7343.setSMUXModeCached(AS7343_SMUX_6CH);
        setIntegrationTime(default_integration_time_ms);
        as7343.setAutoZeroFrequency(255);
        return false;
    }

    // Remove black offset
    as7343_data_calib.xl = as7343_data_calib.xl - as7343_black.xl;
    as7343_data_calib.y = as7343_data_calib.y - as7343_black.y;
    as7343_data_calib.z = as7343_data_calib.z - as7343_black.z;
    as7343_data_calib.f1 = as7343_data_calib.f1 - as7343_black.f1;
    as7343_data_calib.f2 = as7343_data_calib.f2 - as7343_black.f2;
    as7343_data_calib.f3 = as7343_data_calib.f3 - as7343_black.f3;
    as7343_data_calib.f4 = as7343_data_calib.f4 - as7343_black.f4;
    as7343_data_calib.f5 = as7343_data_calib.f5 - as7343_black.f5;
    as7343_data_calib.f6 = as7343_data_calib.f6 - as7343_black.f6;
    as7343_data_calib.f7 = as7343_data_calib.f7 - as7343_black.f7;
    as7343_data_calib.f8 = as7343_data_calib.f8 - as7343_black.f8;
    as7343_data_calib.nir = as7343_data_calib.nir - as7343_black.nir;
    as7343_data_calib.vis = as7343_data_calib.vis - as7343_black.vis;
    as7343_data_calib.fd = as7343_data_calib.fd - as7343_black.fd;

    // Calibrate
    const AS7343_14CH_Data target_d65 = {0.3866, 0.4831, 0.1704, 0.0392, 0.0444,
                                         0.1134, 0.18,   0.1619, 0.2318, 0.2639,
                                         0.2204, 1,      0.0969, 1};

    // There are 11 colour filters in the measured data, normalise them to the
    // vis channel.
    float recip = 1 / as7343_data_calib.vis;
    as7343_data_calib.xl *= recip;
    as7343_data_calib.y *= recip;
    as7343_data_calib.z *= recip;
    as7343_data_calib.f1 *= recip;
    as7343_data_calib.f2 *= recip;
    as7343_data_calib.f3 *= recip;
    as7343_data_calib.f4 *= recip;
    as7343_data_calib.f5 *= recip;
    as7343_data_calib.f6 *= recip;
    as7343_data_calib.f7 *= recip;
    as7343_data_calib.f8 *= recip;

    as7343_calibrations.xl = target_d65.xl / as7343_data_calib.xl;
    as7343_calibrations.y = target_d65.y / as7343_data_calib.y;
    as7343_calibrations.z = target_d65.z / as7343_data_calib.z;
    as7343_calibrations.f1 = target_d65.f1 / as7343_data_calib.f1;
    as7343_calibrations.f2 = target_d65.f2 / as7343_data_calib.f2;
    as7343_calibrations.f3 = target_d65.f3 / as7343_data_calib.f3;
    as7343_calibrations.f4 = target_d65.f4 / as7343_data_calib.f4;
    as7343_calibrations.f5 = target_d65.f5 / as7343_data_calib.f5;
    as7343_calibrations.f6 = target_d65.f6 / as7343_data_calib.f6;
    as7343_calibrations.f7 = target_d65.f7 / as7343_data_calib.f7;
    as7343_calibrations.f8 = target_d65.f8 / as7343_data_calib.f8;

    prefs.putBytes("calibrations", (void*)&as7343_calibrations,
                   sizeof(as7343_calibrations));

    dbg_log_info("6500K calibrations:");
    dbg_log_info("GAIN\t\tF1\tF2\tF3\tF4\tF5\tF6\tF7\tF8\tX \tY \tZ ");
    AS7343_14CH_Data* dst = &as7343_calibrations;
    dbg_log_info(
        "%.1f\t\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%."
        "3f\t%.3f",
        (1 << current_gain) * 0.5, dst->f1, dst->f2, dst->f3, dst->f4, dst->f5,
        dst->f6, dst->f7, dst->f8, dst->xl, dst->y, dst->z);

    as7343.setSMUXModeCached(AS7343_SMUX_6CH);
    setIntegrationTime(default_integration_time_ms);
    as7343.setAutoZeroFrequency(255);
    return true;
}

static void readBasicData(bool stabilise_gain) {
    as7343.setSMUXModeCached(AS7343_SMUX_6CH);
    bool gain_changed = false;
    int i = 0;
    do {
        as7343.readAllChannels((uint16_t*)&as7343_data_raw);
        getBasicCounts(as7343_data_raw, as7343_data_calib);

        gain_changed = applyAutoGain();
        i++;
    } while (gain_changed && stabilise_gain && i < 12);

    // getBasicCounts(as7343_data_raw, as7343_data_calib);
    if (apply_calibration) applyCalibration(as7343_data_calib);
}

static void readSpectralData(bool stabilise_gain) {
    as7343.setSMUXModeCached(AS7343_SMUX_18CH);
    bool gain_changed = false;
    int i = 0;
    do {
        as7343.readAllChannels((uint16_t*)&as7343_data_raw);
        getBasicCounts(as7343_data_raw, as7343_data_calib);

        gain_changed = applyAutoGain();
        i++;
    } while (gain_changed && stabilise_gain && i < 12);
    as7343.setSMUXModeCached(AS7343_SMUX_6CH);

    // getBasicCounts(as7343_data_raw, as7343_data_calib);
    if (apply_calibration) applyCalibration(as7343_data_calib);
}

void MeasurementApp::setup() {
    auto_clear_display = true;
    ip_addr = (WiFi.getMode() & WIFI_MODE_AP)
                  ? WiFi.softAPIP().toString().c_str()
                  : WiFi.localIP().toString().c_str();
    recording.clear();
    recording.shrink_to_fit();

    prefs.begin("colourbrator");

    enable_spectral = prefs.getBool(PREF_ENABLE_SPECTRAL);
    apply_calibration = prefs.getBool(PREF_ENABLE_CALIBRATION);
    enable_led = prefs.getBool(PREF_ENABLE_LED);

    for (int i = 0; i < 12; i++) ((float*)(void*)&as7343_calibrations)[i] = 1;
    prefs.getBytes("calibrations", (void*)&as7343_calibrations,
                   sizeof(as7343_calibrations));

    for (int i = 0; i < 12 * COUNTOF(as7343_gain); i++)
        ((float*)(void*)&as7343_gain)[i] = 1;
    prefs.getBytes("calib_gain", (void*)&as7343_gain, sizeof(as7343_gain));

    memset(&as7343_black, 0, sizeof(as7343_black));
    prefs.getBytes("calib_black", (void*)&as7343_black, sizeof(as7343_black));

    dbg_log_info("Starting AS7343...");
    Wire.setClock(1000000);
    while (!as7343.begin()) {
        delay(1);
    }
    current_gain = AS7343_GAIN_128X;
    as7343.setGain((as7343_gain_t)current_gain);
    setIntegrationTime(default_integration_time_ms);
    as7343.enableLED(false);
    as7343.enableFlickerDetection(true);
    as7343.setSMUXModeCached(AS7343_SMUX_6CH);
    as7343.setAutoZeroFrequency(255);
    as7343.startMeasurement();
    dbg_log_info("   complete!");
}

void MeasurementApp::teardown() { prefs.end(); }

#define DELTA_TIME(start) ((esp_cpu_get_ccount() - start_t) / 240000.0f)

bool MeasurementApp::tick() {
    if (requested_integration_time != integration_time_ms) {
        if (requested_integration_time == 0) {
            if (integration_time_ms != default_integration_time_ms)
                setIntegrationTime(default_integration_time_ms);
        } else {
            setIntegrationTime(requested_integration_time);
        }
    }

    uint32_t start_t = esp_cpu_get_ccount();
    if (enable_spectral) {
        readSpectralData(false);
    } else {
        readBasicData(false);
    }
    dbg_log_verbose("read data in %.3f ms", DELTA_TIME(start_t));
    // as7343.getFlickerFrequency();

    start_t = esp_cpu_get_ccount();
    float cie_X, cie_Y, cie_Z;
    computeXYZColour(enable_spectral, as7343_data_calib, cie_X, cie_Y, cie_Z);
    xyz2xyY(cie_X, cie_Y, cie_Z, cie_data.x, cie_data.y, cie_data.Y);
    cie_data.has_full_spectrum = enable_spectral;
    if (enable_spectral) cie_data.spectral_data = as7343_data_calib;
    dbg_log_verbose("converted to xyY in %.3f ms", DELTA_TIME(start_t));

    bool analog_clip, digital_clip;
    as7343.getSaturated(analog_clip, digital_clip);
    cie_data.too_bright = analog_clip || digital_clip;
    cie_data.too_dark = current_gain == (int)as7343_gain_t::AS7343_GAIN_2048X &&
                        as7343_data_raw.vis < dark_min_counts;

    if (request_recording &&
        cie_recording.state != CIEDataRecordingState::IN_PROGRESS) {
        recording_start_time = millis();
        cie_recording.state = CIEDataRecordingState::IN_PROGRESS;
        recording.clear();
    }

    if (cie_recording.state == CIEDataRecordingState::IN_PROGRESS) {
        uint32_t dt = millis() - recording_start_time;

        if (dt >= 15000 || !request_recording) {
            cie_recording.duration_ms = dt;
            cie_recording.num_samples = recording.size();
            cie_recording.samples = recording.data();
            cie_recording.state = CIEDataRecordingState::DONE;
        } else {
            recording.push_back(cie_data);
        }
    }

    if (enable_led) {
        as7343.enableLED(true);
    } else {
        as7343.enableLED(false);
    }

    start_t = esp_cpu_get_ccount();
    display.setDrawColor(2);
    display.setFontMode(1);
    display.setFont(u8g2_font_luBIS08_tr);
    display.drawStr(0, 8, "Colourbrator");

    if (request_white_calibration) {
        display.setFont(u8g2_font_scrum_tr);
        display.drawStr(16, 20, "Calibrating!");
        display.sendBuffer();
        delay(100);
        bool success = calibrate6500K();
        dbg_log_info("Calibration completed result = %s",
                     success ? "success" : "failure");
        if (success)
            display.drawStr(16, 36, "Complete!");
        else
            display.drawStr(16, 36, "Failure!");
        display.sendBuffer();
        delay(200);
        request_white_calibration = false;
    } else if (request_gain_calibration) {
        display.setFont(u8g2_font_scrum_tr);
        display.drawStr(16, 20, "Calibrating!");
        display.sendBuffer();
        delay(100);
        bool success = calibrateGain();
        dbg_log_info("Calibration completed result = %s",
                     success ? "success" : "failure");
        if (success)
            display.drawStr(16, 36, "Complete!");
        else
            display.drawStr(16, 36, "Failure!");
        display.sendBuffer();
        delay(200);
        request_gain_calibration = false;
    } else if (request_black_calibration) {
        display.setFont(u8g2_font_scrum_tr);
        display.drawStr(16, 20, "Calibrating!");
        display.sendBuffer();
        delay(100);
        calibrateBlack();
        display.drawStr(16, 36, "Complete!");
        display.sendBuffer();
        request_black_calibration = false;
    }

    if (raw_display) {
        display.setFont(u8g2_font_5x8_tr);
        display.drawStr(3, 20, "X: ");
        display.drawStr(16, 20, getFloatStr(as7343_data_calib.xl, 6));
        display.drawStr(3, 29, "Y: ");
        display.drawStr(16, 29, getFloatStr(as7343_data_calib.y, 6));
        display.drawStr(3, 38, "Z: ");
        display.drawStr(16, 38, getFloatStr(as7343_data_calib.z, 6));
        display.drawStr(3, 47, "NIR: ");
        display.drawStr(26, 47, getFloatStr(as7343_data_calib.nir, 6));
        display.drawStr(3, 56, "VIS: ");
        display.drawStr(26, 56, getFloatStr(as7343_data_calib.vis, 6));
        display.drawStr(70, 56, "raw: ");
        display.drawStr(96, 56, getUInt16Str(as7343_data_raw.vis));
    } else {
        display.setFont(u8g2_font_5x8_tr);
        display.drawStr(3, 20, "x: ");
        display.drawStr(3, 36, "y: ");
        display.drawStr(3, 52, "Y: ");
        display.setFont(u8g2_font_scrum_tr);
        display.drawStr(16, 20, getFloatStr(cie_data.x, 4));
        display.drawStr(16, 36, getFloatStr(cie_data.y, 4));
        display.drawStr(16, 52, getFloatStr(cie_data.Y, 4));
    }

    display.setFont(u8g2_font_5x8_tr);
    if (cie_data.too_bright) {
        display.drawStr(80, 20, "TOO");
        display.drawStr(80, 36, "BRIGHT");
    } else if (cie_data.too_dark) {
        display.drawStr(80, 20, "TOO");
        display.drawStr(80, 36, "DARK");
    }

    display.drawStr(3, DISPLAY_HEIGHT, ip_addr.c_str());
    int x = DISPLAY_WIDTH - 20;
    x += display.drawStr(x, DISPLAY_HEIGHT, "G");
    display.drawStr(x, DISPLAY_HEIGHT, getInt16Str((int16_t)current_gain));
    drawLoadingSpinner(DISPLAY_WIDTH - 6, DISPLAY_HEIGHT, 1);
    dbg_log_verbose("drew UI in %.3f ms", DELTA_TIME(start_t));

    return false;
}
