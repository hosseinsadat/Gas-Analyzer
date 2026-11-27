#ifndef DATA_SERVICE_H
#define DATA_SERVICE_H
#include <stdbool.h>
#include "stm32h7xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Call once at the start of StartCommTask_NRF_SD (hspi3 = NRF24 bus). */
void DataService_Init(SPI_HandleTypeDef *hspiNrf);

/* Call every 1000 ms from StartCommTask_NRF_SD. It watches the existing
 * Logger_State / NRF_State flags (set by your TouchGFX toggles in
 * mainScreenView.cpp), starts/stops SD logging and NRF sending, and
 * reads gSensorData under sensorDataMutexHandle. */
void DataService_Process(void);

#ifdef __cplusplus
}
#endif
#endif
