#include "TimelineComponent.h"

TimelineComponent::TimelineComponent(TrackManager& tm) : trackManager(tm)
{
    trackManager.addChangeListener(this);

    hScrollBar = std::make_unique<juce::ScrollBar>(false);
    hScrollBar->setRangeLimits(0.0, TIMELINE_DURATION);
    hScrollBar->setCurrentRange(0.0, TIMELINE_DURATION);
    hScrollBar->addListener(this);
    hScrollBar->setColour(juce::ScrollBar::thumbColourId,      Colors::bg4);
    hScrollBar->setColour(juce::ScrollBar::backgroundColourId, Colors::bg1);
    addAndMakeVisible(*hScrollBar);

    vScrollBar = std::make_unique<juce::ScrollBar>(true);
    vScrollBar->addListener(this);
    vScrollBar->setColour(juce::ScrollBar::thumbColourId,      Colors::bg4);
    vScrollBar->setColour(juce::ScrollBar::backgroundColourId, Colors::bg1);
    addAndMakeVisible(*vScrollBar);

    setOpaque(true);
}

TimelineComponent::~TimelineComponent()
{
    trackManager.removeChangeListener(this);
}

void TimelineComponent::setVisibleDuration(double secs)
{
    visibleDuration = juce::jlimit(2.0, TIMELINE_DURATION, secs);
    clampScroll(); updateScrollBar(); repaint();
}
void TimelineComponent::clampScroll()
{
    scrollOffsetSecs = juce::jlimit(0.0,
        juce::jmax(0.0, TIMELINE_DURATION - visibleDuration), scrollOffsetSecs);
}

int TimelineComponent::contentWidth() const
{
    return getWidth() - VSCROLLBAR_W;
}

int TimelineComponent::totalTracksHeight() const
{
    return trackManager.getNumTracks() * TRACK_H;
}

int TimelineComponent::visibleTracksHeight() const
{
    return juce::jmax(0, getHeight() - RULER_H - SCROLLBAR_H);
}

void TimelineComponent::updateVScrollBar()
{
    int total   = totalTracksHeight();
    int visible = visibleTracksHeight();
    vScrollBar->setRangeLimits(0.0, (double)juce::jmax(total, visible));
    vScrollBar->setCurrentRange((double)vScrollOffsetPx, (double)visible);
    vScrollBar->setVisible(total > visible);
}

void TimelineComponent::setVerticalScrollOffset(int px, bool fireCallback)
{
    int maxOffset = juce::jmax(0, totalTracksHeight() - visibleTracksHeight());
    vScrollOffsetPx = juce::jlimit(0, maxOffset, px);
    updateVScrollBar();
    repaint();
    if (fireCallback && onVerticalScroll)
        onVerticalScroll(vScrollOffsetPx);
}
void TimelineComponent::updateScrollBar()
{
    hScrollBar->setRangeLimits(0.0, TIMELINE_DURATION);
    hScrollBar->setCurrentRange(scrollOffsetSecs, visibleDuration);
}
void TimelineComponent::scrollBarMoved(juce::ScrollBar* sb, double newStart)
{
    if (sb == hScrollBar.get()) {
        scrollOffsetSecs = newStart; clampScroll(); repaint();
    } else if (sb == vScrollBar.get()) {
        setVerticalScrollOffset((int)newStart, true);
    }
}

double TimelineComponent::snapToGrid(double secs) const
{
    if (!snapEnabled || currentBPM <= 0.0) return secs;
    double secsPerBeat = 60.0 / currentBPM;
    return std::round(secs / secsPerBeat) * secsPerBeat;
}

double TimelineComponent::xToSeconds(int x) const
{
    return scrollOffsetSecs + (double)x / contentWidth() * visibleDuration;
}
int TimelineComponent::secondsToX(double secs) const
{
    return (int)((secs - scrollOffsetSecs) / visibleDuration * contentWidth());
}
int TimelineComponent::getTrackAtY(int y) const
{
    int relY = y - RULER_H + vScrollOffsetPx;
    if (relY < 0) return -1;
    int idx = relY / TRACK_H;
    return idx < trackManager.getNumTracks() ? idx : -1;
}
int TimelineComponent::getClipAtPos(int trackIdx, int xPixel) const
{
    if (trackIdx < 0 || trackIdx >= trackManager.getNumTracks()) return -1;
    const auto& t = trackManager.getTrack(trackIdx);
    double clickSecs = xToSeconds(xPixel);
    for (int i = 0; i < (int)t.clips.size(); ++i) {
        const auto& c = t.clips[i];
        if (!c || !c->hasAudio) continue;
        if (clickSecs >= c->regionStart && clickSecs < c->regionStart + c->getLength())
            return i;
    }
    return -1;
}
bool TimelineComponent::isInVolHandle(int trackIdx, int clipIdx, int px, int py) const
{
    if (trackIdx < 0 || clipIdx < 0 || trackIdx >= trackManager.getNumTracks()) return false;
    const auto& t = trackManager.getTrack(trackIdx);
    if (clipIdx >= (int)t.clips.size()) return false;
    const auto& c = t.clips[clipIdx];
    if (!c || !c->hasAudio) return false;
    int clipX  = secondsToX(c->regionStart);
    int clipW  = secondsToX(c->regionStart + c->getLength()) - clipX;
    int trackY = RULER_H + trackIdx * TRACK_H - vScrollOffsetPx;
    return juce::Rectangle<int>(clipX, trackY + TRACK_H - VOL_HANDLE_H,
                                 clipW, VOL_HANDLE_H).contains(px, py);
}

