/**
 * @file StateControl.cpp
 * @brief
 * @date 2026-04-17
 */

/*
===============================================================================================
                                      includes
===============================================================================================
*/

#include "Data/ExecutiveData.h"
#include "Data/GpioData.h"
#include "Data/TwaiData.h"

/*
===============================================================================================
                                    definitions
===============================================================================================
*/

#define MIN_BUS_VOLTAGE 150 // min bus voltage
#define PRECHARGE_FLOOR 0.8 // precentage of bus voltage rinehart should be at

/**
 *
 */
void StateControl(ExecutiveData *executiveData, GpioData *gpioData)
{
    // process state transition
    if (executiveData->getSystemState() != executiveData->getPreviousSystemState())
    {
        // do something once per state

        // update previous state
        executiveData->setPreviousSystemState(executiveData->getSystemState());
    }

    // process state
    switch (executiveData->getSystemState())
    {
    case ExecutiveData::PRECHARGE_OFF:
        executiveData->setEnableVicore(false);
        executiveData->setReadyToDrive(false);
        break;

    case ExecutiveData::PRECHARGE_ON:
        gpioData->setVicoreEnable(false);
        executiveData->setReadyToDrive(false);
        break;

    case ExecutiveData::PRECHARGE_DONE:
        gpioData->setVicoreEnable(true);
        executiveData->setReadyToDrive(false);
        break;

    case ExecutiveData::OPERATING_LOW_VOLTAGE:
        gpioData->setVicoreEnable(true);
        gpioData->setprechargeCompleteLedEnable(true);
        break;

    case ExecutiveData::OPERATING_HIGH_VOLTAGE:
        gpioData->setVicoreEnable(true);
        executiveData->setEnableInverter(true);
        break;

    case ExecutiveData::OPERATING_FAULT:
        executiveData->setEnableInverter(false);
        executiveData->setTorqueCommand(0);
        break;

    case ExecutiveData::PRECHARGE_ERROR:
        // ensure car cannot drive
        gpioData->setVicoreEnable(false);
        executiveData->setEnableInverter(false);
        executiveData->setTorqueCommand(0);
        break;

    default:
        // Handle unexpected state
        break;
    }
}