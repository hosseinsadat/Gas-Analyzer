#include <gui/warmupscreen_screen/warmupScreenView.hpp>

#ifndef SIMULATOR
#include "stm32h7xx_hal.h"
#endif

warmupScreenView::warmupScreenView()
    : ticks(0), startMs(0), progressO2(0.0f), shownValue(-1)
{
}

uint32_t warmupScreenView::nowMs() const
{
#ifndef SIMULATOR
    return HAL_GetTick();          /* real time, independent of the display frame rate */
#else
    return ticks * 16u;
#endif
}

void warmupScreenView::setupScreen()
{
    warmupScreenViewBase::setupScreen();
    ticks = 0;
    startMs = nowMs();
    progressO2 = 0.0f;
    shownValue = -1;
    updateBar();
}

void warmupScreenView::tearDownScreen()
{
    warmupScreenViewBase::tearDownScreen();
}

void warmupScreenView::updateBar()
{
    /* Time based part: moves steadily to 95 % so the bar is never stuck at 0
     * while the O2 reading is still clamped at 25 %. */
    uint32_t elapsed = nowMs() - startMs;
    float timeP = (float)elapsed * 95.0f / (float)EXPECTED_WARMUP_MS;
    if (timeP > 95.0f) { timeP = 95.0f; }

    float p = (timeP > progressO2) ? timeP : progressO2;
    int v = (int)p;
    if (v != shownValue)
    {
        shownValue = v;
        warmup_progressbar.setValue(v);
        warmup_progressbar.invalidate();
    }
}

void warmupScreenView::onO2Updated(float o2_percent)
{
    /* Before the first O2 sample arrives gSensorData is still 0 - ignore it,
     * otherwise warm-up would end immediately. */
    if (o2_percent < 1.0f)
    {
        return;
    }

    /* O2 part: 0 % at 25.0 O2, 100 % at 24.0 O2 */
    float p = (O2_START_PCT - o2_percent) / (O2_START_PCT - O2_DONE_PCT) * 100.0f;
    if (p < 0.0f)   { p = 0.0f; }
    if (p > 100.0f) { p = 100.0f; }
    if (p > progressO2) { progressO2 = p; }
    updateBar();

    if (o2_percent <= O2_DONE_PCT)
    {
        application().gotomainScreenScreenNoTransition();
    }
}

void warmupScreenView::handleTickEvent()
{
    ticks++;
    if ((ticks % 30u) == 0u)       /* refresh the time part about twice a second */
    {
        updateBar();
    }

    /* Safety net: never get stuck here if O2 never reaches 24 % */
    if ((nowMs() - startMs) >= MAX_WARMUP_MS)
    {
        application().gotomainScreenScreenNoTransition();
    }
}