bool TimelineComponent::isInFadeInHandle(int trackIdx, int clipIdx, int px, int py) const
{
    if (trackIdx < 0 || clipIdx < 0 || trackIdx >= trackManager.getNumTracks()) return false;
    const auto& t = trackManager.getTrack(trackIdx);
    if (clipIdx >= (int)t.clips.size()) return false;
    const auto& c = t.clips[clipIdx];
    if (!c || !c->hasAudio) return false;
    int clipX  = secondsToX(c->regionStart);
    int trackY = RULER_H + trackIdx * TRACK_H - vScrollOffsetPx;
    int bodyH  = TRACK_H - VOL_HANDLE_H;
    return juce::Rectangle<int>(clipX, trackY, 18, bodyH / 2).contains(px, py);
}

bool TimelineComponent::isInFadeOutHandle(int trackIdx, int clipIdx, int px, int py) const
{
    if (trackIdx < 0 || clipIdx < 0 || trackIdx >= trackManager.getNumTracks()) return false;
    const auto& t = trackManager.getTrack(trackIdx);
    if (clipIdx >= (int)t.clips.size()) return false;
    const auto& c = t.clips[clipIdx];
    if (!c || !c->hasAudio) return false;
    int clipX  = secondsToX(c->regionStart);
    int clipW  = secondsToX(c->regionStart + c->getLength()) - clipX;
    int trackY = RULER_H + trackIdx * TRACK_H - vScrollOffsetPx;
    int bodyH  = TRACK_H - VOL_HANDLE_H;
    return juce::Rectangle<int>(clipX + clipW - 18, trackY, 18, bodyH / 2).contains(px, py);
}

juce::Rectangle<int> TimelineComponent::getRubberBandRect() const
{
    int x1 = std::min(rbStart.x, rbCurrent.x);
    int y1 = std::min(rbStart.y, rbCurrent.y);
    int x2 = std::max(rbStart.x, rbCurrent.x);
    int y2 = std::max(rbStart.y, rbCurrent.y);
    return { x1, y1, x2 - x1, y2 - y1 };
}

bool TimelineComponent::isClipInRubberBand(int trackIdx, int clipIdx,
                                           juce::Rectangle<int> rbRect) const
{
    if (trackIdx < 0 || trackIdx >= trackManager.getNumTracks()) return false;
    const auto& t = trackManager.getTrack(trackIdx);
    if (clipIdx < 0 || clipIdx >= (int)t.clips.size()) return false;
    const auto& c = t.clips[clipIdx];
    if (!c || !c->hasAudio) return false;

    int clipX  = secondsToX(c->regionStart);
    int clipX2 = secondsToX(c->regionStart + c->getLength());
    int trackY = RULER_H + trackIdx * TRACK_H - vScrollOffsetPx;
    juce::Rectangle<int> clipRect(clipX, trackY, clipX2 - clipX, TRACK_H);
    return rbRect.intersects(clipRect);
}

void TimelineComponent::resized()
{
    int cw = contentWidth();
    int ch = visibleTracksHeight();
    hScrollBar->setBounds(0, getHeight() - SCROLLBAR_H, cw, SCROLLBAR_H);
    vScrollBar->setBounds(cw, RULER_H, VSCROLLBAR_W, ch);
    updateScrollBar();
    updateVScrollBar();
}

