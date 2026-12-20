#pragma once

// This file defines a static array of all the apps in Colourbrator.
// When writing a new app, don't forget to add it here.

#include "IApp.h"
#include "TurnOffApp.h"
#include "WifiSetupApp.h"
#include "MeasurementApp.h"

MeasurementApp measurementApp;
WifiSetupApp wifiSetupApp;
TurnOffApp turnOffApp;

IApp* const app_list[] = {&measurementApp, &wifiSetupApp, &turnOffApp};
