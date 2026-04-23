/**
 * @file ProcessState.cpp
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
void ProcessState(ExecutiveData *executiveData, GpioData *gpioData, TwaiData *twaiData)
{
    // process state transition
    if (executiveData->getSystemState() != executiveData->getPreviousSystemState())
    {
        // do something
        executiveData->setPreviousSystemState(executiveData->getSystemState());
    }

    // process state
    switch (executiveData->getSystemState())
    {
    case ExecutiveData::PRECHARGE_OFF:
        if (!gpioData->getImdFault() && !gpioData->getBmsFault())
        {
            executiveData->setSystemState(ExecutiveData::PRECHARGE_ON);
        }
        break;

    case ExecutiveData::PRECHARGE_ON:
        // ensure voltages are above correct values
        if (twaiData->getRinehartBusVoltage() >= (twaiData->getBmsBusVoltage() * PRECHARGE_FLOOR) &&
            (twaiData->getBmsBusVoltage() > MIN_BUS_VOLTAGE))
        {
            executiveData->setSystemState(ExecutiveData::PRECHARGE_DONE);
        }
        break;

    case ExecutiveData::PRECHARGE_DONE:
        // handle voltage error
        if (twaiData->getRinehartBusVoltage() < MIN_BUS_VOLTAGE)
        {
            executiveData->setSystemState(ExecutiveData::PRECHARGE_ERROR);
        }

        executiveData->setSystemState(ExecutiveData::OPERATING_LOW_VOLTAGE);    // basically a pass through state
        break;

    case ExecutiveData::OPERATING_LOW_VOLTAGE:
        // process state
        if (executiveData->getReadyToDrive())
        {
            executiveData->setSystemState(ExecutiveData::OPERATING_HIGH_VOLTAGE);
        }

        // handle voltage error
        if (twaiData->getRinehartBusVoltage() < MIN_BUS_VOLTAGE)
        {
            executiveData->setSystemState(ExecutiveData::PRECHARGE_ERROR);
        }
        break;

    case ExecutiveData::OPERATING_HIGH_VOLTAGE:
        // handle voltage error
        if (twaiData->getRinehartBusVoltage() < MIN_BUS_VOLTAGE)
        {
            executiveData->setSystemState(ExecutiveData::PRECHARGE_ERROR);
        }
        break;

    case ExecutiveData::OPERATING_FAULT:
        // Handle OPERATING_FAULT
        break;

    case ExecutiveData::PRECHARGE_ERROR:
        // reset precharge cycle
        executiveData->setSystemState(ExecutiveData::PRECHARGE_OFF);
        break;

    default:
        // Handle unexpected state
        break;
    }
}