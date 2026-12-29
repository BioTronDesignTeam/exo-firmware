#include "drivers.hpp"
#include "cmsis_os2.h"
// Credit: WARG efs-zeropilot for code structure!
#include <new>
// All the hardware handles
extern FDCAN_HandleTypeDef hfdcan1;
extern I2C_HandleTypeDef hi2c1; 
extern I2C_HandleTypeDef hi2c2;
extern I2C_HandleTypeDef hi2c4;


static constexpr uint8_t ODRIVE_NODE_IDS[NUM_ODRIVES] = {0, 1, 2, 3};

// Following best practices, we statically allocate memory for each driver class
// Note that we just put the class name in the brackets as alignas(className) is
// equivalent to alignas(alignof(className)) which aligns everything correctly!
alignas(ODRIVES1) static uint8_t odriveS1Storage[NUM_ODRIVES][sizeof(ODRIVES1)];
// alignas(MPU6050) static uint8_t mpu6050Storage[sizeof(MPU6050)];
alignas(MSA311) static uint8_t msa311Storage[sizeof(MSA311)];
alignas(BNO085) static uint8_t bno085Storage[sizeof(BNO085)];
alignas(BNO085) static uint8_t bno085Storage2[sizeof(BNO085)];
alignas(BNO085) static uint8_t bno085Storage3[sizeof(BNO085)];
alignas(BNO085) static uint8_t bno085Storage4[sizeof(BNO085)];
alignas(BNO085) static uint8_t bno085Storage5[sizeof(BNO085)];

// Now we create global handles that we can use anywhere!
ODRIVES1 *odriveS1Handle[NUM_ODRIVES] = {};
// MPU6050 *MPU6050Handle = nullptr;
MSA311 *MSA311Handle = nullptr;
BNO085 *bno085Handle[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};

// Driver construction. Called once from the init thread (general_thread.cpp)
// before any task that uses these handles is created.
void constructDrivers() {
    for (size_t i = 0; i < NUM_ODRIVES; i++) {
        odriveS1Handle[i] = new (&odriveS1Storage[i]) ODRIVES1(&hfdcan1, ODRIVE_NODE_IDS[i]);
    }
	//MSA311Handle = new (&msa311Storage) MSA311(&hi2c1);
	bno085Handle[0] = new (&bno085Storage) BNO085(&hi2c1, GPIOF, GPIO_PIN_3, false);
	bno085Handle[1] = new (&bno085Storage2) BNO085(&hi2c1, GPIOG, GPIO_PIN_12, true);
	bno085Handle[2] = new (&bno085Storage3) BNO085(&hi2c2, GPIOD, GPIO_PIN_14, false);
	bno085Handle[3] = new (&bno085Storage4) BNO085(&hi2c2, GPIOD, GPIO_PIN_15, true);
	bno085Handle[4] = new (&bno085Storage5) BNO085(&hi2c4, GPIOC, GPIO_PIN_6, false);
	// MPU6050Handle = new (&mpu6050Storage) MPU6050(&hi2c1);
}
