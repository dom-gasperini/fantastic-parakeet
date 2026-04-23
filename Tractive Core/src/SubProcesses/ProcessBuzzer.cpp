/**
 * @file ProcessBuzzer.cpp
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
#include "Data/ExecutiveData.h"

/*
===============================================================================================
                                    definitions
===============================================================================================
*/

#define BUZZER_DURATION 2000 // in milliseconds TOOD: divide by task or system tick to convert to real time

/*
===============================================================================================
                                  global variables
===============================================================================================
*/

int g_buzzerTimer = BUZZER_DURATION;

/**
 *
 */
void ProcessBuzzer(GpioData *gpioData, ExecutiveData *executiveData)
{
    if (gpioData->getBuzzerEnable())
    {
        // buzz buzzer
        digitalWrite(BUZZER_PIN, HIGH);
        g_buzzerTimer--;

        // process timer
        if (g_buzzerTimer <= 0)
        {
            gpioData->setBuzzerEnable(false);
            digitalWrite(BUZZER_PIN, LOW);
            g_buzzerTimer = BUZZER_DURATION;

            executiveData->setReadyToDrive(true);
        }
    }
}