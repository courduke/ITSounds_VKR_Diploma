#include "TrackHeaderComponent.h"

TrackHeaderComponent::TrackHeaderComponent(TrackManager& tm) : trackManager(tm)
{
    trackManager.addChangeListener(this);

    tracksArea = std::make_unique<juce::Component>();
    tracksArea->setInterceptsMouseClicks(false, true);
    addAndMakeVisible(*tracksArea);

    rebuildControls();
    setOpaque(true);
}

TrackHeaderComponent::~TrackHeaderComponent()
{
    trackManager.removeChangeListener(this);
}

void TrackHeaderComponent::rebuildControls()
{

    for (auto& c : controls)
    {
        if (c.soloBtn)   tracksArea->removeChildComponent(c.soloBtn.get());
        if (c.muteBtn)   tracksArea->removeChildComponent(c.muteBtn.get());
        if (c.volSlider) tracksArea->removeChildComponent(c.volSlider.get());
        if (c.panSlider) tracksArea->removeChildComponent(c.panSlider.get());
        if (c.nameLabel) tracksArea->removeChildComponent(c.nameLabel.get());
    }
    controls.clear();

    int numTracks = trackManager.getNumTracks();
    controls.resize(numTracks);

    for (int i = 0; i < numTracks; ++i)
    {
        auto& t = trackManager.getTrack(i);
        auto& c = controls[i];


        c.nameLabel = std::make_unique<juce::Label>("", t.name);
        c.nameLabel->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 15.0f, juce::Font::bold)));
        c.nameLabel->setColour(juce::Label::textColourId,               Colors::text1);
        c.nameLabel->setColour(juce::Label::outlineWhenEditingColourId,  Colors::accent2);
        c.nameLabel->setEditable(false, true);
        c.nameLabel->setTooltip("Double-click to rename");
        int trackIdx = i;
        c.nameLabel->onTextChange = [this, trackIdx]() {
            juce::String newName = controls[trackIdx].nameLabel->getText().trim();
            if (newName.isEmpty()) newName = "Track " + juce::String(trackIdx + 1);
            trackManager.getTrack(trackIdx).name = newName;
            controls[trackIdx].nameLabel->setText(newName, juce::dontSendNotification);
            trackManager.sendChangeMessage();
        };
        tracksArea->addAndMakeVisible(*c.nameLabel);

        c.soloBtn = std::make_unique<juce::TextButton>("S");
        c.soloBtn->setClickingTogglesState(true);
        c.soloBtn->setToggleState(t.soloed, juce::dontSendNotification);
        c.soloBtn->setColour(juce::TextButton::buttonOnColourId,  juce::Colour(0xFFF5C842));
        c.soloBtn->setColour(juce::TextButton::textColourOnId,    juce::Colours::black);
        c.soloBtn->setColour(juce::TextButton::buttonColourId,    Colors::bg3);
        c.soloBtn->setColour(juce::TextButton::textColourOffId,   Colors::text2);
        c.soloBtn->onClick = [this, trackIdx]() {
            trackManager.setSolo(trackIdx,
                controls[trackIdx].soloBtn->getToggleState());
        };
        tracksArea->addAndMakeVisible(*c.soloBtn);

        c.muteBtn = std::make_unique<juce::TextButton>("M");
        c.muteBtn->setClickingTogglesState(true);
        c.muteBtn->setToggleState(t.muted, juce::dontSendNotification);
        c.muteBtn->setColour(juce::TextButton::buttonOnColourId,  Colors::accent);
        c.muteBtn->setColour(juce::TextButton::textColourOnId,    juce::Colours::white);
        c.muteBtn->setColour(juce::TextButton::buttonColourId,    Colors::bg3);
        c.muteBtn->setColour(juce::TextButton::textColourOffId,   Colors::text2);
        c.muteBtn->onClick = [this, trackIdx]() {
            trackManager.setMute(trackIdx,
                controls[trackIdx].muteBtn->getToggleState());
        };
        tracksArea->addAndMakeVisible(*c.muteBtn);

        c.volSlider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,
                                                      juce::Slider::NoTextBox);
        c.volSlider->setRange(0.0, 1.0);
        c.volSlider->setValue(t.volume, juce::dontSendNotification);
        c.volSlider->onValueChange = [this, trackIdx]() {
            trackManager.setVolume(trackIdx, (float)controls[trackIdx].volSlider->getValue());
        };
        tracksArea->addAndMakeVisible(*c.volSlider);

        c.panSlider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,
                                                      juce::Slider::NoTextBox);
        c.panSlider->setRange(-1.0, 1.0);
        c.panSlider->setValue(t.pan, juce::dontSendNotification);
        c.panSlider->onValueChange = [this, trackIdx]() {
            trackManager.setPan(trackIdx, (float)controls[trackIdx].panSlider->getValue());
        };
        tracksArea->addAndMakeVisible(*c.panSlider);
    }

    layoutControls();
    repaint();
}

