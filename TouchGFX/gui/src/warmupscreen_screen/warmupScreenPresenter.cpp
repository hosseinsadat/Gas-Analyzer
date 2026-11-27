#include <gui/warmupscreen_screen/warmupScreenView.hpp>
#include <gui/warmupscreen_screen/warmupScreenPresenter.hpp>

warmupScreenPresenter::warmupScreenPresenter(warmupScreenView& v)
    : view(v)
{

}

void warmupScreenPresenter::onGasUpdated(float co_ppm, float o2_percent)
{
    view.onO2Updated(o2_percent);
}

void warmupScreenPresenter::activate()
{

}

void warmupScreenPresenter::deactivate()
{

}
