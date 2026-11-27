#include <gui/warmupscreen_screen/warmupScreenView.hpp>

warmupScreenView::warmupScreenView()
    : ticks(0), gotValidO2(false), progressO2(0.0f)
{
}

void warmupScreenView::setupScreen()
{
    warmupScreenViewBase::setupScreen();
    ticks = 0;
    gotValidO2 = false;
    progressO2 = 0.0f;
    warmup_progressbar.setValue(0);
    warmup_progressbar.invalidate();
}

void warmupScreenView::tearDownScreen()
{
    warmupScreenViewBase::tearDownScreen();
}

void warmupScreenView::onO2Updated(float o2_percent)
{
    /* Before the first O2 sample arrives gSensorData is still 0 - ignore it,
     * otherwise warm-up would end immediately. */
    if (o2_percent < 1.0f)
    {
        return;
    }
    gotValidO2 = true;

    /* Progress: 0 % at 25.0 O2, 100 % at 24.0 O2 (monotonic) */
    float p = (O2_START_PCT - o2_percent) / (O2_START_PCT - O2_DONE_PCT) * 100.0f;
    if (p < 0.0f)   { p = 0.0f; }
    if (p > 100.0f) { p = 100.0f; }
    if (p > progressO2) { progressO2 = p; }

    warmup_progressbar.setValue((int)progressO2);
    warmup_progressbar.invalidate();

    if (o2_percent <= O2_DONE_PCT)
    {
        application().gotomainScreenScreenNoTransition();
    }
}

void warmupScreenView::handleTickEvent()
{
    /* Safety net: never get stuck here if O2 never reaches 24 % */
    ticks++;
    if (ticks >= MAX_WARMUP_TICKS)
    {
        application().gotomainScreenScreenNoTransition();
    }
}