void TimelineComponent::paint(juce::Graphics& g)
{
    int cw       = contentWidth();
    int contentH = getHeight() - SCROLLBAR_H;

    g.setColour(Colors::bg1);
    g.fillRect(0, 0, cw, contentH);

    paintRuler(g, cw);

    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(0, RULER_H, cw, contentH - RULER_H);

        for (int i = 0; i < trackManager.getNumTracks(); ++i) {
            int trackY = RULER_H + i * TRACK_H - vScrollOffsetPx;
            if (trackY + TRACK_H <= RULER_H) continue;
            if (trackY >= contentH) break;
            auto tb = juce::Rectangle<int>(0, trackY, cw, TRACK_H);
            paintTrack(g, i, tb);
        }

        paintPlayhead(g, cw, contentH);

        if (isDraggingFile && dragHoverTrack >= 0) {
            int trackY = RULER_H + dragHoverTrack * TRACK_H - vScrollOffsetPx;
            auto hb = juce::Rectangle<int>(0, trackY, cw, TRACK_H);
            g.setColour(Colors::accent2.withAlpha(0.15f)); g.fillRect(hb);
            g.setColour(Colors::accent2.withAlpha(0.6f));  g.drawRect(hb, 2);
            g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 13.0f, juce::Font::plain)));
            g.setColour(Colors::accent2);
            g.drawText("Drop audio file here", hb, juce::Justification::centred);
        }

        if (isDraggingFile && dragHoverX >= 0 && dragHoverX < cw) {
            g.setColour(Colors::accent.withAlpha(0.9f));
            g.drawLine((float)dragHoverX, (float)RULER_H,
                       (float)dragHoverX, (float)contentH, 1.5f);
            double dropSecs = juce::jmax(0.0, xToSeconds(dragHoverX));
            juce::String t = juce::String((int)dropSecs / 60) + ":"
                           + juce::String((int)dropSecs % 60).paddedLeft('0', 2)
                           + "." + juce::String((int)(dropSecs * 1000) % 1000).paddedLeft('0', 3);
            g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 10.0f, juce::Font::bold)));
            int lblW = 70;
            int lblX = juce::jlimit(0, cw - lblW, dragHoverX + 4);
            g.setColour(Colors::bg0.withAlpha(0.85f));
            g.fillRect(lblX, RULER_H + 2, lblW, 14);
            g.setColour(Colors::accent);
            g.drawText(t, lblX, RULER_H + 2, lblW, 14, juce::Justification::centred);
        }

        if (isRubberBanding) {
            auto rb = getRubberBandRect();
            g.setColour(Colors::accent2.withAlpha(0.18f));
            g.fillRect(rb);
            g.setColour(Colors::accent2.withAlpha(0.9f));
            g.drawRect(rb, 1);
        }
    }
}

void TimelineComponent::paintRuler(juce::Graphics& g, int width)
{
    g.setColour(Colors::bg2); g.fillRect(0, 0, width, RULER_H);
    g.setColour(Colors::border);
    g.drawLine(0, RULER_H, (float)width, RULER_H, 1.0f);

    const double spb   = 60.0 / currentBPM;
    const double spBar = spb * 4.0;
    double barPx  = spBar / visibleDuration * width;
    double beatPx = spb   / visibleDuration * width;

    if (barPx >= 3.0)
    {
        double startBar = std::floor(scrollOffsetSecs / spBar) * spBar;
        int    barNum   = (int)std::round(startBar / spBar);

        g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 9.0f, juce::Font::plain)));

        for (double s = startBar; s <= scrollOffsetSecs + visibleDuration; s += spBar, ++barNum)
        {
            int bx = secondsToX(s);
            if (bx < -2 || bx > width + 2) continue;

            g.setColour(juce::Colour(0xFF3A3B40));
            g.drawLine((float)bx, 0.0f, (float)bx, (float)RULER_H, 1.0f);

            if (barPx >= 20.0 && bx + 3 < width)
            {
                g.setColour(Colors::text3);
                g.drawText(juce::String(barNum + 1), bx + 3, 1, (int)barPx - 4, 12,
                           juce::Justification::centredLeft, false);
            }
        }

        if (beatPx >= 4.0)
        {
            double startBeat = std::floor(scrollOffsetSecs / spb) * spb;
            for (double s = startBeat; s <= scrollOffsetSecs + visibleDuration; s += spb)
            {
                if (std::fmod(s, spBar) < spb * 0.01) continue;
                int bx = secondsToX(s);
                if (bx < -2 || bx > width + 2) continue;
                g.setColour(juce::Colour(0xFF2A2B2F));
                g.drawLine((float)bx, (float)(RULER_H - 7), (float)bx, (float)RULER_H, 1.0f);
            }
        }
    }

    if (hasSelection && selectionEnd > selectionStart)
    {
        int sx = secondsToX(selectionStart);
        int ex = secondsToX(selectionEnd);
        g.setColour(juce::Colour(0xFF3A9EE0).withAlpha(0.25f));
        g.fillRect(sx, 0, ex - sx, RULER_H);
        g.setColour(juce::Colour(0xFF3A9EE0).withAlpha(0.8f));
        g.drawLine((float)sx, 0, (float)sx, (float)RULER_H, 2.0f);
        g.drawLine((float)ex, 0, (float)ex, (float)RULER_H, 2.0f);
        double dur = selectionEnd - selectionStart;
        g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 8.f, juce::Font::plain)));
        g.setColour(juce::Colour(0xFF3A9EE0));
        g.drawText(juce::String(dur, 2) + "s", (sx + ex) / 2 - 20, 2, 40, 10,
                   juce::Justification::centred);
    }

    g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 8.0f, juce::Font::plain)));
    g.setColour(Colors::text3);
    int zoomPct = (int)(TIMELINE_DURATION / visibleDuration * 100.0);
    juce::String info = juce::String(zoomPct) + "%";
    if (snapEnabled) info += " [SNAP]";
    g.drawText(info, width - 60, 1, 58, 12, juce::Justification::centredRight, false);
}

