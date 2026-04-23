/**
 * @file ProcessFaults.cpp
 * @brief
 * @date 2026-04-17
 */

/*
===============================================================================================
                                     includes
===============================================================================================
*/

#include "Data/GpioData.h"
#include <Arduino.h>
#include <pin_config.h>

/**
 *
 */
void ProcessFaults(GpioData *gpioData)
{
    // read
    if (digitalRead(BMS_FAULT_PIN) == HIGH)
    {
        gpioData->setBmsFault(false);
    }
    else
    {
        gpioData->setBmsFault(true);
    }

    if (digitalRead(IMD_FAULT_PIN) == HIGH)
    {
        gpioData->setImdFault(false);
    }
    else
    {
        gpioData->setImdFault(true);
    }

    if (digitalRead(VICORE_FAULT_PIN) == LOW)
    {
        gpioData->setVicoreFault(false);
    }
    else
    {
        gpioData->setVicoreFault(true);
    }

    // write
    if (gpioData->getBmsFault())
    {
        digitalWrite(BMS_FAULT_LED_PIN, HIGH);
    }
    else
    {
        digitalWrite(BMS_FAULT_LED_PIN, LOW);
    }

    if (gpioData->getImdFault())
    {
        digitalWrite(IMD_FAULT_LED_PIN, HIGH);
    }
    else
    {
        digitalWrite(IMD_FAULT_LED_PIN, LOW);
    }
}
