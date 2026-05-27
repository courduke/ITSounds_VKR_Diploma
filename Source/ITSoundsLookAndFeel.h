#pragma once
#include <JuceHeader.h>

namespace Colors
{
    const juce::Colour bg0     { 0xFF0E0F11 };
    const juce::Colour bg1     { 0xFF161719 };
    const juce::Colour bg2     { 0xFF1E1F22 };
    const juce::Colour bg3     { 0xFF26272B };
    const juce::Colour bg4     { 0xFF2E2F34 };
    const juce::Colour accent  { 0xFFE05B3A };
    const juce::Colour accent2 { 0xFF3AE0A0 };
    const juce::Colour accent3 { 0xFF3A9EE0 };
    const juce::Colour text1   { 0xFFE8E9EB };
    const juce::Colour text2   { 0xFF9A9BA0 };
    const juce::Colour text3   { 0xFF5A5B60 };
    const juce::Colour border  { 0xFF2A2B30 };
}

class ITSoundsLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ITSoundsLookAndFeel();

    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h,
                       bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                       bool isMouseOver, bool isMouseDown) override;

    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& bg,
                               bool isMouseOver, bool isButtonDown) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool isMouseOver, bool isButtonDown) override;

    void drawComboBox(juce::Graphics&, int w, int h, bool isDown,
                      int bx, int by, int bw, int bh, juce::ComboBox&) override;

    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getLabelFont(juce::Label&) override;

    static constexpr const char* APP_FONT_NAME = "Courier New";

private:
    juce::Font monoFont;
};
