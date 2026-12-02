#include "sd_logger.h"
#include "ff.h"
#include <stdio.h>
#include <string.h>

static FATFS s_fs;
static FIL   s_file;
static bool  s_open;

bool SdLogger_Start(void)
{
    char name[16];
    FILINFO fno;

    if (s_open) return true;
    if (f_mount(&s_fs, "", 1) != FR_OK) return false;

    /* first free name: LOG_0001.TXT, LOG_0002.TXT ... (8.3, no LFN needed) */
    uint16_t i = 1;
    do { snprintf(name, sizeof name, "LOG_%04u.TXT", i++); }
    while (f_stat(name, &fno) == FR_OK && i < 9999);

    if (f_open(&s_file, name, FA_CREATE_NEW | FA_WRITE) != FR_OK) {
        f_mount(NULL, "", 0);
        return false;
    }
    s_open = true;
    return SdLogger_WriteLine("datetime,CO2_pct,O2_pct,CO_ppm,Temp_C,Hum_pct\r\n");
}

bool SdLogger_WriteLine(const char *line)
{
    UINT bw;
    if (!s_open) return false;
    if (f_write(&s_file, line, strlen(line), &bw) != FR_OK || bw != strlen(line)) return false;
    return f_sync(&s_file) == FR_OK;   /* safe against card removal / power loss */
}

void SdLogger_Stop(void)
{
    if (!s_open) return;
    f_close(&s_file);
    f_mount(NULL, "", 0);
    s_open = false;
}
