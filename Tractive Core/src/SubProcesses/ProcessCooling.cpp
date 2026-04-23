/**
 * @file ProcessCooling.cpp
 * @brief
 * @date 2026-04-17
 */

/*
===============================================================================================
                                     includes
===============================================================================================
*/

#include <Arduino.h>
#include <pin_config.h>
#include "Data/GpioData.h"

/*
===============================================================================================
                                    definitions
===============================================================================================
*/

#define COOLING_ENABLE_THRESHOLD 35  // in degrees C
#define COOLING_DISABLE_THRESHOLD 30 // in degrees C

/**
 *
 */
void ProcessCooling(GpioData *gpioData)
{
    // read
    int tmpCoolingIn = analogReadMilliVolts(COOLING_IN_TEMP_PIN);
    gpioData->setCoolingTempIn(map(tmpCoolingIn, 0, 2500, 0, 100)); // find thermistor values via testing

    int tmpCoolingOut = analogReadMilliVolts(COOLING_OUT_TEMP_PIN);
    gpioData->setCoolingTempOut(map(tmpCoolingOut, 0, 2500, 0, 100)); // find thermistor values via testing

    if (gpioData->getCoolingTempOut() >= COOLING_ENABLE_THRESHOLD)
    {
        gpioData->setFansEnable(true);
    }
    if (gpioData->getCoolingTempOut() <= COOLING_DISABLE_THRESHOLD)
    {
        gpioData->setFansEnable(false);
    }

    // write
    digitalWrite(FAN_ENABLE_PIN, gpioData->getFansEnable());
}