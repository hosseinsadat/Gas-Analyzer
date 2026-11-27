#ifndef SD_LOGGER_H
#define SD_LOGGER_H
#include <stdbool.h>
#include <stdint.h>

/* SD on SPI1: SCK PB3, MISO PG9, MOSI PD7 (AF5), CS PG10 (GPIO output) */
bool SdLogger_Start(void);                 /* mount + create LOG_xxxx.TXT */
bool SdLogger_WriteLine(const char *line); /* append + sync */
void SdLogger_Stop(void);                  /* close + unmount */
#endif
