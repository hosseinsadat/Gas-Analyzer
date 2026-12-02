/* Minimal SD-card-over-SPI disk driver (SDSC/SDHC) for FatFs. SPI1, CS = PG10. */
#include "sd_spi.h"
#include "spi.h"          /* hspi1 */

#define SD_CS_PORT GPIOG
#define SD_CS_PIN  GPIO_PIN_10
#define SD_SPI     (&hspi1)

static volatile DSTATUS s_stat = STA_NOINIT;
static uint8_t s_hc;                          /* 1 = block addressing (SDHC/SDXC) */
static const uint8_t k_ff[512] = { [0 ... 511] = 0xFF };

static inline void cs(int v) { HAL_GPIO_WritePin(SD_CS_PORT, SD_CS_PIN, v ? GPIO_PIN_SET : GPIO_PIN_RESET); }

static uint8_t xb(uint8_t b) { uint8_t r = 0xFF; HAL_SPI_TransmitReceive(SD_SPI, &b, &r, 1, 50); return r; }

static int wait_ready(uint32_t ms)
{
    uint32_t t0 = HAL_GetTick();
    while (xb(0xFF) != 0xFF) if (HAL_GetTick() - t0 > ms) return 0;
    return 1;
}

static void deselect(void) { cs(1); xb(0xFF); }
static int  select_card(void) { cs(0); xb(0xFF); if (wait_ready(500)) return 1; deselect(); return 0; }

static uint8_t cmd(uint8_t c, uint32_t arg)
{
    uint8_t r, n = 10;
    if (c & 0x80) { c &= 0x7F; r = cmd(55, 0); if (r > 1) return r; }   /* ACMDx */
    if (c != 12) { deselect(); if (!select_card()) return 0xFF; }
    xb(0x40 | c); xb(arg >> 24); xb(arg >> 16); xb(arg >> 8); xb(arg);
    xb(c == 0 ? 0x95 : (c == 8 ? 0x87 : 0x01));
    do r = xb(0xFF); while ((r & 0x80) && --n);
    return r;
}

void SDSPI_GpioInit(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOG_CLK_ENABLE();
    HAL_GPIO_WritePin(SD_CS_PORT, SD_CS_PIN, GPIO_PIN_SET);
    g.Pin = SD_CS_PIN; g.Mode = GPIO_MODE_OUTPUT_PP; g.Pull = GPIO_NOPULL; g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SD_CS_PORT, &g);
}

DSTATUS SDSPI_status(BYTE pdrv) { (void)pdrv; return s_stat; }

DSTATUS SDSPI_initialize(BYTE pdrv)
{
    (void)pdrv;
    uint8_t ocr[4], r;
    uint32_t t0;

    s_hc = 0;
    s_stat = STA_NOINIT;                                    /* re-init must start from "not ready" */
    cs(1);
    for (int i = 0; i < 10; i++) xb(0xFF);                 /* 80 clocks, CS high */

    if (cmd(0, 0) == 1) {
        if (cmd(8, 0x1AA) == 1) {                          /* SD v2 */
            for (int i = 0; i < 4; i++) ocr[i] = xb(0xFF);
            if (ocr[2] == 0x01 && ocr[3] == 0xAA) {
                t0 = HAL_GetTick();
                while ((r = cmd(0x80 | 41, 1UL << 30)) != 0 && HAL_GetTick() - t0 < 1000) {}
                if (r == 0 && cmd(58, 0) == 0) {
                    for (int i = 0; i < 4; i++) ocr[i] = xb(0xFF);
                    s_hc = (ocr[0] & 0x40) ? 1 : 0;
                    s_stat &= ~STA_NOINIT;
                }
            }
        } else {                                           /* SD v1 */
            t0 = HAL_GetTick();
            while ((r = cmd(0x80 | 41, 0)) != 0 && HAL_GetTick() - t0 < 1000) {}
            if (r == 0 && cmd(16, 512) == 0) s_stat &= ~STA_NOINIT;
        }
    }
    deselect();
    if (s_stat & STA_NOINIT) s_stat = STA_NOINIT;
    return s_stat;
}

static int rx_block(uint8_t *buf)
{
    uint8_t tok; uint32_t t0 = HAL_GetTick();
    do tok = xb(0xFF); while (tok == 0xFF && HAL_GetTick() - t0 < 200);
    if (tok != 0xFE) return 0;
    if (HAL_SPI_TransmitReceive(SD_SPI, (uint8_t *)k_ff, buf, 512, 200) != HAL_OK) return 0;
    xb(0xFF); xb(0xFF);                                    /* CRC */
    return 1;
}

DRESULT SDSPI_read(BYTE pdrv, BYTE *buf, DWORD sector, UINT count)
{
    (void)pdrv;
    if (s_stat & STA_NOINIT) return RES_NOTRDY;
    if (!s_hc) sector *= 512;
    while (count--) {
        if (cmd(17, sector) != 0 || !rx_block(buf)) { deselect(); return RES_ERROR; }
        buf += 512; sector += s_hc ? 1 : 512;
    }
    deselect();
    return RES_OK;
}

DRESULT SDSPI_write(BYTE pdrv, const BYTE *buf, DWORD sector, UINT count)
{
    (void)pdrv;
    if (s_stat & STA_NOINIT) return RES_NOTRDY;
    if (!s_hc) sector *= 512;
    while (count--) {
        if (cmd(24, sector) != 0) { deselect(); return RES_ERROR; }
        xb(0xFF); xb(0xFE);
        if (HAL_SPI_Transmit(SD_SPI, (uint8_t *)buf, 512, 200) != HAL_OK) { deselect(); return RES_ERROR; }
        xb(0xFF); xb(0xFF);
        if ((xb(0xFF) & 0x1F) != 0x05) { deselect(); return RES_ERROR; }
        if (!wait_ready(500)) { deselect(); return RES_ERROR; }
        buf += 512; sector += s_hc ? 1 : 512;
    }
    deselect();
    return RES_OK;
}

DRESULT SDSPI_ioctl(BYTE pdrv, BYTE c, void *buf)
{
    (void)pdrv;
    if (s_stat & STA_NOINIT) return RES_NOTRDY;
    switch (c) {
    case CTRL_SYNC:        { int ok = select_card(); deselect(); return ok ? RES_OK : RES_ERROR; }
    case GET_SECTOR_SIZE:  *(WORD *)buf = 512; return RES_OK;
    case GET_BLOCK_SIZE:   *(DWORD *)buf = 1;  return RES_OK;
    default:               return RES_PARERR;  /* GET_SECTOR_COUNT only needed by f_mkfs: format the card on a PC (FAT32) */
    }
}
