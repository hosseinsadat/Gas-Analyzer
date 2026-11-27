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
    static constexpr float    O2_START_PCT   = 25.0f; /* sensor reads 25 % (clamp) at power-on */
    static constexpr float    O2_DONE_PCT    = 24.0f; /* warm-up finished when O2 <= 24 %      */
    static constexpr uint32_t MAX_WARMUP_TICKS = 60u * 180u; /* safety: 180 s at 60 fps       */

    uint32_t ticks;
    bool     gotValidO2;   /* a real (non-zero) O2 reading has been received */
    float    progressO2;   /* 0..100, never goes backwards */
};

#endif // WARMUPSCREENVIEW_HPP