void TimelineComponent::paintTrack(juce::Graphics& g, int idx, juce::Rectangle<int> bounds)
{
    auto& track = trackManager.getTrack(idx);

    g.setColour(idx % 2 == 0 ? Colors::bg1 : Colors::bg2.withAlpha(0.5f));
    g.fillRect(bounds);
    g.setColour(Colors::border);
    g.drawLine(0, (float)bounds.getBottom(), (float)getWidth(), (float)bounds.getBottom(), 1.0f);

    const double spb = 60.0 / currentBPM;
    const double spBar = spb * 4.0;
    double barPx  = spBar / visibleDuration * getWidth();
    double beatPx = spb   / visibleDuration * getWidth();
    if (barPx >= 3.0) {
        double startBar = std::floor(scrollOffsetSecs / spBar) * spBar;
        for (double s = startBar; s <= scrollOffsetSecs + visibleDuration; s += spBar) {
            int bx = secondsToX(s);
            if (bx < 0 || bx > getWidth()) continue;
            g.setColour(juce::Colour(0xFF2E2F35));
            g.drawLine((float)bx, (float)bounds.getY(), (float)bx, (float)bounds.getBottom(), 1.0f);
        }
        if (beatPx >= 5.0) {
            double startBeat = std::floor(scrollOffsetSecs / spb) * spb;
            for (double s = startBeat; s <= scrollOffsetSecs + visibleDuration; s += spb) {
                if (std::fmod(s, spBar) < spb * 0.01) continue;
                int bx = secondsToX(s);
                if (bx < 0 || bx > getWidth()) continue;
                g.setColour(juce::Colour(0xFF252628));
                g.drawLine((float)bx, (float)bounds.getY(), (float)bx, (float)bounds.getBottom(), 1.0f);
            }
        }
    }

    g.setColour(track.color.withAlpha(0.6f));
    g.fillRect(0, bounds.getY(), 3, TRACK_H);

    if (!track.hasAudio()) {

    } else {
        for (int cj = 0; cj < (int)track.clips.size(); ++cj) {
            auto& clip = track.clips[cj];
            if (!clip || !clip->hasAudio) continue;
            paintClip(g, idx, cj, *clip, track.color, bounds);
            paintCrossfade(g, *clip, track.color, bounds);
        }
    }

    if (track.muted) {
        g.setColour(Colors::bg0.withAlpha(0.5f)); g.fillRect(bounds);
        g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 10.0f, juce::Font::bold)));
        g.setColour(Colors::text3);
        g.drawText("MUTED", bounds, juce::Justification::centred);
    }
}

