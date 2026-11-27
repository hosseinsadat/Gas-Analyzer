#ifndef SD_SPI_H
#define SD_SPI_H
#include "ff.h"
#include "diskio.h"
/* Call these from the USER_* functions in FATFS/Target/user_diskio.c (pdrv 0) */
void SDSPI_GpioInit(void);   /* PG10 = SD_CS output, idle high */
DSTATUS SDSPI_initialize(BYTE pdrv);
DSTATUS SDSPI_status(BYTE pdrv);
DRESULT SDSPI_read(BYTE pdrv, BYTE *buf, DWORD sector, UINT count);
DRESULT SDSPI_write(BYTE pdrv, const BYTE *buf, DWORD sector, UINT count);
DRESULT SDSPI_ioctl(BYTE pdrv, BYTE cmd, void *buf);
#endif
