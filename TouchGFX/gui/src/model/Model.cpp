#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>

#ifndef SIMULATOR
#include <cstdio>
#include <cstring>
#include "sensor_data.h"
#include "stm32h7xx_hal.h"
#include "ee_test.h"

extern "C" {
#include "gas_sensor.h"
#include "slope_offset_calib.h"
#include "k33_sensor.h"
}

extern RTC_HandleTypeDef hrtc;
extern RTC_TimeTypeDef RTC_Time;
extern RTC_DateTypeDef RTC_Date;
#endif

Model::Model()
    : modelListener(0)
#ifndef SIMULATOR
    , lastCoPpm(0.0f)
    , lastO2Percent(0.0f)
    , lastCO2ppm(0.0f)
    , lastProbTemp(0.0f)
#endif
{
}

void Model::calibrateCOZero()
{
#ifndef SIMULATOR
    osMutexAcquire(sensorDataMutexHandle, osWaitForever);
    int16_t raw = gSensorData.rawCO;
    osMutexRelease(sensorDataMutexHandle);

    g_CalibData.co.raw_zero = (float)raw;
    g_CalibData.co.ref_zero = 0.0f;
    Calib_CalculateSlopeOffset(&g_CalibData.co);
    Calib_SaveToEEPROM(&g_CalibData);
#endif
}

#ifndef SIMULATOR
/* A span result is believable only if its slope stays within 4x of the factory slope
 * (same sign). Otherwise the span gas was not applied and the display would be junk. */
static bool spanSlopeSane(float slope, float factorySlope)
{
    float r = slope / factorySlope;
    return (r >= 0.25f && r <= 4.0f);   /* false for NaN / Inf as well */
}
#endif

bool Model::calibrateCOSpan(float target_ppm)
{
#ifndef SIMULATOR
    osMutexAcquire(sensorDataMutexHandle, osWaitForever);
    int16_t raw = gSensorData.rawCO;
    osMutexRelease(sensorDataMutexHandle);

    SensorCalibParams_t trial = g_CalibData.co;
    trial.raw_span = (float)raw;
    trial.ref_span = target_ppm;
    Calib_CalculateSlopeOffset(&trial);

    EEPROM_CalibData_t factory;
    Calib_ResetCO(&factory);
    if (!spanSlopeSane(trial.slope, factory.co.slope))
    {
        return false;
    }

    g_CalibData.co = trial;
    Calib_SaveToEEPROM(&g_CalibData);
    return true;
#else
    return true;
#endif
}

void Model::calibrateO2Zero()
{
#ifndef SIMULATOR
    osMutexAcquire(sensorDataMutexHandle, osWaitForever);
    int16_t raw = gSensorData.rawO2;
    osMutexRelease(sensorDataMutexHandle);

    g_CalibData.o2.raw_zero = (float)raw;
    g_CalibData.o2.ref_zero = 0.0f;
    Calib_CalculateSlopeOffset(&g_CalibData.o2);
    Calib_SaveToEEPROM(&g_CalibData);
#endif
}

bool Model::calibrateO2Span(float target_pct)
{
#ifndef SIMULATOR
    osMutexAcquire(sensorDataMutexHandle, osWaitForever);
    int16_t raw = gSensorData.rawO2;
    osMutexRelease(sensorDataMutexHandle);

    SensorCalibParams_t trial = g_CalibData.o2;
    trial.raw_span = (float)raw;
    trial.ref_span = target_pct;
    Calib_CalculateSlopeOffset(&trial);

    EEPROM_CalibData_t factory;
    Calib_ResetO2(&factory);
    if (!spanSlopeSane(trial.slope, factory.o2.slope))
    {
        return false;
    }

    g_CalibData.o2 = trial;
    Calib_SaveToEEPROM(&g_CalibData);
    return true;
#else
    return true;
#endif
}

void Model::calibrateCO2Zero()
{
#ifndef SIMULATOR
    osMutexAcquire(sensorDataMutexHandle, osWaitForever);
    uint16_t raw = gSensorData.rawCO2;
    osMutexRelease(sensorDataMutexHandle);

    g_CalibData.co2.raw_zero = (float)raw / 1000.0f;
    g_CalibData.co2.ref_zero = 0.0f;
    Calib_CalculateSlopeOffset(&g_CalibData.co2);
    Calib_SaveToEEPROM(&g_CalibData);
#endif
}

bool Model::calibrateCO2Span(float target_pct)
{
#ifndef SIMULATOR
    osMutexAcquire(sensorDataMutexHandle, osWaitForever);
    uint16_t raw = gSensorData.rawCO2;
    osMutexRelease(sensorDataMutexHandle);

    /* Reject garbage raw values (wrapped negative / above 30% full scale / ~0). */
    if (raw < 100u || raw > 30000u)
    {
        return false;
    }

    /* Work on a copy so a bad span never touches the live calibration. */
    SensorCalibParams_t trial = g_CalibData.co2;
    trial.raw_span = (float)raw / 1000.0f;
    trial.ref_span = target_pct;
    Calib_CalculateSlopeOffset(&trial);

    /* The K33 already reports physical %CO2; software span is only a small trim.
     * A slope far from 1.0 means the span gas was not really applied (e.g. air or
     * N2 on the sensor) and would pin the display at 30% -> refuse to save it. */
    if (!(trial.slope >= 0.5f && trial.slope <= 2.0f) ||
        !(trial.offset > -3.0f && trial.offset < 3.0f))
    {
        return false;
    }

    g_CalibData.co2 = trial;
    Calib_SaveToEEPROM(&g_CalibData);
    return true;
#else
    return true;
#endif
}

