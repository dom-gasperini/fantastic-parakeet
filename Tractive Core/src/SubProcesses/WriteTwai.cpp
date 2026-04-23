/**
 * @file WriteTwai.cpp
 * @brief
 * @date 2026-04-17
 */

/*
===============================================================================================
                                      includes
===============================================================================================
*/

#include "driver/twai.h"
#include "rtc.h"
#include "rtc_clk_common.h"
#include <Arduino.h>
#include "Data/TwaiData.h"
#include "Data/ExecutiveData.h"

/*
===============================================================================================
                                    definitions
===============================================================================================
*/

#define TWAI_BLOCK_DELAY 0            // time to block to complete function call in FreeRTOS ticks
#define RINE_MOTOR_INFO_ADDR 0x0A5    // get motor information from Rinehart
#define RINE_BUS_INFO_ADDR 0x0AA      // get rinehart relay information
#define RINE_MOTOR_CONTROL_ADDR 0x0C0 // motor command address
#define RINE_BUS_CONTROL_ADDR 0x0C1   // control rinehart relay states
#define TWAI_MAX_TORQUE 225           // MAX TORQUE RINEHART CAN ACCEPT, DO NOT EXCEED 230!!!

/**
 *
 */
void WriteTwaiBus(ExecutiveData *executiveData)
{
    // inits
    // tractive system control message
    twai_message_t rinehartMessage;
    rinehartMessage.identifier = RINE_MOTOR_CONTROL_ADDR;
    rinehartMessage.flags = TWAI_MSG_FLAG_NONE;
    rinehartMessage.data_length_code = 8;

    // --- precharge message --- //
    twai_message_t prechargeCtrlMessage;
    prechargeCtrlMessage.identifier = RINE_BUS_CONTROL_ADDR;
    prechargeCtrlMessage.flags = TWAI_MSG_FLAG_NONE;
    prechargeCtrlMessage.data_length_code = 8;

    // configure messages
    switch (executiveData->getSystemState())
    {
    case ExecutiveData::PRECHARGE_OFF:
        // --- write --- //
        // build message
        rinehartMessage.data[0] = 0x00; // commanded torque is sent across two bytes
        rinehartMessage.data[1] = 0x00;
        rinehartMessage.data[2] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[3] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[4] = executiveData->getDriveDirection();            // 1: forward | 0: reverse (we run in reverse!)
        rinehartMessage.data[5] = executiveData->getEnableInverter();            // enable inverter command
        rinehartMessage.data[6] = (TWAI_MAX_TORQUE * 10) & 0xFF;                 // this is the max torque value that rinehart will push
        rinehartMessage.data[7] = (TWAI_MAX_TORQUE * 10) >> 8;                   // rinehart expects 10x value spread across 2 bytes

        // message is sent to rinehart to turn everything off
        prechargeCtrlMessage.data[0] = 0x01; // parameter address. LSB
        prechargeCtrlMessage.data[1] = 0x00; // parameter address. MSB
        prechargeCtrlMessage.data[2] = 0x01; // Read / Write Mode (0 = read | 1 = write)
        prechargeCtrlMessage.data[3] = 0x00; // N/A
        prechargeCtrlMessage.data[4] = 0x00; // Data: ( 0: all off | 1: relay 1 on | 2: relay 2 on | 3: relay 1 & 2 on )
        prechargeCtrlMessage.data[5] = 0x55; // 0x55 means external relay control
        prechargeCtrlMessage.data[6] = 0x00; // N/A
        prechargeCtrlMessage.data[7] = 0x00; // N/A
        break;

    case ExecutiveData::PRECHARGE_ON:
        // --- write --- //
        rinehartMessage.data[0] = 0x00; // commanded torque is sent across two bytes
        rinehartMessage.data[1] = 0x00;
        rinehartMessage.data[2] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[3] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[4] = executiveData->getDriveDirection();            // 1: forward | 0: reverse (we run in reverse!)
        rinehartMessage.data[5] = executiveData->getEnableInverter();            // enable inverter command
        rinehartMessage.data[6] = (TWAI_MAX_TORQUE * 10) & 0xFF;                 // this is the max torque value that rinehart will push
        rinehartMessage.data[7] = (TWAI_MAX_TORQUE * 10) >> 8;                   // rinehart expects 10x value spread across 2 bytes

        // message is sent to rinehart to turn on precharge relay
        // precharge relay is on relay 1 in Rinehart
        prechargeCtrlMessage.data[0] = 0x01; // parameter address. LSB
        prechargeCtrlMessage.data[1] = 0x00; // parameter address. MSB
        prechargeCtrlMessage.data[2] = 0x01; // Read / Write Mode (0 = read | 1 = write)
        prechargeCtrlMessage.data[3] = 0x00; // N/A
        prechargeCtrlMessage.data[4] = 0x01; // Data: ( 0: all off | 1: relay 1 on | 2: relay 2 on | 3: relay 1 & 2 on )
        prechargeCtrlMessage.data[5] = 0x55; // 0x55 means external relay control
        prechargeCtrlMessage.data[6] = 0x00; // N/A
        prechargeCtrlMessage.data[7] = 0x00; // N/A
        break;

    case ExecutiveData::PRECHARGE_DONE:
        // --- write --- //
        rinehartMessage.data[0] = 0x00; // commanded torque is sent across two bytes
        rinehartMessage.data[1] = 0x00;
        rinehartMessage.data[2] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[3] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[4] = executiveData->getDriveDirection();            // 1: forward | 0: reverse (we run in reverse!)
        rinehartMessage.data[5] = executiveData->getEnableInverter();            // enable inverter command
        rinehartMessage.data[6] = (TWAI_MAX_TORQUE * 10) & 0xFF;                 // this is the max torque value that rinehart will push
        rinehartMessage.data[7] = (TWAI_MAX_TORQUE * 10) >> 8;                   // rinehart expects 10x value spread across 2 bytes

        // message is sent to rinehart to turn everything on
        // Keep precharge relay on and turn on main contactor
        prechargeCtrlMessage.data[0] = 0x01; // parameter address. LSB
        prechargeCtrlMessage.data[1] = 0x00; // parameter address. MSB
        prechargeCtrlMessage.data[2] = 0x01; // Read / Write Mode (0 = read | 1 = write)
        prechargeCtrlMessage.data[3] = 0x00; // N/A
        prechargeCtrlMessage.data[4] = 0x03; // Data: ( 0: all off | 1: relay 1 on | 2: relay 2 on | 3: relay 1 & 2 on )
        prechargeCtrlMessage.data[5] = 0x55; // 0x55 means external relay control
        prechargeCtrlMessage.data[6] = 0x00; // N/A
        prechargeCtrlMessage.data[7] = 0x00; // N/A
        break;

    case ExecutiveData::OPERATING_LOW_VOLTAGE:
        // --- write --- //
        rinehartMessage.data[0] = 0x00; // commanded torque is sent across two bytes
        rinehartMessage.data[1] = 0x00;
        rinehartMessage.data[2] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[3] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[4] = executiveData->getDriveDirection();            // 1: forward | 0: reverse (we run in reverse!)
        rinehartMessage.data[5] = executiveData->getEnableInverter();            // enable inverter command
        rinehartMessage.data[6] = (TWAI_MAX_TORQUE * 10) & 0xFF;                 // this is the max torque value that rinehart will push
        rinehartMessage.data[7] = (TWAI_MAX_TORQUE * 10) >> 8;                   // rinehart expects 10x value spread across 2 bytes

        // message is sent to rinehart to turn everything on
        // Keep precharge relay on and turn on main contactor
        prechargeCtrlMessage.data[0] = 0x01; // parameter address. LSB
        prechargeCtrlMessage.data[1] = 0x00; // parameter address. MSB
        prechargeCtrlMessage.data[2] = 0x01; // Read / Write Mode (0 = read | 1 = write)
        prechargeCtrlMessage.data[3] = 0x00; // N/A
        prechargeCtrlMessage.data[4] = 0x03; // Data: ( 0: all off | 1: relay 1 on | 2: relay 2 on | 3: relay 1 & 2 on )
        prechargeCtrlMessage.data[5] = 0x55; // 0x55 means external relay control
        prechargeCtrlMessage.data[6] = 0x00; // N/A
        prechargeCtrlMessage.data[7] = 0x00; // N/A
        break;

    case ExecutiveData::OPERATING_HIGH_VOLTAGE:
        // --- write --- //
        rinehartMessage.data[0] = executiveData->getTorqueCommand() & 0xFF; // commanded torque is sent across two bytes
        rinehartMessage.data[1] = executiveData->getTorqueCommand() >> 8;
        rinehartMessage.data[2] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[3] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[4] = executiveData->getDriveDirection();            // 1: forward | 0: reverse (we run in reverse!)
        rinehartMessage.data[5] = executiveData->getEnableInverter();            // enable inverter command
        rinehartMessage.data[6] = (TWAI_MAX_TORQUE * 10) & 0xFF;                 // this is the max torque value that rinehart will push
        rinehartMessage.data[7] = (TWAI_MAX_TORQUE * 10) >> 8;                   // rinehart expects 10x value spread across 2 bytes

        // message is sent to rinehart to turn everything on
        // Keep precharge relay on and turn on main contactor
        prechargeCtrlMessage.data[0] = 0x01; // parameter address. LSB
        prechargeCtrlMessage.data[1] = 0x00; // parameter address. MSB
        prechargeCtrlMessage.data[2] = 0x01; // Read / Write Mode (0 = read | 1 = write)
        prechargeCtrlMessage.data[3] = 0x00; // N/A
        prechargeCtrlMessage.data[4] = 0x03; // Data: ( 0: all off | 1: relay 1 on | 2: relay 2 on | 3: relay 1 & 2 on )
        prechargeCtrlMessage.data[5] = 0x55; // 0x55 means external relay control
        prechargeCtrlMessage.data[6] = 0x00; // N/A
        prechargeCtrlMessage.data[7] = 0x00; // N/A
        break;

    case ExecutiveData::OPERATING_FAULT:
        // --- write --- //
        rinehartMessage.data[0] = 0x00; // commanded torque is sent across two bytes
        rinehartMessage.data[1] = 0x00;
        rinehartMessage.data[2] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[3] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[4] = executiveData->getDriveDirection();            // 1: forward | 0: reverse (we run in reverse!)
        rinehartMessage.data[5] = executiveData->getEnableInverter();            // enable inverter command
        rinehartMessage.data[6] = (TWAI_MAX_TORQUE * 10) & 0xFF;                 // this is the max torque value that rinehart will push
        rinehartMessage.data[7] = (TWAI_MAX_TORQUE * 10) >> 8;                   // rinehart expects 10x value spread across 2 bytes

        // message is sent to rinehart to turn everything off
        prechargeCtrlMessage.data[0] = 0x01; // parameter address. LSB
        prechargeCtrlMessage.data[1] = 0x00; // parameter address. MSB
        prechargeCtrlMessage.data[2] = 0x01; // Read / Write Mode (0 = read | 1 = write)
        prechargeCtrlMessage.data[3] = 0x00; // N/A
        prechargeCtrlMessage.data[4] = 0x00; // Data: ( 0: all off | 1: relay 1 on | 2: relay 2 on | 3: relay 1 & 2 on )
        prechargeCtrlMessage.data[5] = 0x55; // 0x55 means external relay control
        prechargeCtrlMessage.data[6] = 0x00; // N/A
        prechargeCtrlMessage.data[7] = 0x00; // N/A
        break;

    case ExecutiveData::PRECHARGE_ERROR:
        // --- write --- //
        rinehartMessage.data[0] = 0x00; // commanded torque is sent across two bytes
        rinehartMessage.data[1] = 0x00;
        rinehartMessage.data[2] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[3] = 0x00;                                          // speed command NOT USING
        rinehartMessage.data[4] = executiveData->getDriveDirection();            // 1: forward | 0: reverse (we run in reverse!)
        rinehartMessage.data[5] = executiveData->getEnableInverter();            // enable inverter command
        rinehartMessage.data[6] = (TWAI_MAX_TORQUE * 10) & 0xFF;                 // this is the max torque value that rinehart will push
        rinehartMessage.data[7] = (TWAI_MAX_TORQUE * 10) >> 8;                   // rinehart expects 10x value spread across 2 bytes

        // message is sent to rinehart to turn everything off
        prechargeCtrlMessage.data[0] = 0x01; // parameter address. LSB
        prechargeCtrlMessage.data[1] = 0x00; // parameter address. MSB
        prechargeCtrlMessage.data[2] = 0x01; // Read / Write Mode (0 = read | 1 = write)
        prechargeCtrlMessage.data[3] = 0x00; // N/A
        prechargeCtrlMessage.data[4] = 0x00; // Data: ( 0: all off | 1: relay 1 on | 2: relay 2 on | 3: relay 1 & 2 on )
        prechargeCtrlMessage.data[5] = 0x55; // 0x55 means external relay control
        prechargeCtrlMessage.data[6] = 0x00; // N/A
        prechargeCtrlMessage.data[7] = 0x00; // N/A
        break;

    default:
        // TODO: do something productive here
        break;
    }

    // queue all messages for transmission
    esp_err_t rinehartCtrlResult = twai_transmit(&rinehartMessage, pdMS_TO_TICKS(TWAI_BLOCK_DELAY));
    esp_err_t prechargeCtrlMessageResult = twai_transmit(&prechargeCtrlMessage, pdMS_TO_TICKS(TWAI_BLOCK_DELAY));
}
