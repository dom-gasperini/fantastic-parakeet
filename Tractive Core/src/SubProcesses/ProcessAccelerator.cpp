/**
 * @file ProcessAccelerator.cpp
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
#include "Data/ExecutiveData.h"
#include "Data/GpioData.h"

/*
===============================================================================================
                                    definitions
===============================================================================================
*/

#define PEDAL_MIN 0           // minimum value the pedals can read as
#define PEDAL_MAX 255         // maximum value a pedal can read as
#define PEDAL_DEADBAND 15     // ~5% of PEDAL_MAX
#define PEDAL_ERROR    0.15   // difference between pedal reads that would suggest there is something wrong
#define MAX_TORQUE 225        // MAX TORQUE RINEHART CAN ACCEPT, DO NOT EXCEED 230!!!
#define MAX_REVERSE_TORQUE 25 // for limiting speed while in reverse

/**
 * @brief calculate throttle response of pedal
 * @param value the raw pedal value
 * @param executiveData pointer to executive data
 * @return uint16_t the commanded torque value
 */
uint16_t CalculateThrottleResponse(uint16_t value, ExecutiveData *executiveData)
{
    // inits
    float processedResponse = 0;
    float exponent = 0;

    // invalid values
    if ((value > PEDAL_MAX) || (value < PEDAL_MIN))
    {
        return 0;
    }

    // apply deadband
    if (value < PEDAL_DEADBAND)
    {
        return 0;
    }

    // response curve based on drive mode
    switch (executiveData->getDriveMode())
    {
    case ExecutiveData::SLOW:
        exponent = 4.0;
        processedResponse = (pow(value, exponent)) / (pow(PEDAL_MAX, exponent) / PEDAL_MAX);
        break;

    case ExecutiveData::ECO:
        exponent = 2.0;
        processedResponse = (pow(value, exponent)) / (pow(PEDAL_MAX, exponent) / PEDAL_MAX);
        break;

    case ExecutiveData::FAST:
        exponent = 0.75;
        processedResponse = (pow(value, exponent)) / (pow(PEDAL_MAX, exponent) / PEDAL_MAX);
        break;

    // if we are in an undefined state, pedals should do nothing
    default:
        return 0;
        break;
    }

    // cast final calculated response to uint16_t
    return (uint16_t)processedResponse;
}

/**
 * @brief Get the Commanded Torque from pedal values
 */
void CalculateCommandedTorque(ExecutiveData *executiveData, GpioData *gpioData)
{
    // inits
    uint16_t commandedTorque = 0;
    uint16_t processedAccelerator = 0;

    // get the pedal average
    uint16_t pedalAverage = (gpioData->getPedal0() + gpioData->getPedal1()) / 2;
    processedAccelerator = CalculateThrottleResponse(pedalAverage, executiveData);

    // drive mode logic (values are 10x because that is the format for Rinehart)
    switch (executiveData->getDriveMode())
    {
    case ExecutiveData::SLOW: // runs at 50% power
        commandedTorque = map(processedAccelerator, PEDAL_MIN, PEDAL_MAX, 0, (MAX_TORQUE * 10) * 0.50);
        break;

    case ExecutiveData::ECO: // runs at 75% power
        commandedTorque = map(processedAccelerator, PEDAL_MIN, PEDAL_MAX, 0, (MAX_TORQUE * 10) * 0.75);
        break;

    case ExecutiveData::FAST: // runs at 100% power
        commandedTorque = map(processedAccelerator, PEDAL_MIN, PEDAL_MAX, 0, (MAX_TORQUE * 10));
        break;

    // error state, set the mode to ECO
    default:
        // we don't want to send a torque command if we were in an undefined state
        commandedTorque = 0;
        break;
    }

    // --- safety checks --- //

    // driving in reverse
    if (executiveData->getDriveDirection()) // forward = false | reverse = true
    {
        if (commandedTorque >= MAX_REVERSE_TORQUE)
        {
            commandedTorque = MAX_REVERSE_TORQUE;
        }
    }

    // pedal difference
    int pedalDifference = gpioData->getPedal0() - gpioData->getPedal1();
    if (_abs(pedalDifference) > (PEDAL_MAX * 0.15))
    {
        commandedTorque = 0;
    }

    // if brake is engaged
    if (gpioData->getBrakeLightEnable())
    {
        commandedTorque = 0;
    }

    // --- finalize commanded torque --- //
    executiveData->setTorqueCommand(commandedTorque);
}

/**
 *
 */
void ProcessAccelerator(GpioData *gpioData, ExecutiveData *executiveData)
{
    uint16_t tmpPedal0 = analogReadMilliVolts(PEDAL_0_PIN); //  (0.59V - 2.75V) | values found via testing
    tmpPedal0 = map(tmpPedal0, 575, 2810, PEDAL_MIN, PEDAL_MAX);
    gpioData->setPedal0(tmpPedal0);

    // read pedals
    uint16_t tmpPedal1 = analogReadMilliVolts(PEDAL_1_PIN);
    tmpPedal1 = map(tmpPedal1, 290, 1425, PEDAL_MIN, PEDAL_MAX); // (0.29V - 1.379V) | values found via testing
    gpioData->setPedal1(tmpPedal1);

    // calculate commanded torque
    CalculateCommandedTorque(executiveData, gpioData);

    // calculate current speed in mph
    // float tmpAverageWheelRpm = (tractiveCoreData.sensors.frontWheelsSpeed + tractiveCoreData.sensors.brWheelSpeed + tractiveCoreData.sensors.blWheelSpeed) / 3;
    // tractiveCoreData.tractive.currentSpeed = tmpAverageWheelRpm * TIRE_DIAMETER * 3.14 * (60 / 63360); // 63360 inches in a mile
}