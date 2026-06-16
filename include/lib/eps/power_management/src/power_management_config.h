#pragma once
#include <Arduino.h>
#include <ADS1X15.h>
#include <cmath>

float printBatteryVoltage(float measuredVoltage);

float printBatteryVoltage_interpolation(float measuredVoltage);

float printBatteryVoltage_CubicSplineInterpolation(float measuredVoltage);

bool trip(float pastCurrents[]);

double printTripTime(float batteryCurrent);

double printSoC(float batteryVoltage);

float printMissionDuration(float pastCurrents[]);