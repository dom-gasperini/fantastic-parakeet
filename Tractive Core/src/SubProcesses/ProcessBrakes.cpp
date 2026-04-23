/**
 * @file ProcessBrakes.cpp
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

#define PEDAL_MIN 0              // minimum value the pedals can read as
#define PEDAL_MAX 255            // maximum value a pedal can read as
#define BRAKE_LIGHT_THRESHOLD 50 // the threshold that must be crossed for the brake to be considered active, on a scale of PEDAL_MIN to PEDAL_MAX

/**
 *
 */
void ProcessBrakes(GpioData *gpioData)
{
    // read
    float tmpFrontBrake = analogReadMilliVolts(FRONT_BRAKE_PIN);
    gpioData->setFrontBrake(map(tmpFrontBrake, 265, 855, PEDAL_MIN, PEDAL_MAX)); // (0.26V - 0.855V) | values found via testing

    float tmpRearBrake = analogReadMilliVolts(REAR_BRAKE_PIN);
    gpioData->setRearBrake(map(tmpRearBrake, 265, 855, PEDAL_MIN, PEDAL_MAX)); // (0.26V - 0.855V) | values found via testing

    uint16_t brakeAverage = (gpioData->getFrontBrake() + gpioData->getRearBrake()) / 2;
    if (brakeAverage >= BRAKE_LIGHT_THRESHOLD)
    {
        gpioData->setBrakeLightEnable(true);
    }
    else
    {
        gpioData->setBrakeLightEnable(false);
    }

    // write
    digitalWrite(BRAKE_LIGHT_PIN, gpioData->getBrakeLightEnable());
}