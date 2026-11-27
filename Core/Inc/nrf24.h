#ifndef NRF24_H
#define NRF24_H
#include <stdbool.h>
#include <stdint.h>
#include "stm32h7xx_hal.h"

/* NRF24 on SPI3: SCK PC10, MISO PC11, MOSI PC12 (AF6), CSN PD3, CE PA15 */
bool Nrf24_Init(SPI_HandleTypeDef *hspi);
bool Nrf24_IsPresent(void);
/* Sends up to 32 bytes (zero padded to 32, same as receiver's 32 byte read). */
bool Nrf24_Send(const void *data, uint8_t len);
#endif