void TrackHeaderComponent::layoutControls()
{

    if (tracksArea)
        tracksArea->setBounds(0, RULER_H, HEADER_W, juce::jmax(0, getHeight() - RULER_H));

    int numTracks = trackManager.getNumTracks();
    for (int i = 0; i < numTracks && i < (int)controls.size(); ++i)
    {
        auto& c  = controls[i];

        int  y0  = i * TRACK_H - vScrollOffsetPx;
        int  w   = HEADER_W;

        if (c.nameLabel)
            c.nameLabel->setBounds(6, y0 + 5, w - 58, 28);

        if (c.soloBtn)
            c.soloBtn->setBounds(w - 48, y0 + 8, 22, 22);
        if (c.muteBtn)
            c.muteBtn->setBounds(w - 23, y0 + 8, 22, 22);

        if (c.volSlider)
            c.volSlider->setBounds(36, y0 + TRACK_H - 24, 76, 16);

        if (c.panSlider)
            c.panSlider->setBounds(w - 56, y0 + TRACK_H - 24, 48, 16);
    }
}

void TrackHeaderComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colors::bg1);

    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(0, RULER_H, HEADER_W, getHeight() - RULER_H);

        for (int i = 0; i < trackManager.getNumTracks(); ++i)
        {
            auto& t  = trackManager.getTrack(i);
            int   y0 = RULER_H + i * TRACK_H - vScrollOffsetPx;
            if (y0 + TRACK_H <= RULER_H) continue;
            if (y0 >= getHeight()) break;

            if (i == selectedTrackIdx)
            {
                g.setColour(Colors::bg3);
                g.fillRect(0, y0, HEADER_W - 1, TRACK_H);
                g.setColour(t.color);
                g.fillRect(0, y0, 4, TRACK_H);
            }
            else
            {
                g.setColour(t.color.withAlpha(0.8f));
                g.fillRect(0, y0, 3, TRACK_H);
            }

            g.setColour(Colors::border);
            g.drawLine(0, (float)(y0 + TRACK_H), HEADER_W, (float)(y0 + TRACK_H), 1.0f);

            g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 14.0f, juce::Font::plain)));
            g.setColour(Colors::text3);
            g.drawText("Vol", 6,             y0 + TRACK_H - 24, 30, 16, juce::Justification::centredLeft);
            g.drawText("Pan", HEADER_W - 82, y0 + TRACK_H - 24, 30, 16, juce::Justification::centredLeft);
        }
    }

    auto rulerBounds = juce::Rectangle<int>(0, 0, HEADER_W, RULER_H);
    g.setColour(Colors::bg2);
    g.fillRect(rulerBounds);
    g.setColour(Colors::border);
    g.drawLine(0, RULER_H, HEADER_W, RULER_H, 1.0f);
    g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 15.0f, juce::Font::plain)));
    g.setColour(Colors::text3);
    g.drawText("TRACKS", rulerBounds, juce::Justification::centred);

    g.setColour(Colors::border);
    g.drawLine((float)(HEADER_W - 1), 0.0f, (float)(HEADER_W - 1), (float)getHeight(), 1.0f);
}

void TrackHeaderComponent::resized()
{
    layoutControls();
}

void TrackHeaderComponent::changeListenerCallback(juce::ChangeBroadcaster*)
{
    rebuildControls();
    repaint();
}

int TrackHeaderComponent::getTrackAtY(int y) const
{
    int relY = y - RULER_H + vScrollOffsetPx;
    if (relY < 0) return -1;
    int idx = relY / TRACK_H;
    if (idx >= trackManager.getNumTracks()) return -1;
    return idx;
}

void TrackHeaderComponent::mouseDown(const juce::MouseEvent& e)
{
    int idx = getTrackAtY(e.y);
    if (idx < 0) return;

    selectedTrackIdx = idx;
    repaint();

    if (onTrackSelected) onTrackSelected(idx);
}

void TrackHeaderComponent::setVerticalScrollOffset(int px)
{
    int totalH   = trackManager.getNumTracks() * TRACK_H;
    int visibleH = juce::jmax(0, getHeight() - RULER_H);
    int maxOff   = juce::jmax(0, totalH - visibleH);
    vScrollOffsetPx = juce::jlimit(0, maxOff, px);
    layoutControls();
    repaint();
}

void TrackHeaderComponent::mouseWheelMove(const juce::MouseEvent& /*e*/,
                                           const juce::MouseWheelDetails& wheel)
{
    int delta = (int)(wheel.deltaY * -(float)TRACK_H * 1.5f);
    if (wheel.isReversed) delta = -delta;
    int newOffset = vScrollOffsetPx + delta;

    setVerticalScrollOffset(newOffset);
    if (onVerticalScroll) onVerticalScroll(vScrollOffsetPx);
}
