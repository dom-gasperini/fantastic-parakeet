/**
 * @file main.cpp
 * @brief tractive core
 * @version 2.0.1
 * @date 2026-04-17
 *
 * @ref https://espressif-docs.readthedocs-hosted.com/projects/arduino-esp32/en/latest/libraries.html#apis      (api and hal docs)
 * @ref https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/_images/ESP32-S3_DevKitC-1_pinlayout.jpg  (pinout & overview)
 * @ref https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/freertos_idf.html      (FreeRTOS for ESP32 docs)
 */

/*
===============================================================================================
                                      includes
===============================================================================================
*/

#include <Arduino.h>
#include <Wire.h>
#include "driver/twai.h"
#include "rtc.h"
#include "rtc_clk_common.h"
#include "vector"
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>

#include "Data/GpioData.h"
#include "Data/TwaiData.h"
#include "Data/ExecutiveData.h"
#include <Data/DataLogger.h>

#include <pin_config.h>

/*
===============================================================================================
                                    definitions
===============================================================================================
*/

// i2c
#define TELEMETRY_CORE_I2C_ADDR 0x10 // address in hex
#define SERIAL_BAUD_RATE 9600        // baud rate
#define I2C_FREQUENCY 100000         // frequency of bus

// esp now
#define ESP_NOW_TRACTIVE_ADDRESS     {0xC4, 0xDE, 0xE2, 0xC0, 0x75, 0x80}
#define ESP_NOW_TELEMETRY_ADDRESS    {0xC4, 0xDE, 0xE2, 0xC0, 0x75, 0x81}

// tasks: measured in ticks (RTOS ticks interrupt at 1 kHz)
#define EXECUTIVE_REFRESH_RATE 2
#define IO_REFRESH_RATE 2
#define TWAI_REFRESH_RATE 2
#define TELEMETRY_REFRESH_RATE 20
#define DEBUG_REFRESH_RATE 1000

#define TASK_STACK_SIZE 20000 // in bytes

/*
===============================================================================================
                                  global variables
===============================================================================================
*/

// data
DataLogger *g_datalogger = new DataLogger();
ExecutiveData *g_executiveData = new ExecutiveData();
GpioData *g_gpioData = new GpioData();
TwaiData *g_twaiData = new TwaiData();

// twai
static const twai_general_config_t can_general_config = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)TWAI_TX_PIN, (gpio_num_t)TWAI_RX_PIN, TWAI_MODE_NORMAL);
static const twai_timing_config_t can_timing_config = TWAI_TIMING_CONFIG_500KBITS();
static const twai_filter_config_t can_filter_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

// esp now
esp_now_peer_info_t telemetryInfo = {
  .peer_addr = ESP_NOW_TELEMETRY_ADDRESS,
  .channel = 1,
  .ifidx = WIFI_IF_STA,
  .encrypt = false,
};

// rtos task handles
TaskHandle_t xHandleExecutive = NULL;
TaskHandle_t xHandleIo = NULL;
TaskHandle_t xHandleTwai = NULL;
TaskHandle_t xHandleTelemetryUpdate = NULL;
TaskHandle_t xHandleDebug = NULL;

/*
===============================================================================================
                                    function declarations
===============================================================================================
*/

// tasks
void ExecutiveTask(void *pvParameters);
void IoTask(void *pvParameters);
void TwaiTask(void *pvParameters);
void TelemetryTask(void *pvParameters);
void DebugTask(void *pvParameters);

// loop processes
void StateControl(ExecutiveData *executiveData, GpioData *gpioData);
void ProcessState(ExecutiveData *executiveData, GpioData *gpioData, TwaiData *twaiData);
void CalculateCommandedTorque(ExecutiveData *executiveData, GpioData *gpioData);
uint16_t CalculateThrottleResponse(uint16_t value, ExecutiveData *executiveData);
void ProcessBuzzer(GpioData *gpioData, ExecutiveData *executiveData);
void ProcessCooling(GpioData *gpioData);
void ProcessFaults(GpioData *gpioData);
void ProcessBrakes(GpioData *gpioData);
void ProcessAccelerator(GpioData *gpioData, ExecutiveData *executiveData);
void ReadTwaiBus(TwaiData *twaiData);
void WriteTwaiBus(ExecutiveData *executiveData);
void ProcessDriveModeButton(ExecutiveData *executiveData);
GpioData *ProcessWheelSpeed(GpioData *gpioData);

