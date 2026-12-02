#include "data_service.h"
#include "nrf24.h"
#include "sd_logger.h"
#include "sd_spi.h"
#include "sensor_data.h"
#include "rtc.h"
#include <stdio.h>

extern bool Logger_State;   /* defined in main.c, set by mainScreenView::startLogger()     */
extern bool NRF_State;      /* defined in main.c, set by mainScreenView::start_Transmitte() */
extern RTC_HandleTypeDef hrtc;

static SPI_HandleTypeDef *s_hspiNrf;
static bool s_sdOn, s_nrfOn, s_nrfReady;

void DataService_Init(SPI_HandleTypeDef *h) { s_hspiNrf = h; SDSPI_GpioInit(); }

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

void DataService_Process(void)
{
    float co2, o2, co, temp, hum;
    RTC_TimeTypeDef t; RTC_DateTypeDef d;

    if (osMutexAcquire(sensorDataMutexHandle, 50U) != osOK) return;
    co2 = gSensorData.co2_p;          /* volume %  (co2_ppm is uint16 and overflows above 6.5%) */
    o2  = gSensorData.o2_percent;
    co  = gSensorData.co_ppm;
    temp = gSensorData.temperature;
    hum  = gSensorData.humidity;
    osMutexRelease(sensorDataMutexHandle);

    /* ------------------------- SD logger ------------------------- */
    if (Logger_State && !s_sdOn) {
        s_sdOn = SdLogger_Start();
        if (!s_sdOn) Logger_State = false;            /* card missing / mount failed */
    } else if (!Logger_State && s_sdOn) {
        SdLogger_Stop(); s_sdOn = false;
    }
    if (s_sdOn) {
        char line[110];
        HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN);
        HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN);   /* must follow GetTime */
        snprintf(line, sizeof line, "20%02u-%02u-%02u %02u:%02u:%02u,%.2f,%.2f,%.1f,%.1f,%.1f\r\n",
                 d.Year, d.Month, d.Date, t.Hours, t.Minutes, t.Seconds,
                 co2, o2, co, temp, hum);
        if (!SdLogger_WriteLine(line)) { SdLogger_Stop(); s_sdOn = false; Logger_State = false; }
    }

    /* ------------------------- NRF24 TX -------------------------- */
    if (NRF_State && !s_nrfOn) {
        if (!s_nrfReady) s_nrfReady = Nrf24_Init(s_hspiNrf);
        s_nrfOn = s_nrfReady;
        if (!s_nrfReady) NRF_State = false;           /* module not answering */
    } else if (!NRF_State && s_nrfOn) {
        s_nrfOn = false;
    }
    if (s_nrfOn) {
        char pl[32] = {0};   /* zero padded: radio always sends 32 bytes */
        /* Receiver format "SSSCOO%4dT%2dH%2dF": CO2 is sent as percent x100 (0..3000) */
        int c = clampi((int)(co2 * 100.0f + 0.5f), 0, 9999);
        int T = clampi((int)(temp + 0.5f), 0, 99);
        int H = clampi((int)(hum + 0.5f), 0, 99);
        snprintf(pl, sizeof pl, "SSSCOO%04dT%02dH%02dF", c, T, H);
        Nrf24_Send(pl, 32);                           /* false = no ack; keeps retrying next second */
    }
}
