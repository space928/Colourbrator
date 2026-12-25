#pragma once

// WARNING: Some code relies on the specific alignment and ordering of these members.
typedef struct {
    float xl;
    float y;
    float z;

    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float f7;
    float f8;
    
    float nir;
    float vis;
    float fd;
} AS7343_14CH_Data;

/// @brief A struct representing the normalised data measured from the colour sensor.
struct CIEData_t {
    float x;
    float y;
    float Y;
    bool too_dark;
    bool too_bright;
    bool has_full_spectrum;
    AS7343_14CH_Data spectral_data;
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