// helpers
ExecutiveSnapshotType MakeExecutiveSnapshot(ExecutiveData *data);
GpioSnapshotType MakeGpioSnapshot(GpioData *data);
TwaiSnapshotType MakeTwaiSnapshot(TwaiData *data);

/*
===============================================================================================
                                            setup
===============================================================================================
*/

void setup()
{
  if (g_datalogger->getDebugEnabled())
  {
    // delay startup by 3 seconds
    vTaskDelay(3000);
  }

  // setup managment struct
  struct setup
  {
    bool ioActive = false;
    bool twaiActive = false;
    bool telemetryActive = false;
  };
  setup setup;

  // -------------------------------------------------------------------------- //

  // ----------------------- initialize serial connection --------------------- //
  Serial.begin(SERIAL_BAUD_RATE);
  Serial.printf("\n\n|--- initializing ---|\n\n");
  // -------------------------------------------------------------------------- //

  // -------------------------- initialize gpio ------------------------------- //
  Serial.printf("gpio:\n");
  analogReadResolution(12);

  // inputs
  pinMode(PEDAL_0_PIN, INPUT_PULLDOWN);
  pinMode(PEDAL_1_PIN, INPUT_PULLDOWN);
  pinMode(FRONT_BRAKE_PIN, INPUT_PULLDOWN);
  pinMode(REAR_BRAKE_PIN, INPUT_PULLDOWN);

  pinMode(COAST_REGEN_PIN, INPUT_PULLDOWN);
  pinMode(BRAKE_REGEN_PIN, INPUT_PULLDOWN);

  pinMode(START_BUTTON_PIN, INPUT_PULLUP);
  pinMode(DRIVE_MODE_BUTTON_PIN, INPUT_PULLUP);

  pinMode(IMD_FAULT_PIN, INPUT_PULLDOWN);
  pinMode(BMS_FAULT_PIN, INPUT_PULLDOWN);
  pinMode(VICORE_FAULT_PIN, INPUT_PULLDOWN);

  pinMode(TRACTION_CONTROL_SWITCH_PIN, INPUT_PULLDOWN);

  pinMode(FR_HALL_EFFECT_PIN, INPUT_PULLDOWN);
  pinMode(FL_HALL_EFFECT_PIN, INPUT_PULLDOWN);
  pinMode(BR_HALL_EFFECT_PIN, INPUT_PULLDOWN);
  pinMode(BL_HALL_EFFECT_PIN, INPUT_PULLDOWN);

  // outputs
  pinMode(VICORE_ENABLE_PIN, OUTPUT);
  pinMode(PRECHARGE_COMPLETE_LED_PIN, OUTPUT);
  pinMode(DRIVE_MODE_LED_PIN, OUTPUT);
  pinMode(BMS_FAULT_LED_PIN, OUTPUT);
  pinMode(IMD_FAULT_LED_PIN, OUTPUT);

  pinMode(FAN_ENABLE_PIN, OUTPUT);

  pinMode(BRAKE_LIGHT_PIN, OUTPUT);

  pinMode(BUZZER_PIN, OUTPUT);

  gpio_set_drive_capability((gpio_num_t)BRAKE_LIGHT_PIN, GPIO_DRIVE_CAP_3);
  gpio_set_drive_capability((gpio_num_t)FAN_ENABLE_PIN, GPIO_DRIVE_CAP_3);

  Serial.printf("\tgpio init [ success ]\n");
  setup.ioActive = true;
  // -------------------------------------------------------------------------- //

  // --------------------- initialize esp-now connection ---------------------- //
  Serial.printf("\ntelemetry:\n");

  // init wifi and config
  if (WiFi.mode(WIFI_STA)) {
    Serial.printf("\twifi init [ success ]\n");

    // set custom mac address
    const uint8_t tractiveAddress[6] = ESP_NOW_TRACTIVE_ADDRESS;
    if (esp_wifi_set_mac(WIFI_IF_STA, tractiveAddress) == ESP_OK) {
      Serial.printf("\twifi set mac [ success ]\n");
    
      esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
      Serial.print("\tmac: "); Serial.println(WiFi.macAddress());
      Serial.print("\tchannel: "); Serial.println(WiFi.channel());

      if (esp_now_init() == ESP_OK) {
        Serial.printf("\tesp-now init [ success ]\n");

        // add peers
        esp_err_t telemetryResult = esp_now_add_peer(&telemetryInfo);

        if (telemetryResult == ESP_OK) {
          Serial.printf("\tadd peers [ success ]\n");

          setup.telemetryActive = true;
        }
        else {
          Serial.printf("\tadd peers [ failed ]\n");
        }
      }

      else {
        Serial.printf("\tesp-now init [ failed ]\n");
      }
    }
    else {
      Serial.printf("\twifi set mac [ failed ]\n");
    }
  }

  else {
    Serial.printf("\twifi init [ failed ]\n");
  }
  // -------------------------------------------------------------------------- //

  // --------------------- initialize twai controller ------------------------- //
  Serial.printf("\ntwai:\n");

  // install twai driver
  if (twai_driver_install(&can_general_config, &can_timing_config, &can_filter_config) == ESP_OK)
  {
    Serial.printf("\ttwai driver install [ success ]\n");

    // start CAN bus
    if (twai_start() == ESP_OK)
    {
      Serial.printf("\ttwai init [ success ]\n");
      twai_reconfigure_alerts(TWAI_ALERT_ALL, NULL);

      setup.twaiActive = true;
    }

    else
    {
      Serial.printf("\ttwai init [ failed ]\n");
    }
  }

  else
  {
    Serial.printf("\ttwai driver install [ failed ]\n");
  }
  // --------------------------------------------------------------------------- //

  // ------------------------ scheduler & task status -------------------------- //
  // task setup status
  Serial.printf("\ntask status:\n");
  Serial.printf("\tio task setup: %s\n", setup.ioActive ? "complete" : "failed");
  Serial.printf("\ttwai task setup: %s\n", setup.twaiActive ? "complete" : "failed");
  Serial.printf("\ttelemetry task setup: %s\n", setup.telemetryActive ? "complete" : "failed");

  // start tasks
  xTaskCreatePinnedToCore(ExecutiveTask, "Exec-Task", TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY, &xHandleExecutive, 0);

  if (setup.ioActive)
  {
    xTaskCreatePinnedToCore(IoTask, "IO-Task", TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY, &xHandleIo, 0);
  }

  if (setup.twaiActive)
  {
    xTaskCreatePinnedToCore(TwaiTask, "Twai-Task", TASK_STACK_SIZE, NULL, 1, &xHandleTwai, 1);
  }

  if (setup.telemetryActive)
  {
    xTaskCreate(TelemetryTask, "Telemetry-Task", TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY, &xHandleTelemetryUpdate);
  }

  if (g_datalogger->getDebugEnabled())
  {
    xTaskCreate(DebugTask, "Debugger-Task", TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY, &xHandleDebug);
  }

  // scheduler status
  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    Serial.printf("\nscheduler status: running\n");
  }
  else
  {
    Serial.printf("\nscheduler status: FAILED\nHALTING OPERATIONS");
    while (1)
    {
    };
  }
  Serial.printf("\n|--- init complete ---|\n\n");
  // ---------------------------------------------------------------------------- //
}