void TimelineComponent::paintClip(juce::Graphics& g, int trackIdx, int clipIdx,
                                   AudioClip& clip,
                                   juce::Colour trackColor, juce::Rectangle<int> trackBounds)
{
    if (!clip.thumbnail) return;
    int clipX  = secondsToX(clip.regionStart);
    int clipX2 = secondsToX(clip.regionStart + clip.getLength());
    int clipW  = clipX2 - clipX;
    if (clipW < 2 || clipX2 < 0 || clipX > getWidth()) return;

    auto bodyRect = juce::Rectangle<int>(clipX, trackBounds.getY() + 8,
                                          clipW, trackBounds.getHeight() - 8 - VOL_HANDLE_H);
    g.setColour(trackColor.withAlpha(0.12f)); g.fillRect(bodyRect);
    g.setColour(trackColor.withAlpha(0.8f));
    clip.thumbnail->drawChannels(g, bodyRect,
        clip.clipOffset, clip.clipOffset + clip.getLength(), 1.0f);
    g.setColour(trackColor.withAlpha(0.35f)); g.drawRect(bodyRect, 1);

    if (clipW > 50) {
        g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 9.0f, juce::Font::plain)));
        g.setColour(trackColor.withAlpha(0.7f));
        g.drawText(clip.audioFile.getFileNameWithoutExtension(),
                   bodyRect.reduced(3, 0), juce::Justification::topLeft, true);
    }

    auto handleRect = juce::Rectangle<int>(clipX, trackBounds.getBottom() - VOL_HANDLE_H,
                                            clipW, VOL_HANDLE_H);
    g.setColour(Colors::bg0.withAlpha(0.6f)); g.fillRect(handleRect);
    int fillW = (int)(clipW * clip.clipVolume);
    g.setColour(trackColor.withAlpha(0.55f));
    g.fillRect(juce::Rectangle<int>(clipX, handleRect.getY(), fillW, VOL_HANDLE_H));
    g.setColour(trackColor.brighter(0.3f));
    g.drawLine((float)(clipX + fillW), (float)handleRect.getY(),
               (float)(clipX + fillW), (float)handleRect.getBottom(), 1.5f);
    if (clipW > 30) {
        g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 8.0f, juce::Font::plain)));
        g.setColour(Colors::text2);
        g.drawText(juce::String((int)(clip.clipVolume * 100)) + "%",
                   handleRect.reduced(2, 0), juce::Justification::centredLeft, true);
    }

    g.setColour(trackColor.withAlpha(0.25f));
    g.drawRect(juce::Rectangle<int>(clipX, trackBounds.getY() + 8,
                                     clipW, trackBounds.getHeight() - 8), 1);

    bool isSingleSelected = (trackIdx == selectedTrackIdx && clipIdx == selectedClipIdx);
    bool isMultiSelected  = multiSelectedClips.count({ trackIdx, clipIdx }) > 0;

    if (isSingleSelected || isMultiSelected) {
        auto selRect = juce::Rectangle<int>(clipX, trackBounds.getY() + 8,
                                             clipW, trackBounds.getHeight() - 8);
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.fillRect(selRect);
        g.setColour(juce::Colours::white.withAlpha(0.6f));
        g.drawRect(selRect, 2);
    }

    if (toolMode == ToolMode::Scissors) {
        g.setColour(Colors::accent.withAlpha(0.5f));
        g.drawLine((float)clipX,  (float)trackBounds.getY(), (float)clipX,  (float)trackBounds.getBottom(), 1.0f);
        g.drawLine((float)clipX2, (float)trackBounds.getY(), (float)clipX2, (float)trackBounds.getBottom(), 1.0f);
    }
}

void TimelineComponent::paintCrossfade(juce::Graphics& g, AudioClip& clip,
                                        juce::Colour color, juce::Rectangle<int> trackBounds)
{
    int clipX  = secondsToX(clip.regionStart);
    int clipX2 = secondsToX(clip.regionStart + clip.getLength());
    int clipW  = clipX2 - clipX;
    if (clipW < 4 || clipX2 < 0) return;

    int bodyTop = trackBounds.getY() + 8;
    int bodyH   = trackBounds.getHeight() - 8 - VOL_HANDLE_H;

    if (clip.fadeInSecs > 0.01)
    {
        int fadeW = (int)(clip.fadeInSecs / visibleDuration * getWidth());
        fadeW = juce::jmin(fadeW, clipW);
        juce::Path tri;
        tri.addTriangle((float)clipX,           (float)bodyTop,
                        (float)(clipX + fadeW), (float)bodyTop,
                        (float)clipX,           (float)(bodyTop + bodyH));
        g.setColour(color.withAlpha(0.3f));
        g.fillPath(tri);
        g.setColour(Colors::accent2.withAlpha(0.7f));
        g.drawLine((float)clipX, (float)bodyTop,
                   (float)(clipX + fadeW), (float)(bodyTop + bodyH), 1.0f);
    }

    if (clip.fadeOutSecs > 0.01)
    {
        int fadeW = (int)(clip.fadeOutSecs / visibleDuration * getWidth());
        fadeW = juce::jmin(fadeW, clipW);
        int x2 = clipX + clipW;
        juce::Path tri;
        tri.addTriangle((float)(x2 - fadeW), (float)bodyTop,
                        (float)x2,            (float)bodyTop,
                        (float)x2,            (float)(bodyTop + bodyH));
        g.setColour(color.withAlpha(0.3f));
        g.fillPath(tri);
        g.setColour(Colors::accent2.withAlpha(0.7f));
        g.drawLine((float)(x2 - fadeW), (float)bodyTop,
                   (float)x2,           (float)(bodyTop + bodyH), 1.0f);
    }

    {
        juce::Path h;
        h.addTriangle((float)clipX, (float)bodyTop,
                      (float)(clipX+12), (float)bodyTop,
                      (float)clipX, (float)(bodyTop+12));
        g.setColour(Colors::accent2.withAlpha(0.85f));
        g.fillPath(h);
    }

    {
        int x2 = clipX + clipW;
        juce::Path h;
        h.addTriangle((float)(x2-12), (float)bodyTop,
                      (float)x2, (float)bodyTop,
                      (float)x2, (float)(bodyTop+12));
        g.setColour(Colors::accent2.withAlpha(0.85f));
        g.fillPath(h);
    }
}

