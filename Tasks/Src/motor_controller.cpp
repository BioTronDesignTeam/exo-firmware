#include "motor_controller.hpp"
#include "stm32h7xx_hal_fdcan.h"
#include <stdio.h>
#include "serial_protocol.hpp"
#include "drivers.hpp"

extern FDCAN_HandleTypeDef hfdcan1;

osThreadId_t motorControllerTaskHandle;
osThreadId_t updateEncoderTaskHandle;

static const osThreadAttr_t motorController_attributes = 
{
    .name = "MotorController",
    .stack_size = 1024,
    .priority = (osPriority_t) osPriorityNormal
};

static const osThreadAttr_t updateEncoderTask_attributes = 
{
    .name = "UpdateEncoderTask",
    .stack_size = 1024,
    .priority = (osPriority_t) osPriorityNormal
};

// is this current limit confirmed?
static constexpr float BUS_CURRENT_LIMIT_A = 0.1f;

static void setAllAxisState(uint32_t state)
{
    for (size_t i = 0; i < NUM_ODRIVES; i++) 
    {
        odriveS1Handle[i]->setAxisState(state);
    }
}

void motorControllerMainLoop(void *arg)
{
    bool isClosedLoop = false;

    while (odriveS1Handle[NUM_ODRIVES - 1] == nullptr) 
    {
		osDelay(10);
    }

    uint32_t time = HAL_GetTick();
	for (size_t i = 0; i < NUM_ODRIVES; i++) 
	{
	    odriveS1Handle[i]->getCANAddress();
	}

    while(true)
    {
	    if (BSP_PB_GetState(BUTTON_USER) == BUTTON_PRESSED && HAL_GetTick() - time > 500) {
		    if (isClosedLoop) {
                setAllAxisState(0x1);
                isClosedLoop = false;
            }
            else {
                setAllAxisState(0x8);
                osDelay(100);
                // TODO(bring-up): Same command for every motor.
                for (size_t i = 0; i < NUM_ODRIVES; i++) {
                    odriveS1Handle[i]->setInputVelocity(-5, -0.5f);
                }
                isClosedLoop = true;
                BSP_LED_Off(LED_YELLOW);
            }

            time = HAL_GetTick();
        }

        bool anyClosedLoop = false;
        bool overCurrent = false;

        for (size_t i = 0; i < NUM_ODRIVES; i++) {
            if (odriveS1Handle[i]->heartbeat.axisState == 0x8) anyClosedLoop = true;
            if (odriveS1Handle[i]->busVoltageCurrent.busCurrent > BUS_CURRENT_LIMIT_A) overCurrent = true;
        }

        if (anyClosedLoop) {
            BSP_LED_On(LED_RED);
        }
        else {
            BSP_LED_Off(LED_RED);
        }

        if (overCurrent) {
            setAllAxisState(0x1);
            time = HAL_GetTick();
            isClosedLoop = false;
            BSP_LED_On(LED_YELLOW);
        }

        BSP_LED_Toggle(LED_GREEN);
	    osDelay(50);
    }
}

void callEncoderUpdates(void* args)
{
    while (odriveS1Handle[NUM_ODRIVES - 1] == nullptr) {
        osDelay(10);
    }

    for (;;) 
    {
        for (size_t i = 0; i < NUM_ODRIVES; i++) {
            odriveS1Handle[i]->getEncoderEstimates();
            serial_printf("ODrive %u - position: %f, velocity: %f\r\n",
                          i,
                          odriveS1Handle[i]->encoderEstimates.positionEstimate,
                          odriveS1Handle[i]->encoderEstimates.velocityEstimate);
        }
        osDelay(300);
    }
}

void motorControllerInitTask()
{
    motorControllerTaskHandle = osThreadNew(motorControllerMainLoop, NULL, &motorController_attributes);
    updateEncoderTaskHandle = osThreadNew(callEncoderUpdates, NULL, &updateEncoderTask_attributes);
}
