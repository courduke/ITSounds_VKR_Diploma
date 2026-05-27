#pragma once
#include <JuceHeader.h>
#include "ITSoundsLookAndFeel.h"
#include "TrackManager.h"

class TrackHeaderComponent : public juce::Component,
                              public juce::ChangeListener
{
public:
    explicit TrackHeaderComponent(TrackManager& tm);
    ~TrackHeaderComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    std::function<void(int trackIdx)> onTrackSelected;

    std::function<void(int)> onVerticalScroll;

    void setVerticalScrollOffset(int px);

    int getSelectedTrack() const { return selectedTrackIdx; }

    static const int TRACK_H    = 80;
    static const int HEADER_W   = 240;
    static const int RULER_H    = 24;

private:
    TrackManager& trackManager;
    int           selectedTrackIdx  = 0;
    int           vScrollOffsetPx   = 0;

    struct TrackControls
    {
        std::unique_ptr<juce::TextButton> soloBtn;
        std::unique_ptr<juce::TextButton> muteBtn;
        std::unique_ptr<juce::Slider>     volSlider;
        std::unique_ptr<juce::Slider>     panSlider;
        std::unique_ptr<juce::Label>      nameLabel;
    };

    std::vector<TrackControls> controls;

    std::unique_ptr<juce::Component> tracksArea;

    void rebuildControls();
    void layoutControls();
    int  getTrackAtY(int y) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackHeaderComponent)
};
