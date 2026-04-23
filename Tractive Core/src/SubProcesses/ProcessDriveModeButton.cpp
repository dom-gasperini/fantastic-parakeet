/**
 * @file ProcessDriveModeButton.cpp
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

/**
 *
 */
void ProcessDriveModeButton(ExecutiveData *executiveData)
{
    // read
    if (digitalRead(DRIVE_MODE_BUTTON_PIN) == LOW)
    {
        switch (executiveData->getDriveMode())
        {
        case ExecutiveData::SLOW:
            executiveData->setDriveMode(ExecutiveData::ECO);
            break;

        case ExecutiveData::ECO:
            executiveData->setDriveMode(ExecutiveData::FAST);
            break;

        case ExecutiveData::FAST:
            executiveData->setDriveMode(ExecutiveData::SLOW);
            break;

        default:
            executiveData->setDriveMode(ExecutiveData::ECO);
            break;
        }
    }

    // write
    // TODO: implement this doing some rgb led stuff
}