bool Model::calibrateK33ZeroAir()
{
#ifndef SIMULATOR
    return calibrateZeroAir();
#else
    return true;
#endif
}

bool Model::calibrateK33ZeroN2()
{
#ifndef SIMULATOR
    return calibrateZeroN2();
#else
    return true;
#endif
}

void Model::resetCOCal()
{
#ifndef SIMULATOR
    Calib_ResetCO(&g_CalibData);
    Calib_SaveToEEPROM(&g_CalibData);
#endif
}

void Model::resetO2Cal()
{
#ifndef SIMULATOR
    Calib_ResetO2(&g_CalibData);
    Calib_SaveToEEPROM(&g_CalibData);
#endif
}

void Model::resetCO2Cal()
{
#ifndef SIMULATOR
    Calib_ResetCO2(&g_CalibData);
    Calib_SaveToEEPROM(&g_CalibData);
#endif
}

void Model::tick()
{
    if (!modelListener)
    {
        return;
    }

#ifndef SIMULATOR
    HAL_RTC_GetTime(&hrtc, &RTC_Time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &RTC_Date, RTC_FORMAT_BIN);

    modelListener->updateTime(RTC_Time.Hours, RTC_Time.Minutes, RTC_Time.Seconds);

    osMutexAcquire(sensorDataMutexHandle, osWaitForever);

    float temp = gSensorData.temperature;
    float hum = gSensorData.humidity;
    int16_t raw_co = gSensorData.rawCO;
    int16_t raw_o2 = gSensorData.rawO2;
    float cal_co = gSensorData.co_ppm;
    float cal_o2 = gSensorData.o2_percent;
    uint16_t raw_co2 = gSensorData.rawCO2;
    float cal_co2 = gSensorData.co2_p;
    float probe = gSensorData.probe_temp;

    osMutexRelease(sensorDataMutexHandle);

    modelListener->onSht22Updated(temp, hum);
    modelListener->onGasUpdated(cal_co, cal_o2);
    modelListener->onCO2Updated(cal_co2 * 10000.0f);

    if (probe != lastProbTemp)
    {
        lastProbTemp = probe;
        modelListener->onProbeUpdated(probe);
    }

    modelListener->onCOCalDataUpdated(raw_co, cal_co);
    modelListener->onO2CalDataUpdated(raw_o2, cal_o2);
    modelListener->onCO2CalDataUpdated(raw_co2, cal_co2);
#else
    modelListener->updateTime(12, 34, 56);
    modelListener->onSht22Updated(25.0f, 45.0f);
    modelListener->onGasUpdated(18.0f, 20.9f);
    modelListener->onCO2Updated(650.0f);
    modelListener->onProbeUpdated(26.5f);
    modelListener->onCOCalDataUpdated(500, 18.0f);
    modelListener->onO2CalDataUpdated(10190, 20.9f);
    modelListener->onCO2CalDataUpdated(1000, 10.0f);
#endif
}

bool Model::getEEPROMStatus()
{
#ifndef SIMULATOR
    return EEPROM_OK;
#else
    return true;
#endif
}

float Model::getCO2Offset()
{
#ifndef SIMULATOR
    return g_CalibData.co2.offset;
#else
    return 0.0f;
#endif
}

float Model::getCO2Slope()
{
#ifndef SIMULATOR
    return g_CalibData.co2.slope;
#else
    return 1.0f;
#endif
}

float Model::getCOOffset()
{
#ifndef SIMULATOR
    return g_CalibData.co.offset;
#else
    return 0.0f;
#endif
}

float Model::getCOSlope()
{
#ifndef SIMULATOR
    return g_CalibData.co.slope;
#else
    return 1.0f;
#endif
}

float Model::getO2Offset()
{
#ifndef SIMULATOR
    return g_CalibData.o2.offset;
#else
    return 0.0f;
#endif
}

float Model::getO2Slope()
{
#ifndef SIMULATOR
    return g_CalibData.o2.slope;
#else
    return 1.0f;
#endif
}

/* Restores factory calibration in RAM and EEPROM.
 * Returns true only when the EEPROM copy was written AND read back identical. */
bool Model::resetFactoryCalib()
{
#ifndef SIMULATOR
    Calib_ResetDefaults(&g_CalibData);
    bool saved = Calib_SaveToEEPROM(&g_CalibData);

    bool verified = false;
    if (saved)
    {
        EEPROM_CalibData_t check;
        memset(&check, 0, sizeof(check));
        verified = Calib_LoadFromEEPROM(&check) &&
                   (memcmp(&check, &g_CalibData, sizeof(check)) == 0);
    }

    printf("[CAL] factory reset: saved=%d verified=%d | CO slope=%f ofs=%f | O2 slope=%f ofs=%f | CO2 slope=%f ofs=%f\r\n",
           (int)saved, (int)verified,
           g_CalibData.co.slope,  g_CalibData.co.offset,
           g_CalibData.o2.slope,  g_CalibData.o2.offset,
           g_CalibData.co2.slope, g_CalibData.co2.offset);
    return verified;
#else
    return true;
#endif
}
