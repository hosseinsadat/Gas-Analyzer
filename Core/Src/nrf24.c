#include "nrf24.h"
#include <string.h>

#define NRF_CSN_PORT GPIOD
#define NRF_CSN_PIN  GPIO_PIN_3
#define NRF_CE_PORT  GPIOA
#define NRF_CE_PIN   GPIO_PIN_15

#define R_REGISTER 0x00
#define W_REGISTER 0x20
#define W_TX_PAYLOAD 0xA0
#define FLUSH_TX 0xE1
#define FLUSH_RX 0xE2
#define NOP_CMD 0xFF

#define REG_CONFIG 0x00
#define REG_EN_AA 0x01
#define REG_EN_RXADDR 0x02
#define REG_SETUP_AW 0x03
#define REG_SETUP_RETR 0x04
#define REG_RF_CH 0x05
#define REG_RF_SETUP 0x06
#define REG_STATUS 0x07
#define REG_RX_ADDR_P0 0x0A
#define REG_TX_ADDR 0x10
#define REG_RX_PW_P0 0x11
#define REG_DYNPD 0x1C
#define REG_FEATURE 0x1D

#define ST_TX_DS 0x20
#define ST_MAX_RT 0x10

/* Must match the receiver's address "00001" (first 5 chars, RF24 5-byte width) */
static const uint8_t k_addr[5] = { '0', '0', '0', '0', '1' };

static SPI_HandleTypeDef *s_spi;

static inline void csn(int v) { HAL_GPIO_WritePin(NRF_CSN_PORT, NRF_CSN_PIN, v ? GPIO_PIN_SET : GPIO_PIN_RESET); }
static inline void ce(int v)  { HAL_GPIO_WritePin(NRF_CE_PORT, NRF_CE_PIN, v ? GPIO_PIN_SET : GPIO_PIN_RESET); }

static uint8_t xfer(const uint8_t *tx, uint8_t *rx, uint8_t n)
{
    csn(0);
    HAL_SPI_TransmitReceive(s_spi, (uint8_t *)tx, rx, n, 10);
    csn(1);
    return rx[0];
}

static void wr(uint8_t reg, uint8_t val)
{
    uint8_t tx[2] = { (uint8_t)(W_REGISTER | reg), val }, rx[2];
    xfer(tx, rx, 2);
}

static void wr_buf(uint8_t reg, const uint8_t *buf, uint8_t n)
{
    uint8_t tx[33], rx[33];
    tx[0] = W_REGISTER | reg;
    memcpy(&tx[1], buf, n);
    xfer(tx, rx, n + 1);
}

static uint8_t rd(uint8_t reg)
{
    uint8_t tx[2] = { (uint8_t)(R_REGISTER | reg), NOP_CMD }, rx[2];
    xfer(tx, rx, 2);
    return rx[1];
}

static void cmd(uint8_t c) { uint8_t rx; xfer(&c, &rx, 1); }

bool Nrf24_IsPresent(void)
{
    return rd(REG_SETUP_AW) == 0x03;
}

bool Nrf24_Init(SPI_HandleTypeDef *hspi)
{
    s_spi = hspi;

    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE(); __HAL_RCC_GPIOD_CLK_ENABLE();
    g.Mode = GPIO_MODE_OUTPUT_PP; g.Pull = GPIO_NOPULL; g.Speed = GPIO_SPEED_FREQ_HIGH;
    g.Pin = NRF_CSN_PIN; HAL_GPIO_Init(NRF_CSN_PORT, &g);
    g.Pin = NRF_CE_PIN;  HAL_GPIO_Init(NRF_CE_PORT,  &g);   /* PA15 was SPI3_NSS in CubeMX */
    csn(1); ce(0);
    HAL_Delay(100);                      /* power-on reset time */

    wr(REG_SETUP_AW, 0x03);              /* 5-byte address */
    if (!Nrf24_IsPresent()) return false;

    wr(REG_CONFIG, 0x0C);                /* CRC 16-bit, power down */
    wr(REG_EN_AA, 0x3F);                 /* auto-ack (RF24 default) */
    wr(REG_EN_RXADDR, 0x03);
    wr(REG_SETUP_RETR, 0x5F);            /* 1500us, 15 retries (RF24 default) */
    wr(REG_RF_CH, 76);                   /* RF24 default channel */
    wr(REG_RF_SETUP, 0x06);              /* 1 Mbps, 0 dBm */
    wr(REG_DYNPD, 0x00);
    wr(REG_FEATURE, 0x00);
    wr(REG_RX_PW_P0, 32);
    wr_buf(REG_TX_ADDR, k_addr, 5);
    wr_buf(REG_RX_ADDR_P0, k_addr, 5);   /* needed for auto-ack */
    wr(REG_STATUS, 0x70);
    cmd(FLUSH_TX); cmd(FLUSH_RX);

    wr(REG_CONFIG, 0x0E);                /* PWR_UP, CRC16, PTX */
    HAL_Delay(5);
    return true;
}

bool Nrf24_Send(const void *data, uint8_t len)
{
    uint8_t tx[33] = { W_TX_PAYLOAD }, rx[33];
    if (len > 32) len = 32;
    memcpy(&tx[1], data, len);           /* rest stays 0 */
    xfer(tx, rx, 33);

    ce(1);                               /* >10us pulse starts TX */
    uint32_t t0 = HAL_GetTick();
    uint8_t st;
    do { st = rd(REG_STATUS); }
    while (!(st & (ST_TX_DS | ST_MAX_RT)) && (HAL_GetTick() - t0) < 50);
    ce(0);

    wr(REG_STATUS, ST_TX_DS | ST_MAX_RT);
    if (st & ST_MAX_RT) { cmd(FLUSH_TX); return false; }
    return (st & ST_TX_DS) != 0;
}