void TimelineComponent::paintPlayhead(juce::Graphics& g, int width, int height)
{
    int x = secondsToX(playPosition * TIMELINE_DURATION);
    if (x < 0 || x > width) return;
    g.setColour(Colors::accent);
    g.drawLine((float)x, 0.0f, (float)x, (float)height, 1.5f);
    juce::Path tri;
    tri.addTriangle((float)x - 5, 0, (float)x + 5, 0, (float)x, 8);
    g.fillPath(tri);
}

void TimelineComponent::mouseWheelMove(const juce::MouseEvent& e,
                                        const juce::MouseWheelDetails& wheel)
{
    if (e.mods.isCtrlDown() || e.mods.isCommandDown()) {
        double secsUnder = xToSeconds(e.x);
        double factor    = (wheel.deltaY > 0) ? 0.75 : 1.33;
        double newDur    = juce::jlimit(2.0, TIMELINE_DURATION, visibleDuration * factor);
        double relPos    = (double)e.x / contentWidth();
        scrollOffsetSecs = secsUnder - relPos * newDur;
        visibleDuration  = newDur;
        clampScroll(); updateScrollBar(); repaint();
    } else if (e.mods.isShiftDown()) {

        int delta = (int)(wheel.deltaY * -(float)TRACK_H * 1.5f);
        if (wheel.isReversed) delta = -delta;
        setVerticalScrollOffset(vScrollOffsetPx + delta, true);
    } else {
        double step = visibleDuration * 0.1 * (wheel.deltaY > 0 ? -1.0 : 1.0);
        if (wheel.isReversed) step = -step;
        scrollOffsetSecs += step;
        clampScroll(); updateScrollBar(); repaint();
    }
}

void TimelineComponent::mouseDown(const juce::MouseEvent& e)
{

    if (e.y >= 0 && e.y < RULER_H) {
        if (e.mods.isShiftDown()) {
            double secs = juce::jlimit(0.0, TIMELINE_DURATION, xToSeconds(e.x));
            hasSelection       = true;
            selectionStart     = secs;
            selectionEnd       = secs;
            fadeDragOriginSecs = secs;
            isDraggingSelStart = true;
            repaint(); return;
        }
        isDraggingHead = true;
        double secs = juce::jlimit(0.0, TIMELINE_DURATION, xToSeconds(e.x));
        playPosition  = secs / TIMELINE_DURATION;
        if (onSeek) onSeek(secs);
        repaint(); return;
    }

    int trackIdx = getTrackAtY(e.y);

    auto startRubberBand = [this, &e]() {
        selectedTrackIdx = -1;
        selectedClipIdx  = -1;
        multiSelectedClips.clear();
        isRubberBanding  = true;
        rbStart          = { e.x, e.y };
        rbCurrent        = rbStart;
        repaint();
    };

    if (trackIdx < 0) {

        if (e.x < contentWidth() && e.y < getHeight() - SCROLLBAR_H)
            startRubberBand();
        return;
    }

    if (toolMode == ToolMode::Scissors) {
        int ci = getClipAtPos(trackIdx, e.x);
        if (ci >= 0) trackManager.splitClip(trackIdx, ci, xToSeconds(e.x));
        return;
    }

    int ci = getClipAtPos(trackIdx, e.x);

    if (ci >= 0 && isInVolHandle(trackIdx, ci, e.x, e.y)) {
        isDraggingVol   = true;
        volTrackIdx     = trackIdx; volClipIdx = ci;
        volDragStartX   = e.x;
        volDragStartVal = trackManager.getTrack(trackIdx).clips[ci]->clipVolume;
        return;
    }

    if (ci >= 0 && isInFadeInHandle(trackIdx, ci, e.x, e.y)) {
        isDraggingFadeIn = true;
        fadeDragTrack    = trackIdx; fadeDragClip = ci;
        fadeDragOriginX  = e.x;
        fadeDragOriginSecs = trackManager.getTrack(trackIdx).clips[ci]->fadeInSecs;
        return;
    }

    if (ci >= 0 && isInFadeOutHandle(trackIdx, ci, e.x, e.y)) {
        isDraggingFadeOut = true;
        fadeDragTrack     = trackIdx; fadeDragClip = ci;
        fadeDragOriginX   = e.x;
        fadeDragOriginSecs = trackManager.getTrack(trackIdx).clips[ci]->fadeOutSecs;
        return;
    }

    if (ci < 0) {
        if (e.x < contentWidth() && e.y < getHeight() - SCROLLBAR_H)
            startRubberBand();
        return;
    }
    auto& c = trackManager.getTrack(trackIdx).clips[ci];
    if (!c || !c->hasAudio) return;

    multiSelectedClips.clear();

    selectedTrackIdx  = trackIdx;
    selectedClipIdx   = ci;
    isDraggingClip    = true;
    dragTrackIdx      = trackIdx;
    dragCurrentTrack  = trackIdx;
    dragClipIdx       = ci;
    dragOffsetSecs    = xToSeconds(e.x) - c->regionStart;
    dragStartRegionStart = c->regionStart;
    repaint();
}

void TimelineComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (isRubberBanding) {
        rbCurrent = { e.x, e.y };
        auto rb = getRubberBandRect();
        multiSelectedClips.clear();
        for (int ti = 0; ti < trackManager.getNumTracks(); ++ti) {
            const auto& t = trackManager.getTrack(ti);
            for (int cj = 0; cj < (int)t.clips.size(); ++cj) {
                const auto& c = t.clips[cj];
                if (!c || !c->hasAudio) continue;
                if (isClipInRubberBand(ti, cj, rb))
                    multiSelectedClips.insert({ ti, cj });
            }
        }
        repaint();
        return;
    }

    if (isDraggingHead) {
        double secs = juce::jlimit(0.0, TIMELINE_DURATION, xToSeconds(e.x));
        playPosition = secs / TIMELINE_DURATION;
        if (onSeek) onSeek(secs);
        repaint(); return;
    }

    if (isDraggingSelStart) {
        double secs2 = juce::jlimit(0.0, TIMELINE_DURATION, xToSeconds(e.x));
        selectionStart = std::min(fadeDragOriginSecs, secs2);
        selectionEnd   = std::max(fadeDragOriginSecs, secs2);
        selectionStart = juce::jlimit(0.0, TIMELINE_DURATION, xToSeconds(e.x));
        selectionEnd   = fadeDragOriginSecs;
        if (selectionStart > selectionEnd) std::swap(selectionStart, selectionEnd);
        repaint(); return;
    }

    if (isDraggingVol) {
        if (volTrackIdx < 0 || volClipIdx < 0) return;
        auto& t = trackManager.getTrack(volTrackIdx);
        if (volClipIdx >= (int)t.clips.size()) return;
        int pxW  = secondsToX(t.clips[volClipIdx]->regionStart + t.clips[volClipIdx]->getLength())
                 - secondsToX(t.clips[volClipIdx]->regionStart);
        float dv = (float)(e.x - volDragStartX) / (float)juce::jmax(1, pxW);
        trackManager.setClipVolume(volTrackIdx, volClipIdx,
                                   juce::jlimit(0.0f, 1.0f, volDragStartVal + dv));
        repaint(); return;
    }

    if (isDraggingFadeIn) {
        if (fadeDragTrack < 0 || fadeDragClip < 0) return;
        auto& t = trackManager.getTrack(fadeDragTrack);
        if (fadeDragClip >= (int)t.clips.size()) return;
        auto& c = t.clips[fadeDragClip];
        double deltaX = e.x - fadeDragOriginX;
        double deltaSecs = deltaX / getWidth() * visibleDuration;
        double newFade = juce::jlimit(0.0, c->getLength() * 0.9, fadeDragOriginSecs + deltaSecs);
        c->fadeInSecs = newFade;
        c->applyFades();
        repaint(); return;
    }

    if (isDraggingFadeOut) {
        if (fadeDragTrack < 0 || fadeDragClip < 0) return;
        auto& t = trackManager.getTrack(fadeDragTrack);
        if (fadeDragClip >= (int)t.clips.size()) return;
        auto& c = t.clips[fadeDragClip];
        double deltaX = fadeDragOriginX - e.x;
        double deltaSecs = deltaX / getWidth() * visibleDuration;
        double newFade = juce::jlimit(0.0, c->getLength() * 0.9, fadeDragOriginSecs + deltaSecs);
        c->fadeOutSecs = newFade;
        c->applyFades();
        repaint(); return;
    }

    if (!isDraggingClip) return;
    auto& t = trackManager.getTrack(dragTrackIdx);
    if (dragClipIdx < 0 || dragClipIdx >= (int)t.clips.size()) return;

    dragCurrentTrack = getTrackAtY(e.y);
    if (dragCurrentTrack < 0) dragCurrentTrack = dragTrackIdx;

    double raw     = juce::jmax(0.0, xToSeconds(e.x) - dragOffsetSecs);
    double snapped = snapToGrid(raw);
    t.clips[dragClipIdx]->regionStart = snapped;

    if (trackManager.isPlaying())
        trackManager.seek(trackManager.getCurrentPosition());

    repaint();
}