/*
===============================================================================================
                                rtos task functions
===============================================================================================
*/

/**
 * @brief reads and writes i/o
 * @param pvParameters parameters passed to task
 */
void ExecutiveTask(void *pvParameters)
{
  // inits
  const TickType_t xFrequency = pdMS_TO_TICKS(EXECUTIVE_REFRESH_RATE);
  TickType_t taskLastWakeTick = xTaskGetTickCount();

  for (;;)
  {
    // limit task refresh rate
    vTaskDelayUntil(&taskLastWakeTick, xFrequency);

    StateControl(g_executiveData, g_gpioData);
    ProcessState(g_executiveData, g_gpioData, g_twaiData);

    // datalogger
    if (g_datalogger->getDebugEnabled())
    {
      g_datalogger->setExecutiveTaskCount(g_datalogger->getExecutiveTaskCount() + 1);
      g_datalogger->setExecutiveData(g_executiveData);
    }
  }
}

/**
 * @brief reads and writes i/o
 * @param pvParameters parameters passed to task
 */
void IoTask(void *pvParameters)
{
  // inits
  const TickType_t xFrequency = pdMS_TO_TICKS(IO_REFRESH_RATE);
  TickType_t taskLastWakeTick = xTaskGetTickCount();

  for (;;)
  {
    // limit task refresh rate
    vTaskDelayUntil(&taskLastWakeTick, xFrequency);

    // process state
    switch (g_executiveData->getSystemState())
    {
    case ExecutiveData::PRECHARGE_OFF:
      // inputs
      ProcessCooling(g_gpioData);
      ProcessFaults(g_gpioData);
      ProcessDriveModeButton(g_executiveData);
      ProcessBrakes(g_gpioData);
      ProcessWheelSpeed(g_gpioData);

      // ouputs
      digitalWrite(PRECHARGE_COMPLETE_LED_PIN, false);
      digitalWrite(VICORE_ENABLE_PIN, g_gpioData->getVicoreEnable());
      break;

    case ExecutiveData::PRECHARGE_ON:
      // inputs
      ProcessCooling(g_gpioData);
      ProcessFaults(g_gpioData);
      ProcessDriveModeButton(g_executiveData);
      ProcessBrakes(g_gpioData);
      ProcessWheelSpeed(g_gpioData);

      // ouputs
      digitalWrite(PRECHARGE_COMPLETE_LED_PIN, false);
      digitalWrite(VICORE_ENABLE_PIN, g_gpioData->getVicoreEnable());

      break;

    case ExecutiveData::PRECHARGE_DONE:
      // inputs
      ProcessCooling(g_gpioData);
      ProcessFaults(g_gpioData);
      ProcessDriveModeButton(g_executiveData);
      ProcessBrakes(g_gpioData);
      ProcessWheelSpeed(g_gpioData);

      // ouputs
      digitalWrite(PRECHARGE_COMPLETE_LED_PIN, true);
      digitalWrite(VICORE_ENABLE_PIN, g_gpioData->getVicoreEnable());
      break;

    case ExecutiveData::OPERATING_LOW_VOLTAGE:
      // inputs
      ProcessCooling(g_gpioData);
      ProcessFaults(g_gpioData);
      ProcessDriveModeButton(g_executiveData);
      ProcessBrakes(g_gpioData);
      ProcessBuzzer(g_gpioData, g_executiveData);
      ProcessWheelSpeed(g_gpioData);

      // ready to drive indicator
      digitalWrite(PRECHARGE_COMPLETE_LED_PIN, g_executiveData->getReadyToDrive());

      // start button
      if (digitalRead(START_BUTTON_PIN) == LOW)
      {
        g_gpioData->setBuzzerEnable(true);
      }
      else
      {
        g_gpioData->setBuzzerEnable(false);
      }

      // outputs
      digitalWrite(PRECHARGE_COMPLETE_LED_PIN, true);
      digitalWrite(VICORE_ENABLE_PIN, g_gpioData->getVicoreEnable());
      break;

    case ExecutiveData::OPERATING_HIGH_VOLTAGE:
      // inputs
      ProcessCooling(g_gpioData);
      ProcessFaults(g_gpioData);
      ProcessDriveModeButton(g_executiveData);
      ProcessBrakes(g_gpioData);
      ProcessBuzzer(g_gpioData, g_executiveData);
      ProcessWheelSpeed(g_gpioData);
      ProcessAccelerator(g_gpioData, g_executiveData);

      // outputs
      digitalWrite(PRECHARGE_COMPLETE_LED_PIN, false);
      digitalWrite(VICORE_ENABLE_PIN, g_gpioData->getVicoreEnable());
      break;

    case ExecutiveData::OPERATING_FAULT:
      ProcessCooling(g_gpioData);
      ProcessFaults(g_gpioData);
      ProcessWheelSpeed(g_gpioData);
      ProcessBrakes(g_gpioData);
      ProcessDriveModeButton(g_executiveData);

      // outputs
      digitalWrite(PRECHARGE_COMPLETE_LED_PIN, false);
      digitalWrite(VICORE_ENABLE_PIN, g_gpioData->getVicoreEnable());
      break;

    case ExecutiveData::PRECHARGE_ERROR:
      ProcessCooling(g_gpioData);
      ProcessFaults(g_gpioData);
      ProcessWheelSpeed(g_gpioData);
      ProcessBrakes(g_gpioData);
      ProcessDriveModeButton(g_executiveData);

      // outputs
      digitalWrite(PRECHARGE_COMPLETE_LED_PIN, false);
      digitalWrite(VICORE_ENABLE_PIN, g_gpioData->getVicoreEnable());
      break;

    default:
      // Handle unexpected state
      break;
    }

    // datalogger
    if (g_datalogger->getDebugEnabled())
    {
      g_datalogger->setIoTaskCount(g_datalogger->getIoTaskCount() + 1);
      g_datalogger->setIoData(g_gpioData);
    }
  }
}

