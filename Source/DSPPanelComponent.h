#pragma once
#include <JuceHeader.h>
#include "ITSoundsLookAndFeel.h"
#include "TrackManager.h"

class DSPPanelComponent : public juce::Component,
                           public juce::ChangeListener,
                           public juce::Timer
{
public:
    explicit DSPPanelComponent(TrackManager& tm);
    ~DSPPanelComponent() override;

    void paint            (juce::Graphics&) override;
    void resized          ()                override;
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void timerCallback() override { repaint(); }

    // Скролл колёсиком — пробрасываем из contentArea
    void mouseWheelMove(const juce::MouseEvent&,
                        const juce::MouseWheelDetails&) override;

    void setSelectedTrack(int idx);
    int  getSelectedTrack() const { return selectedTrack; }

    static const int PANEL_W = 280;

private:
    TrackManager& trackManager;
    int           selectedTrack = -1;

    juce::Component contentArea;

    int scrollY       = 0;
    int totalContentH = 0;

    struct EffectSection
    {
        int effectIdx = 0;
        AudioEffect::Type type;

        std::unique_ptr<juce::TextButton> btnBypass, btnRemove;

        struct BandUI {
            std::unique_ptr<juce::Slider>     slGain, slQ;
            std::unique_ptr<juce::Label>      lblFreq, lblGainVal;
            std::unique_ptr<juce::TextButton> btnType, btnEnable;
        };
        std::array<BandUI, BiquadEQ::NUM_BANDS> bands;

        std::unique_ptr<juce::Slider> slDecay, slPredelay, slWidth, slMix, slDamping;
        std::unique_ptr<juce::Label>  lblDecay, lblPredelay, lblWidth, lblMix, lblDamping;

        std::unique_ptr<juce::Slider> slOptInput, slOptPeak;
        std::unique_ptr<juce::Label>  lblOptInput, lblOptPeak;

        std::unique_ptr<juce::Slider>     slVcaThresh, slVcaRatio, slVcaAtk, slVcaRel, slVcaMakeup;
        std::unique_ptr<juce::Label>      lblVcaThresh, lblVcaRatio, lblVcaAtk, lblVcaRel, lblVcaMakeup;
        std::unique_ptr<juce::TextButton> btnVcaMode;
        std::unique_ptr<juce::ComboBox>   cmbPreset;
    };

    std::vector<std::unique_ptr<EffectSection>> sections;
    std::unique_ptr<juce::TextButton> btnAddEffect;

    void rebuildUI();
    void buildSection      (EffectSection&, AudioEffect*);
    void buildEQSection    (EffectSection&, EQAudioEffect*);
    void buildReverbSection(EffectSection&, ReverbAudioEffect*);
    void buildOptSection   (EffectSection&, OpticalCompAudioEffect*);
    void buildVCASection   (EffectSection&, VCACompAudioEffect*);
    void removeAllSectionChildren(EffectSection&);

    void markCustomPreset  (int si);
    void autoEnableEQBand  (int si, int bi, EQAudioEffect* eq);
    void applyReverbPreset (int si, int presetIdx);
    void applyEQPreset     (int si, int presetIdx);
    void applyVCAPreset    (int si, int presetIdx);
    void applyOptPreset    (int si, int presetIdx);

    void layoutAll();
    int  layoutSection(EffectSection&, AudioEffect*, int y);
    int  layoutEQ     (EffectSection&, int y);
    int  layoutReverb (EffectSection&, int y);
    int  layoutComp   (EffectSection&, int numRows, int y);

    void  drawEQCurve       (juce::Graphics&, EQAudioEffect*, juce::Rectangle<int>);
    void  drawSpectrumBehind(juce::Graphics&, SpectrumAnalyzer&, juce::Rectangle<int>);
    void  drawGRMeter       (juce::Graphics&, float grDB, juce::Rectangle<int>);
    float calcMagDB         (BiquadEQ&, double freqHz);

    static juce::String eqTypeName(EQBand::Type);
    static EQBand::Type eqNextType(EQBand::Type);
    static juce::Colour bandColor(int i);

    static const int HEADER_H = 30;
    static const int SEC_HDR  = 24;
    static const int PRESET_H = 24;
    static const int EQ_CURVE = 65;
    static const int GR_H     = 14;
    static const int PAD      = 6;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DSPPanelComponent)
};