void TimelineComponent::mouseUp(const juce::MouseEvent& e)
{
    if (isRubberBanding) {
        isRubberBanding = false;
        repaint();
        return;
    }
    if (isDraggingHead) { isDraggingHead = false; return; }
    if (isDraggingSelStart) { isDraggingSelStart = false; return; }
    if (isDraggingVol)  { isDraggingVol  = false; volTrackIdx = volClipIdx = -1; return; }

    if (isDraggingFadeIn || isDraggingFadeOut) {
        isDraggingFadeIn = isDraggingFadeOut = false;
        fadeDragTrack = fadeDragClip = -1;
        trackManager.sendChangeMessage();
        return;
    }
    if (isDraggingClip) {
        if (dragCurrentTrack >= 0 && dragCurrentTrack != dragTrackIdx
            && dragTrackIdx >= 0 && dragClipIdx >= 0)
        {
            auto& clips = trackManager.getTrack(dragTrackIdx).clips;
            if (dragClipIdx < (int)clips.size())
            {
                double newRegionStart = clips[dragClipIdx]->regionStart;
                trackManager.moveClip(dragTrackIdx, dragClipIdx, dragCurrentTrack, newRegionStart);
            }
            isDraggingClip = false; dragTrackIdx = dragClipIdx = -1; dragCurrentTrack = -1;
            trackManager.sendChangeMessage(); repaint(); return;
        }

        if (undoManager && dragTrackIdx >= 0 && dragClipIdx >= 0)
        {
            auto& clips = trackManager.getTrack(dragTrackIdx).clips;
            if (dragClipIdx < (int)clips.size())
            {
                double newStart = clips[dragClipIdx]->regionStart;
                double oldStart = dragStartRegionStart;
                if (std::abs(newStart - oldStart) > 0.001)
                {
                    struct ClipMoveAction : public juce::UndoableAction
                    {
                        TrackManager& tm; int ti, ci; double oldPos, newPos;
                        ClipMoveAction(TrackManager& t, int ti_, int ci_, double o, double n)
                            : tm(t), ti(ti_), ci(ci_), oldPos(o), newPos(n) {}
                        bool perform() override {
                            if (ti < tm.getNumTracks() && ci < (int)tm.getTrack(ti).clips.size()) {
                                tm.getTrack(ti).clips[ci]->regionStart = newPos;
                                tm.updateCrossfades(ti); tm.sendChangeMessage();
                            } return true;
                        }
                        bool undo() override {
                            if (ti < tm.getNumTracks() && ci < (int)tm.getTrack(ti).clips.size()) {
                                tm.getTrack(ti).clips[ci]->regionStart = oldPos;
                                tm.updateCrossfades(ti); tm.sendChangeMessage();
                            } return true;
                        }
                        int getSizeInUnits() override { return 1; }
                    };
                    undoManager->perform(
                        new ClipMoveAction(trackManager, dragTrackIdx, dragClipIdx, oldStart, newStart),
                        "Move Clip");
                }
            }
        }
        trackManager.updateCrossfades(dragTrackIdx);
        isDraggingClip = false; dragTrackIdx = dragClipIdx = -1; dragCurrentTrack = -1;
        trackManager.sendChangeMessage(); repaint();
    }
}

bool TimelineComponent::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (auto& f : files) {
        auto ext = juce::File(f).getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".mp3" || ext == ".aiff"
            || ext == ".flac" || ext == ".ogg" || ext == ".aif") return true;
    }
    return false;
}
void TimelineComponent::fileDragEnter(const juce::StringArray&, int x, int y)
    { isDraggingFile = true; dragHoverTrack = getTrackAtY(y); dragHoverX = x; repaint(); }
void TimelineComponent::fileDragMove(const juce::StringArray&, int x, int y)
{
    int n = getTrackAtY(y);
    bool changed = (n != dragHoverTrack) || (x != dragHoverX);
    dragHoverTrack = n;
    dragHoverX     = x;
    if (changed) repaint();
}
void TimelineComponent::fileDragExit(const juce::StringArray&)
    { isDraggingFile = false; dragHoverTrack = -1; dragHoverX = -1; repaint(); }
void TimelineComponent::filesDropped(const juce::StringArray& files, int x, int y)
{
    isDraggingFile = false;
    int ti = getTrackAtY(y);
    if (ti >= 0 && files.size() > 0) {
        double rs = juce::jmax(0.0, xToSeconds(x));
        if (!trackManager.loadAudioFile(ti, juce::File(files[0]), rs))
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::WarningIcon,
                "Load Error", "Could not load:\n" + files[0]);
    }
    dragHoverTrack = -1; dragHoverX = -1; repaint();
}

void TimelineComponent::changeListenerCallback(juce::ChangeBroadcaster*)
{
    updateVScrollBar();
    repaint();
}

void TimelineComponent::setPlayPosition(double pos)
{
    playPosition = juce::jlimit(0.0, 1.0, pos);
    double playSecs = playPosition * TIMELINE_DURATION;
    if (playSecs > scrollOffsetSecs + visibleDuration * 0.95)
        scrollOffsetSecs = playSecs - visibleDuration * 0.1;
    else if (playSecs < scrollOffsetSecs)
        scrollOffsetSecs = juce::jmax(0.0, playSecs - visibleDuration * 0.1);
    clampScroll(); updateScrollBar(); repaint();
}