/**
 * @brief reads and writes twai
 * @param pvParameters parameters passed to task
 */
void TwaiTask(void *pvParameters)
{
  // inits
  const TickType_t xFrequency = pdMS_TO_TICKS(TWAI_REFRESH_RATE);
  TickType_t taskLastWakeTick = xTaskGetTickCount();

  for (;;)
  {
    // limit task refresh rate
    vTaskDelayUntil(&taskLastWakeTick, xFrequency);

    ReadTwaiBus(g_twaiData);
    WriteTwaiBus(g_executiveData);

    // datalogger
    if (g_datalogger->getDebugEnabled())
    {
      g_datalogger->setTwaiTaskCount(g_datalogger->getTwaiTaskCount() + 1);
      g_datalogger->setTwaiData(g_twaiData);
    }
  }
}

/**
 * @brief writes tractive core data to telemetry core
 */
void TelemetryTask(void *pvParameters)
{
  // inits
  const TickType_t xFrequency = pdMS_TO_TICKS(TELEMETRY_REFRESH_RATE);
  TickType_t taskLastWakeTick = xTaskGetTickCount();

  for (;;)
  {
    // limit task refresh rate
    vTaskDelayUntil(&taskLastWakeTick, xFrequency);

    // build message
    CarData carData = {
      .executive = MakeExecutiveSnapshot(g_executiveData),
      .gpio = MakeGpioSnapshot(g_gpioData),
      .twai = MakeTwaiSnapshot(g_twaiData),
    };

    // send message
    const uint8_t telemetryAddress[6] = ESP_NOW_TELEMETRY_ADDRESS;
    esp_err_t result = esp_now_send(telemetryAddress, (uint8_t *) &carData, sizeof(carData));

    // datalogger
    if (g_datalogger->getDebugEnabled())
    {
      g_datalogger->setTelemetryTaskCount(g_datalogger->getTelemetryTaskCount() + 1);
    }
  }
}

