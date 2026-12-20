#pragma once

#include <Adafruit_AS7343.h>

// WARNING: Some code relies on the specific alignment and ordering of these members.
typedef struct {
    uint16_t z;
    uint16_t y;
    uint16_t xl;
    uint16_t nir;
    uint16_t vis;
    uint16_t fd;
} AS7343_6CH_Data;

// WARNING: Some code relies on the specific alignment and ordering of these members.
typedef struct {
    uint16_t z;
    uint16_t y;
    uint16_t xl;
    uint16_t nir;
    uint16_t vis;
    uint16_t fd;

    uint16_t f2;
    uint16_t f3;
    uint16_t f4;
    uint16_t f6;
    uint16_t vis2;
    uint16_t fd2;
} AS7343_12CH_Data;

// WARNING: Some code relies on the specific alignment and ordering of these members.
typedef struct {
    uint16_t z;
    uint16_t y;
    uint16_t xl;
    uint16_t nir;
    uint16_t vis;
    uint16_t fd;

    uint16_t f2;
    uint16_t f3;
    uint16_t f4;
    uint16_t f6;
    uint16_t vis2;
    uint16_t fd2;

    uint16_t f1;
    uint16_t f7;
    uint16_t f8;
    uint16_t f5;
    uint16_t vis3;
    uint16_t fd3;
} AS7343_18CH_Data;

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


class AS7343 : public Adafruit_AS7343 {
   public:
    using Adafruit_AS7343::setBank;
    //bool setBank(bool bank1) { Adafruit_AS7343::setBank(bank1); }

    bool getSaturated(bool& analog, bool& digital) {
        setBank(false);
        uint8_t reg = 0;
        bool success = readReg(AS7343_STATUS2, &reg, 1);
        analog = (reg & 8) != 0;
        digital = (reg & 16) != 0;
        return success;
    }

    bool setSMUXModeCached(as7343_smux_mode_t mode) {
        if (mode != current_smux_mode && setSMUXMode(mode)) {
            current_smux_mode = mode;
            return true;
        }
        return false;
    }

   private:
    as7343_smux_mode_t current_smux_mode = (as7343_smux_mode_t)-1;

    bool readReg(uint16_t address, uint8_t* buffer, size_t len) {
        uint8_t addrbuffer[2] = {(uint8_t)(address & 0xFF),
                                 (uint8_t)(address >> 8)};
        return i2c_dev->write_then_read(addrbuffer, 1, buffer, len);
    }
};
