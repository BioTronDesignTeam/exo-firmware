/*
 * FDCAN RX routing for multiple ODrives.
 */

#include "drivers.hpp"
#include "odriveS1.hpp"
#include "stm32h7xx_hal_fdcan.h"

extern FDCAN_HandleTypeDef hfdcan1;

extern "C" void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    if (hfdcan != &hfdcan1) return;
    if ((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0) return;

    FDCAN_RxHeaderTypeDef header;

    while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0) {
        uint8_t data[64] = {0};

        if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &header, data) != HAL_OK) break;
        if (header.RxFrameType != FDCAN_DATA_FRAME) continue;

        const uint32_t nodeId = header.Identifier >> 5;
        const uint32_t cmdId = header.Identifier & 0x1F;

        // this is assuming the 0, 1, 2, 3 nodeID naming
        if (nodeId < NUM_ODRIVES && odriveS1Handle[nodeId] != nullptr) 
        {
            odriveS1Handle[nodeId]->handleFrame(cmdId, data);
        }
    }
}
