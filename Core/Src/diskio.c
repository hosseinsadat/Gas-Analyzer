/* FatFs low-level glue: single drive 0 = SD card over SPI1 (see sd_spi.c) */
#include "diskio.h"
#include "sd_spi.h"
#include "rtc.h"

extern RTC_HandleTypeDef hrtc;

DSTATUS disk_status(BYTE pdrv)     { return pdrv ? STA_NOINIT : SDSPI_status(pdrv); }
DSTATUS disk_initialize(BYTE pdrv) { return pdrv ? STA_NOINIT : SDSPI_initialize(pdrv); }

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{ return pdrv ? RES_PARERR : SDSPI_read(pdrv, buff, (DWORD)sector, count); }

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{ return pdrv ? RES_PARERR : SDSPI_write(pdrv, buff, (DWORD)sector, count); }

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{ return pdrv ? RES_PARERR : SDSPI_ioctl(pdrv, cmd, buff); }

/* File timestamps from the RTC */
DWORD get_fattime(void)
{
    RTC_TimeTypeDef t; RTC_DateTypeDef d;
    HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN);
    return ((DWORD)(2000 + d.Year - 1980) << 25) | ((DWORD)d.Month << 21) | ((DWORD)d.Date << 16)
         | ((DWORD)t.Hours << 11) | ((DWORD)t.Minutes << 5) | ((DWORD)t.Seconds >> 1);
}