/**
 * @brief manages toggle-able debug settings & scheduler debugging
 */
void DebugTask(void *pvParameters)
{
  for (;;)
  {
    // executive
    if (g_datalogger->getExecutiveDebugEnabled())
    {
      g_datalogger->PrintExecutiveDebug();
    }

    // twai
    if (g_datalogger->getTwaiDebugEnabled())
    {
      g_datalogger->PrintTWAIDebug();
    }

    // I/O
    if (g_datalogger->getIoDebugEnabled())
    {
      g_datalogger->PrintIODebug();
    }

    // scheduler
    if (g_datalogger->getSchedulerDebugEnable())
    {
      g_datalogger->PrintScheduler();
    }

    // limit refresh rate
    vTaskDelay(DEBUG_REFRESH_RATE);
  }
}

/*
===============================================================================================
                                    main loop
===============================================================================================
*/

/**
 * @brief main loop
 */
void loop()
{
  // everything is managed by RTOS, so nothing really happens here
  vTaskDelay(1); // prevent watchdog from getting upset
}

/*
===============================================================================================
                                    helpers
===============================================================================================
*/

/**
 * 
 */
ExecutiveSnapshotType MakeExecutiveSnapshot(ExecutiveData *data)
{
    ExecutiveSnapshotType s{};
    s.systemState        = data->getSystemState();
    s.previousSystemState= data->getPreviousSystemState();
    s.readyToDrive       = data->getReadyToDrive();
    s.enableInverter     = data->getEnableInverter();
    s.driveDirection     = data->getDriveDirection();
    s.driveMode          = data->getDriveMode();
    s.torqueCommand      = data->getTorqueCommand();
    s.enableVicore       = data->getEnableVicore();
    s.velocity           = data->getVelocity();
    s.coastRegen         = data->getCoastRegen();
    s.brakeRegen         = data->getBrakeRegen();
    return s;
}

