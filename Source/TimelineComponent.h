#pragma once
#include <JuceHeader.h>
#include <set>
#include <utility>
#include "ITSoundsLookAndFeel.h"
#include "TrackManager.h"

class TimelineComponent : public juce::Component,
                          public juce::FileDragAndDropTarget,
                          public juce::ChangeListener,
                          public juce::ScrollBar::Listener
{
public:
    static constexpr double TIMELINE_DURATION = 1800.0;
    static const int TRACK_H      = 80;
    static const int RULER_H      = 24;
    static const int SCROLLBAR_H  = 12;
    static const int VSCROLLBAR_W = 12;

    enum class ToolMode { Select, Scissors };

    explicit TimelineComponent(TrackManager& tm);
    ~TimelineComponent() override;

    void paint         (juce::Graphics&) override;
    void resized       ()                override;
    void mouseDown     (const juce::MouseEvent&) override;
    void mouseDrag     (const juce::MouseEvent&) override;
    void mouseUp       (const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    bool isInterestedInFileDrag(const juce::StringArray&)       override;
    void fileDragEnter (const juce::StringArray&, int x, int y) override;
    void fileDragMove  (const juce::StringArray&, int x, int y) override;
    void fileDragExit  (const juce::StringArray&)               override;
    void filesDropped  (const juce::StringArray&, int x, int y) override;

    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void scrollBarMoved(juce::ScrollBar*, double newRangeStart) override;

    void   setPlayPosition(double normalizedPos);
    double getPlayPosition() const { return playPosition; }

    void     setToolMode(ToolMode m) { toolMode = m; repaint(); }
    ToolMode getToolMode()     const { return toolMode; }

    void   setVisibleDuration(double secs);
    double getVisibleDuration() const { return visibleDuration; }

    void   setBPM(double bpm) { currentBPM = juce::jlimit(20.0, 300.0, bpm); repaint(); }
    double getBPM()     const { return currentBPM; }

    void setSnapEnabled(bool e) { snapEnabled = e; }
    bool isSnapEnabled()  const { return snapEnabled; }

    int  getSelectedTrackIdx() const { return selectedTrackIdx; }
    int  getSelectedClipIdx () const { return selectedClipIdx;  }
    void clearSelection() {
        selectedTrackIdx = selectedClipIdx = -1;
        multiSelectedClips.clear();
        repaint();
    }

    using ClipRef = std::pair<int,int>;
    const std::set<ClipRef>& getMultiSelectedClips() const { return multiSelectedClips; }

    void setUndoManager(juce::UndoManager* um) { undoManager = um; }

    std::function<void(double)> onSeek;
    std::function<void(int)>    onVerticalScroll;

    void setVerticalScrollOffset(int px, bool fireCallback = true);

private:
    static const int VOL_HANDLE_H = 14;

    TrackManager& trackManager;
    double        playPosition    = 0.0;
    ToolMode      toolMode        = ToolMode::Select;

    double visibleDuration  = TIMELINE_DURATION;
    double scrollOffsetSecs = 0.0;
    double currentBPM       = 120.0;
    bool   snapEnabled      = false;

    int selectedTrackIdx = -1;
    int selectedClipIdx  = -1;

    juce::UndoManager* undoManager = nullptr;

    int  vScrollOffsetPx = 0;

    std::unique_ptr<juce::ScrollBar> hScrollBar;
    std::unique_ptr<juce::ScrollBar> vScrollBar;

    void updateScrollBar();
    void updateVScrollBar();
    void clampScroll();

    int contentWidth()        const;
    int totalTracksHeight()   const;
    int visibleTracksHeight() const;

    double snapToGrid(double secs) const;

    bool   isDraggingClip       = false;
    int    dragTrackIdx         = -1, dragClipIdx = -1;
    int    dragCurrentTrack     = -1;
    double dragOffsetSecs       = 0.0;
    double dragStartRegionStart = 0.0;

    bool  isDraggingVol   = false;
    int   volTrackIdx     = -1, volClipIdx = -1;
    int   volDragStartX   = 0;
    float volDragStartVal = 1.0f;

    bool   isDraggingFadeIn  = false;
    bool   isDraggingFadeOut = false;
    int    fadeDragTrack     = -1, fadeDragClip = -1;
    double fadeDragOriginX   = 0;
    double fadeDragOriginSecs= 0;

    bool   hasSelection    = false;
    double selectionStart  = 0.0;
    double selectionEnd    = 0.0;
    bool   isDraggingSelStart = false;
    bool   isDraggingSelEnd   = false;

    bool isDraggingHead = false;
    bool isDraggingFile = false;
    int  dragHoverTrack = -1;
    int  dragHoverX     = -1;

    std::set<ClipRef>  multiSelectedClips;
    bool               isRubberBanding = false;
    juce::Point<int>   rbStart;
    juce::Point<int>   rbCurrent;

    bool isClipInRubberBand(int trackIdx, int clipIdx,
                            juce::Rectangle<int> rbRect) const;
    juce::Rectangle<int> getRubberBandRect() const;

    void paintRuler    (juce::Graphics&, int width);
    void paintTrack    (juce::Graphics&, int idx, juce::Rectangle<int> bounds);
    void paintClip     (juce::Graphics&, int trackIdx, int clipIdx,
                        AudioClip&, juce::Colour, juce::Rectangle<int>);
    void paintCrossfade(juce::Graphics&, AudioClip& clip, juce::Colour color,
                        juce::Rectangle<int> trackBounds);
    void paintPlayhead (juce::Graphics&, int width, int height);

    double xToSeconds  (int x)       const;
    int    secondsToX  (double secs) const;
    int    getTrackAtY (int y)       const;
    int    getClipAtPos(int trackIdx, int xPixel) const;
    bool   isInVolHandle   (int trackIdx, int clipIdx, int px, int py) const;
    bool   isInFadeInHandle(int trackIdx, int clipIdx, int px, int py) const;
    bool   isInFadeOutHandle(int trackIdx,int clipIdx, int px, int py) const;

public:
    bool   getHasSelection()   const { return hasSelection; }
    double getSelectionStart() const { return selectionStart; }
    double getSelectionEnd()   const { return selectionEnd; }
private:

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TimelineComponent)
};
