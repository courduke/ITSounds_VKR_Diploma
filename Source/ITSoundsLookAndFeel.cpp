#include "ITSoundsLookAndFeel.h"

ITSoundsLookAndFeel::ITSoundsLookAndFeel()
    : monoFont(juce::Font(juce::FontOptions(APP_FONT_NAME, 13.0f, juce::Font::plain)))
{

    setColour(juce::ResizableWindow::backgroundColourId, Colors::bg0);
    setColour(juce::DocumentWindow::backgroundColourId, Colors::bg0);

    setColour(juce::TextButton::buttonColourId, Colors::bg3);
    setColour(juce::TextButton::buttonOnColourId, Colors::accent2);
    setColour(juce::TextButton::textColourOffId, Colors::text1);
    setColour(juce::TextButton::textColourOnId, Colors::bg0);

    setColour(juce::Slider::backgroundColourId, Colors::bg3);
    setColour(juce::Slider::thumbColourId, Colors::text2);
    setColour(juce::Slider::trackColourId, Colors::accent2);

    setColour(juce::Label::textColourId, Colors::text1);
    setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);

    setColour(juce::ComboBox::backgroundColourId, Colors::bg3);
    setColour(juce::ComboBox::textColourId, Colors::text1);
    setColour(juce::ComboBox::outlineColourId, Colors::border);
    setColour(juce::ComboBox::arrowColourId, Colors::text2);

    setColour(juce::PopupMenu::backgroundColourId, Colors::bg2);
    setColour(juce::PopupMenu::textColourId, Colors::text1);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colors::bg4);
    setColour(juce::PopupMenu::highlightedTextColourId, Colors::text1);

    setColour(juce::ScrollBar::backgroundColourId, Colors::bg2);
    setColour(juce::ScrollBar::thumbColourId, Colors::bg4);
}

void ITSoundsLookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&,
    int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize,
    bool isMouseOver, bool /*isMouseDown*/)
{
    g.fillAll(Colors::bg1);
    auto thumbRect = vertical
        ? juce::Rectangle<int>(x + 2, y + thumbStart, w - 4, thumbSize)
        : juce::Rectangle<int>(x + thumbStart, y + 2, thumbSize, h - 4);
    g.setColour(isMouseOver ? Colors::bg4 : Colors::bg3);
    g.fillRoundedRectangle(thumbRect.toFloat(), 3.0f);
}

void ITSoundsLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
    juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style == juce::Slider::LinearHorizontal || style == juce::Slider::LinearBar)
    {
        auto trackY = y + height / 2;
        g.setColour(Colors::bg3);
        g.fillRoundedRectangle((float)x, (float)trackY - 2, (float)width, 4.0f, 2.0f);
        g.setColour(Colors::accent2.withAlpha(0.6f));
        g.fillRoundedRectangle((float)x, (float)trackY - 2, sliderPos - x, 4.0f, 2.0f);
        g.setColour(Colors::text2);
        g.fillEllipse(sliderPos - 5, (float)trackY - 5, 10.0f, 10.0f);
    }
    else
    {
        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos,
            0.0f, 0.0f, style, slider);
    }
}

void ITSoundsLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& btn,
    const juce::Colour& bg, bool isMouseOver, bool isButtonDown)
{
    auto bounds = btn.getLocalBounds().toFloat().reduced(0.5f);

    auto baseCol = btn.findColour(btn.getToggleState()
        ? juce::TextButton::buttonOnColourId
        : juce::TextButton::buttonColourId);
    if (isButtonDown) baseCol = baseCol.brighter(0.15f);
    else if (isMouseOver) baseCol = baseCol.brighter(0.08f);

    g.setColour(baseCol);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(Colors::border);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
}


void ITSoundsLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& btn,
    bool /*isMouseOver*/, bool /*isButtonDown*/)
{
    if (btn.getButtonText() == "||")
    {
        auto b = btn.getLocalBounds();
        int barW = 3;
        int barH = 9;
        int cx = b.getCentreX();
        int cy = b.getCentreY();
        g.setColour(juce::Colours::black);
        g.fillRect(cx - 5, cy - barH / 2, barW, barH);
        g.fillRect(cx + 2, cy - barH / 2, barW, barH);
        return;
    }


    const int h = btn.getHeight();
    const float fontSize = h >= 38 ? 14.0f
                         : h >= 30 ? 13.0f
                         : h >= 18 ? 11.0f
                         :            9.0f;

    g.setFont(monoFont.withHeight(fontSize));
    g.setColour(btn.findColour(btn.getToggleState()
        ? juce::TextButton::textColourOnId
        : juce::TextButton::textColourOffId));
    g.drawFittedText(btn.getButtonText(), btn.getLocalBounds(),
        juce::Justification::centred, 1);
}



void ITSoundsLookAndFeel::drawComboBox(juce::Graphics& g, int w, int h, bool,
    int bx, int by, int bw, int bh, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<int>(0, 0, w, h).toFloat();
    g.setColour(Colors::bg3);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(Colors::border);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);
    auto arrowZone = juce::Rectangle<int>(w - 20, 0, 20, h).toFloat();
    juce::Path arrow;
    arrow.addTriangle(arrowZone.getCentreX() - 4, arrowZone.getCentreY() - 2,
        arrowZone.getCentreX() + 4, arrowZone.getCentreY() - 2,
        arrowZone.getCentreX(), arrowZone.getCentreY() + 3);
    g.setColour(Colors::text2);
    g.fillPath(arrow);
}

juce::Font ITSoundsLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return monoFont.withHeight(12.0f);
}

juce::Font ITSoundsLookAndFeel::getLabelFont(juce::Label& label)
{
    auto f = label.getFont();
    if (f.getHeight() > 12.0f)
        return f;
    return monoFont.withHeight(12.0f);
}
