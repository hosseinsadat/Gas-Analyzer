#include <gui/screenspanvalue_screen/ScreenSpanValueView.hpp>
#include <cstdio>

ScreenSpanValueView::ScreenSpanValueView()
{
}

void ScreenSpanValueView::showValue(touchgfx::TextAreaWithOneWildcard& row,
                                    touchgfx::Unicode::UnicodeChar* buf,
                                    const char* fmt, float value)
{
    char tmp[24];
    snprintf(tmp, sizeof(tmp), fmt, (double)value);
    touchgfx::Unicode::fromUTF8((const uint8_t*)tmp, buf, VALUE_BUF_SIZE);

    row.setWildcard(buf);
    row.resizeToCurrentText();   /* the box was sized for "0000" - without this the number is cut off */
    row.setVisible(true);
    row.invalidate();
}

void ScreenSpanValueView::setupScreen()
{
    ScreenSpanValueViewBase::setupScreen();

    /* Active calibration parameters, read through the presenter from the model */
    showValue(txtCO2_offset, co2OfsBuf, "%+.3f", presenter->getCO2Offset());
    showValue(txtCO2_slope,  co2SlpBuf, "%.4f",  presenter->getCO2Slope());
    showValue(txtCO_offset,  coOfsBuf,  "%+.3f", presenter->getCOOffset());
    showValue(txtCO_slope,   coSlpBuf,  "%.4f",  presenter->getCOSlope());
    showValue(txtO2_offset,  o2OfsBuf,  "%+.3f", presenter->getO2Offset());
    showValue(txtO2_slope,   o2SlpBuf,  "%.4f",  presenter->getO2Slope());
}

void ScreenSpanValueView::tearDownScreen()
{
    ScreenSpanValueViewBase::tearDownScreen();
}
