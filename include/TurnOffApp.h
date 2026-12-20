#pragma once

#include "IApp.h"

class TurnOffApp : public IApp {
   public:
    const char* get_name() const override;
    const char* get_short_name() const override;
    void setup() override;
    void teardown() override;
    bool tick() override;
};

void shutdown();
