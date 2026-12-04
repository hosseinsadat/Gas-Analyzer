#ifndef SCREENSPANVALUEVIEW_HPP
#define SCREENSPANVALUEVIEW_HPP

#include <gui_generated/screenspanvalue_screen/ScreenSpanValueViewBase.hpp>
#include <gui/screenspanvalue_screen/ScreenSpanValuePresenter.hpp>

class ScreenSpanValueView : public ScreenSpanValueViewBase
{
public:
    ScreenSpanValueView();
    virtual ~ScreenSpanValueView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

protected:
    /* One wildcard buffer per row. The generated buffers hold only 10 characters,
     * so each row gets its own, larger buffer. */
    static const uint16_t VALUE_BUF_SIZE = 16;
    touchgfx::Unicode::UnicodeChar co2OfsBuf[VALUE_BUF_SIZE];
    touchgfx::Unicode::UnicodeChar co2SlpBuf[VALUE_BUF_SIZE];
    touchgfx::Unicode::UnicodeChar coOfsBuf[VALUE_BUF_SIZE];
    touchgfx::Unicode::UnicodeChar coSlpBuf[VALUE_BUF_SIZE];
    touchgfx::Unicode::UnicodeChar o2OfsBuf[VALUE_BUF_SIZE];
    touchgfx::Unicode::UnicodeChar o2SlpBuf[VALUE_BUF_SIZE];

    /* Formats a float (TouchGFX Unicode::snprintf cannot print floats), puts it into
     * the row's wildcard and resizes the row so the text is not clipped. */
    void showValue(touchgfx::TextAreaWithOneWildcard& row,
                   touchgfx::Unicode::UnicodeChar* buf,
                   const char* fmt, float value);
};

#endif // SCREENSPANVALUEVIEW_HPP