/**
 * 
 */
GpioSnapshotType MakeGpioSnapshot(GpioData *data)
{
    GpioSnapshotType s{};

    // Faults
    s.imdFault  = data->getImdFault();
    s.bmsFault  = data->getBmsFault();
    s.vicoreFault = data->getVicoreFault();

    // Cooling temperatures
    s.coolingTempIn  = data->getCoolingTempIn();
    s.coolingTempOut = data->getCoolingTempOut();

    // Front wheels
    s.frontWheelsSpeed     = data->getFrontWheelsSpeed();
    s.frontWheelSpeedCount = data->getFrontWheelSpeedCount();
    s.frontWheelSpeedTime  = data->getFrontWheelSpeedTime();

    // Back right wheel
    s.brWheelSpeed     = data->getBrWheelSpeed();
    s.brWheelSpeedCount= data->getBrWheelSpeedCount();
    s.brWheelSpeedTime = data->getBrWheelSpeedTime();

    // Back left wheel
    s.blWheelSpeed     = data->getBlWheelSpeed();
    s.blWheelSpeedCount= data->getBlWheelSpeedCount();
    s.blWheelSpeedTime = data->getBlWheelSpeedTime();

    // Inputs
    s.pedal0     = data->getPedal0();
    s.pedal1     = data->getPedal1();
    s.frontBrake = data->getFrontBrake();
    s.rearBrake  = data->getRearBrake();

    // Outputs
    s.vicoreEnable               = data->getVicoreEnable();
    s.brakeLightEnable           = data->getBrakeLightEnable();
    s.fansEnable                 = data->getFansEnable();
    s.buzzerEnable               = data->getBuzzerEnable();
    s.prechargeCompleteLedEnable = data->getprechargeCompleteLedEnable();

    return s;
}


TwaiSnapshotType MakeTwaiSnapshot(TwaiData *data)
{
    TwaiSnapshotType s{};
    s.rinehartRelayWord      = data->getRinehartRelayWord();
    s.rinehartTractiveWord   = data->getRinehartTractiveWord();
    s.rinehartBusVoltage     = data->getRinehartBusVoltage();
    s.bmsPackCurrent         = data->getBmsPackCurrent();
    s.bmsBusVoltage          = data->getBmsBusVoltage();
    s.bmsBatteryCharge       = data->getBmsBatteryCharge();
    return s;
}
