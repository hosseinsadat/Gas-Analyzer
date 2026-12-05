#ifndef WARMUPSCREENVIEW_HPP
#define WARMUPSCREENVIEW_HPP

#include <gui_generated/warmupscreen_screen/warmupScreenViewBase.hpp>
#include <gui/warmupscreen_screen/warmupScreenPresenter.hpp>

class warmupScreenView : public warmupScreenViewBase
{
public:
    warmupScreenView();
    virtual ~warmupScreenView() {}
    virtual void setupScreen() override;
    virtual void tearDownScreen() override;
    virtual void handleTickEvent() override;

    /* Called with every new O2 reading while the warm-up screen is shown */
    void onO2Updated(float o2_percent);

protected:
    static constexpr float    O2_START_PCT       = 25.0f;   /* sensor reads 25 % (clamp) at power-on */
    static constexpr float    O2_DONE_PCT        = 24.0f;   /* warm-up finished when O2 <= 24 %      */
    static constexpr uint32_t EXPECTED_WARMUP_MS = 300000u; /* bar reaches 95 % after 5 min even if O2 is still clamped at 25 % */
    static constexpr uint32_t MAX_WARMUP_MS      = 600000u; /* safety: leave the screen after 10 min */

    uint32_t ticks;
    uint32_t startMs;
    float    progressO2;   /* 0..100 from the O2 reading, never goes backwards */
    int      shownValue;   /* last value written to the bar */

    uint32_t nowMs() const;
    void     updateBar();
};

#endif // WARMUPSCREENVIEW_HPP
