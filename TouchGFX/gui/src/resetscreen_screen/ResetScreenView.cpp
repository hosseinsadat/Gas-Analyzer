#include <gui/resetscreen_screen/ResetScreenView.hpp>
#include <touchgfx/Color.hpp>


ResetScreenView::ResetScreenView()
{
}

void ResetScreenView::setupScreen()
{
    ResetScreenViewBase::setupScreen();
    /* normal (white) question text */
    textArea1.setColor(touchgfx::Color::getColorFromRGB(255, 250, 250));
    textArea1.invalidate();
}

void ResetScreenView::tearDownScreen()
{
    ResetScreenViewBase::tearDownScreen();
}

void ResetScreenView::resetFactory()
{
    // Reset to factory values and verify the EEPROM copy by reading it back
    bool ok = presenter->triggerFactoryReset();

    if (ok)
    {
        // Saved and verified: show the restored default values
        application().gotoScreenSpanValueScreenNoTransition();
    }
    else
    {
        // RAM was reset but the EEPROM write/verify failed: stay here and turn the text red
        textArea1.setColor(touchgfx::Color::getColorFromRGB(255, 0, 0));
        textArea1.invalidate();
    }
}
