/**
 * @file ReadTwai.cpp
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

/*
===============================================================================================
                                    definitions
===============================================================================================
*/

#define TWAI_BLOCK_DELAY    0       // time to block to complete function call in FreeRTOS ticks
#define RINE_VOLT_INFO_ADDR 0x0A7   // get rinehart electrical information
#define BMS_GEN_DATA_ADDR   0x6B0   // important BMS data
#define BMS_CELL_DATA_ADDR  0x6B2   // cell data

/**
 *
 */
void ReadTwaiBus(TwaiData *twaiData)
{
    // inits
    twai_message_t incomingMessage;
    uint8_t tmp1, tmp2;

    // if rx queue is full clear it (this is bad, implement twai message filtering)
    uint32_t alerts;
    twai_read_alerts(&alerts, pdMS_TO_TICKS(TWAI_BLOCK_DELAY));
    if (alerts & TWAI_ALERT_RX_QUEUE_FULL)
    {
        twai_clear_receive_queue();
    }

    // check for new messages in the CAN buffer
    if (twai_receive(&incomingMessage, pdMS_TO_TICKS(TWAI_BLOCK_DELAY)) == ESP_OK)
    { // if there are messages to be read
        int id = incomingMessage.identifier;

        // parse out data
        switch (id)
        {
        // Rinehart: voltage information
        case RINE_VOLT_INFO_ADDR:
            // rinehart voltage is spread across the first 2 bytes
            tmp1 = incomingMessage.data[0];
            tmp2 = incomingMessage.data[1];

            // combine the first two bytes and assign that to the rinehart voltage
            twaiData->setRinehartBusVoltage((tmp2 << 8) | tmp1); // little endian combination: value = (byte2 << 8) | byte1;
            break;

        // BMS: general pack data
        case BMS_GEN_DATA_ADDR:
            // pack current
            tmp1 = incomingMessage.data[0];
            tmp2 = incomingMessage.data[1];
            twaiData->setBmsPackCurrent((tmp1 << 8) | tmp2); // big endian combination: value = (byte1 << 8) | byte2;

            // pack voltage
            tmp1 = incomingMessage.data[2];
            tmp2 = incomingMessage.data[3];
            twaiData->setBmsBusVoltage((((tmp1 << 8) | tmp2) / 10)); // big endian combination: value = (byte1 << 8) | byte2;

            // state of charge
            twaiData->setBmsBatteryCharge(incomingMessage.data[4]);
            break;

        // BMS: cell data
        case BMS_CELL_DATA_ADDR:
            // tractiveCoreData.orion.minCellVoltage = incomingMessage.data[0];
            // tractiveCoreData.orion.maxCellVoltage = incomingMessage.data[1];
            break;

        default:
            // do nothing
            break;
        }
    }
}
