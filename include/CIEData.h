#pragma once

/// @brief A struct representing the normalised data measured from the colour sensor.
struct CIEData_t {
    float x;
    float y;
    float Y;
    bool too_dark;
    bool too_bright;
};
typedef CIEData_t CIEData;

typedef enum CIEDataRecordingState_t { READY, IN_PROGRESS, DONE } CIEDataRecordingState;

struct CIEDataRecording_t {
    CIEDataRecordingState state;
    uint32_t num_samples;
    uint32_t duration_ms;
    CIEData* samples;
};
typedef CIEDataRecording_t CIEDataRecording;
