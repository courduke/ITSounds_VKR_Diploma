#include "MainWindow.h"

MainWindow::MainWindow(const juce::String& name)
    : DocumentWindow(name, Colors::bg0, DocumentWindow::allButtons)
{
    lookAndFeel = std::make_unique<ITSoundsLookAndFeel>();
    juce::LookAndFeel::setDefaultLookAndFeel(lookAndFeel.get());
    trackManager = std::make_unique<TrackManager>();
    projectManager = std::make_unique<ProjectManager>(*trackManager);
    content = std::make_unique<ContentComponent>(*trackManager, *projectManager);
    setContentOwned(content.release(), false);
    setUsingNativeTitleBar(true);
    setResizable(true, false);
    centreWithSize(1280, 720);
    setVisible(true);
    setFullScreen(true);
    projectManager->newProject();
    startTimer(16);
}

MainWindow::~MainWindow()
{
    stopTimer();

    setMenuBar(nullptr);

    clearContentComponent();

    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);

}

void MainWindow::closeButtonPressed()
{
    juce::JUCEApplication::getInstance()->systemRequestedQuit();
}

juce::StringArray MainWindow::getMenuBarNames()
{
    return { "File", "Edit", "View", "Track", "Effects", "Help" };
}

juce::PopupMenu MainWindow::getMenuForIndex(int idx, const juce::String&)
{
    juce::PopupMenu menu;
    if (idx == 0) {
        menu.addItem(1, "New Project"); menu.addItem(2, "Open...");
        menu.addSeparator();
        menu.addItem(3, "Save"); menu.addItem(4, "Save As...");
        menu.addSeparator();
        menu.addItem(5, "Import Audio...");
        menu.addSeparator();
        menu.addItem(99, "Exit");
    }
    else if (idx == 3) {
        menu.addItem(20, "Add Track");
    }
    return menu;
}

void MainWindow::menuItemSelected(int id, int)
{
    auto* c = dynamic_cast<ContentComponent*>(getContentComponent());
    if (!c) return;
    switch (id) {
    case 1:  c->newProject();      break;
    case 2:  c->openProject();     break;
    case 3:  c->saveProject();     break;
    case 4:  c->saveProjectAs();   break;
    case 5:  c->importAudioFile(); break;
    case 6:  c->exportToWAV();     break;
    case 20: c->getTrackManager().addTrack("New Track"); break;
    case 99: juce::JUCEApplication::getInstance()->systemRequestedQuit(); break;
    default: break;
    }
}

void MainWindow::timerCallback()
{
    auto* c = dynamic_cast<ContentComponent*>(getContentComponent());
    if (c && c->isPlaying()) c->syncPlayhead();
}


juce::StringArray MainWindow::ContentComponent::getMenuBarNames()
{
    return { "File", "Edit", "View", "Track", "Effects", "Help" };
}

juce::PopupMenu MainWindow::ContentComponent::getMenuForIndex(int idx, const juce::String&)
{
    juce::PopupMenu menu;
    if (idx == 0) {
        menu.addItem(1, "New Project"); menu.addItem(2, "Open...");
        menu.addSeparator();
        menu.addItem(3, "Save"); menu.addItem(4, "Save As...");
        menu.addSeparator();
        menu.addItem(5, "Import Audio...");
        menu.addItem(6, "Export to WAV...");
        menu.addSeparator();
        menu.addItem(99, "Exit");
    }
    else if (idx == 1)
    {
        menu.addItem(101, "Undo", undoManager.canUndo());
        menu.addItem(102, "Redo", undoManager.canRedo());
        menu.addSeparator();
        menu.addItem(103, "Delete Selected",
            timeline->getSelectedClipIdx() >= 0);
        menu.addItem(106, "Duplicate Clip  Ctrl+D",
            timeline->getSelectedClipIdx() >= 0);
        menu.addItem(105, "Duplicate Track  Ctrl+Shift+D",
            trackManager.getNumTracks() > 0);
        menu.addSeparator();
        menu.addItem(104, "Return to start on pause",
            true, returnToStart);
    }
    else if (idx == 2)
    {
        menu.addItem(201, "Show/Hide DSP Panel", true, showDSPPanel);
        menu.addItem(202, "Show/Hide Track Headers", true, showTrackHeaders);
    }
    else if (idx == 3)
    {
        menu.addItem(20, "Add Track");
    }
    else if (idx == 4)
    {
        int sel = dspPanel->getSelectedTrack();
        bool hasTrack   = sel >= 0 && sel < trackManager.getNumTracks();
        bool hasEffects = hasTrack && !trackManager.getTrack(sel).getEffectChain().empty();
        bool bypassed   = hasTrack && trackManager.isAllBypassed(sel);

        menu.addItem(401, "Bypass All Effects", hasEffects, bypassed);
        menu.addSeparator();
        menu.addItem(402, "Remove All Effects", hasEffects);
    }
    else if (idx == 5)
    {
        menu.addItem(501, "User Manual");
    }
    return menu;
}

void MainWindow::ContentComponent::menuItemSelected(int id, int)
{
    switch (id)
    {
    case 1:   newProject();      break;
    case 2:   openProject();     break;
    case 3:   saveProject();     break;
    case 4:   saveProjectAs();   break;
    case 5:   importAudioFile(); break;
    case 6:   exportToWAV();    break;
    case 20:  trackManager.addTrack("New Track"); break;
    case 99:  juce::JUCEApplication::getInstance()->systemRequestedQuit(); break;


    case 101: undoManager.undo(); break;
    case 102: undoManager.redo(); break;
    case 103: {
        int ti = timeline->getSelectedTrackIdx();
        int ci = timeline->getSelectedClipIdx();
        if (ti >= 0 && ci >= 0) {
            trackManager.removeClip(ti, ci);
            timeline->clearSelection();
        }
        break;
    }
    case 106: {
        int ti = timeline->getSelectedTrackIdx();
        int ci = timeline->getSelectedClipIdx();
        if (ti >= 0 && ci >= 0) trackManager.duplicateClip(ti, ci);
        break;
    }
    case 105: {
        int ti = timeline->getSelectedTrackIdx();
        if (ti < 0) ti = trackManager.getNumTracks() - 1;
        if (ti >= 0) trackManager.duplicateTrack(ti);
        break;
    }
    case 104:
        returnToStart = !returnToStart;
        lblStatus->setText(
            returnToStart
            ? "Transport: Return to start on pause"
            : "Transport: Continue from pause point",
            juce::dontSendNotification);
        break;


    case 401: {
        int sel = dspPanel->getSelectedTrack();
        if (sel >= 0) {
            bool nowBypassed = !trackManager.isAllBypassed(sel);
            trackManager.setBypassAll(sel, nowBypassed);
            dspPanel->repaint();
        }
        break;
    }
    case 402: {
        int sel = dspPanel->getSelectedTrack();
        if (sel < 0) break;
        juce::AlertWindow::showAsync(
            juce::MessageBoxOptions()
                .withTitle("Remove All Effects")
                .withMessage("Remove all effects from \""
                             + trackManager.getTrack(sel).name + "\"?\n"
                             "This cannot be undone.")
                .withButton("Remove")
                .withButton("Cancel"),
            [this, sel](int result) {
                if (result == 1) {
                    trackManager.removeAllEffects(sel);
                    trackManager.setBypassAll(sel, false);
                }
            });
        break;
    }

    case 501:
        UserManualWindow::show();
        break;


    case 201:
        showDSPPanel = !showDSPPanel;
        dspPanel->setVisible(showDSPPanel);
        resized();
        break;
    case 202:
        showTrackHeaders = !showTrackHeaders;
        trackHeaders->setVisible(showTrackHeaders);
        resized();
        break;

    default: break;
    }
}


MainWindow::ContentComponent::ContentComponent(TrackManager& tm, ProjectManager& pm)
    : trackManager(tm), projectManager(pm)
{
    setOpaque(true);
    setWantsKeyboardFocus(true);

    trackHeaders = std::make_unique<TrackHeaderComponent>(tm);
    addAndMakeVisible(*trackHeaders);

    timeline = std::make_unique<TimelineComponent>(tm);
    timeline->setUndoManager(&undoManager);
    timeline->onSeek = [this](double secs) {
        playPos = secs / TimelineComponent::TIMELINE_DURATION;
        trackManager.seek(secs);
        updateTimeDisplay();
        };
    addAndMakeVisible(*timeline);

    dspPanel = std::make_unique<DSPPanelComponent>(tm);
    addAndMakeVisible(*dspPanel);

    trackHeaders->onTrackSelected = [this](int idx) {
        dspPanel->setSelectedTrack(idx);
        };

    trackHeaders->onVerticalScroll = [this](int px) {
        timeline->setVerticalScrollOffset(px, false);
        };
    timeline->onVerticalScroll = [this](int px) {
        trackHeaders->setVerticalScrollOffset(px);
        };

    buildToolbar();

    menuBar = std::make_unique<CustomMenuBar>(*this);
    addAndMakeVisible(*menuBar);

    double initBPM = projectManager.getState().bpm;
    timeline->setBPM(initBPM);
    trackManager.setMetronomeBPM(initBPM);
}


void MainWindow::ContentComponent::buildToolbar()
{

    btnScissors = std::make_unique<juce::TextButton>(juce::CharPointer_UTF8("\xe2\x9c\x82"));
    btnScissors->setClickingTogglesState(true);
    btnScissors->setColour(juce::TextButton::buttonOnColourId, Colors::accent2);
    btnScissors->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    btnScissors->setColour(juce::TextButton::buttonColourId, Colors::bg3);
    btnScissors->setColour(juce::TextButton::textColourOffId, Colors::text2);
    btnScissors->onClick = [this]() {
        timeline->setToolMode(btnScissors->getToggleState()
            ? TimelineComponent::ToolMode::Scissors
            : TimelineComponent::ToolMode::Select);
        };
    addAndMakeVisible(*btnScissors);

    btnPlay = std::make_unique<juce::TextButton>(juce::String::fromUTF8("\xe2\x96\xb6"));
    btnPlay->setColour(juce::TextButton::buttonColourId, Colors::accent2);
    btnPlay->setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    btnPlay->onClick = [this]() { togglePlayback(); };
    addAndMakeVisible(*btnPlay);

    btnStop = std::make_unique<juce::TextButton>(juce::String::fromUTF8("\xe2\x96\xa0"));
    btnStop->setColour(juce::TextButton::buttonColourId, Colors::bg3);
    btnStop->setColour(juce::TextButton::textColourOffId, Colors::text1);
    btnStop->onClick = [this]() { stopPlayback(); };
    addAndMakeVisible(*btnStop);

    lblTime = std::make_unique<juce::Label>("", "0:00.000");
    lblTime->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 17.0f, juce::Font::bold)));
    lblTime->setColour(juce::Label::textColourId, Colors::accent2);
    lblTime->setColour(juce::Label::backgroundColourId, Colors::bg0);
    lblTime->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*lblTime);

    double initBPM = projectManager.getState().bpm;
    lblBpm = std::make_unique<juce::Label>("", juce::String((int)initBPM) + " BPM");
    lblBpm->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 13.0f, juce::Font::bold)));
    lblBpm->setColour(juce::Label::textColourId, Colors::accent2);
    lblBpm->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    lblBpm->setColour(juce::Label::outlineWhenEditingColourId, Colors::accent2);
    lblBpm->setEditable(false, true);
    lblBpm->setTooltip("Double-click to change BPM (20-300)");
    lblBpm->onTextChange = [this]() {
        int bpm = juce::jlimit(20, 300,
            juce::jmax(1, lblBpm->getText().retainCharacters("0123456789").getIntValue()));
        lblBpm->setText(juce::String(bpm) + " BPM", juce::dontSendNotification);
        applyBPM((double)bpm);
        };
    addAndMakeVisible(*lblBpm);

    lblZoom = std::make_unique<juce::Label>("", "ZOOM");
    lblZoom->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 13.0f, juce::Font::plain)));
    lblZoom->setColour(juce::Label::textColourId, Colors::text2);
    addAndMakeVisible(*lblZoom);

    btnZoomIn = std::make_unique<juce::TextButton>("+");
    btnZoomIn->onClick = [this]() { applyZoom(timeline->getVisibleDuration() * 0.6); };
    addAndMakeVisible(*btnZoomIn);

    btnZoomOut = std::make_unique<juce::TextButton>("-");
    btnZoomOut->onClick = [this]() { applyZoom(timeline->getVisibleDuration() * 1.67); };
    addAndMakeVisible(*btnZoomOut);

    btnZoomReset = std::make_unique<juce::TextButton>("[ ]");
    btnZoomReset->setTooltip("Show full timeline");
    btnZoomReset->onClick = [this]() { applyZoom(TimelineComponent::TIMELINE_DURATION); };
    addAndMakeVisible(*btnZoomReset);

    btnSnap = std::make_unique<juce::TextButton>("SNAP");
    btnSnap->setClickingTogglesState(true);
    btnSnap->setColour(juce::TextButton::buttonOnColourId, Colors::accent2);
    btnSnap->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    btnSnap->setColour(juce::TextButton::buttonColourId, Colors::bg3);
    btnSnap->setColour(juce::TextButton::textColourOffId, Colors::text2);
    btnSnap->setTooltip("Snap clips to beats");
    btnSnap->onClick = [this]() { timeline->setSnapEnabled(btnSnap->getToggleState()); };
    addAndMakeVisible(*btnSnap);

    btnMetronome = std::make_unique<juce::TextButton>("METRO");
    btnMetronome->setClickingTogglesState(true);
    btnMetronome->setColour(juce::TextButton::buttonOnColourId, Colors::accent2);
    btnMetronome->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    btnMetronome->setColour(juce::TextButton::buttonColourId, Colors::bg3);
    btnMetronome->setColour(juce::TextButton::textColourOffId, Colors::text2);
    btnMetronome->setTooltip("Metronome click track");
    btnMetronome->onClick = [this]() {
        trackManager.setMetronomeEnabled(btnMetronome->getToggleState());
        };
    addAndMakeVisible(*btnMetronome);

    lblVolTitle = std::make_unique<juce::Label>("", "MASTER");
    lblVolTitle->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 13.0f, juce::Font::plain)));
    lblVolTitle->setColour(juce::Label::textColourId, Colors::text2);
    addAndMakeVisible(*lblVolTitle);

    slMasterVol = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,
        juce::Slider::NoTextBox);
    slMasterVol->setRange(0.0, 1.0);
    slMasterVol->setValue(0.8);
    slMasterVol->onValueChange = [this]() {
        lblMasterVol->setText(juce::String((int)(slMasterVol->getValue() * 100)),
            juce::dontSendNotification);
        trackManager.setMasterVolume((float)slMasterVol->getValue());
        };
    addAndMakeVisible(*slMasterVol);

    lblMasterVol = std::make_unique<juce::Label>("", "80");
    lblMasterVol->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 13.0f, juce::Font::plain)));
    lblMasterVol->setColour(juce::Label::textColourId, Colors::text2);
    addAndMakeVisible(*lblMasterVol);

    lblStatus = std::make_unique<juce::Label>(
        "", juce::String::fromUTF8("44100 Hz / 32-bit float  |  Buffer: 512 samples  |  WAV \xc2\xb7 Stereo"));
    lblStatus->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 10.0f, juce::Font::plain)));
    lblStatus->setColour(juce::Label::textColourId, Colors::text3);
    addAndMakeVisible(*lblStatus);
}

void MainWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colors::bg0);
    g.setColour(Colors::bg2); g.fillRect(0, MENUBAR_H, getWidth(), TOOLBAR_H);
    g.setColour(Colors::border); g.drawLine(0.f, (float)(MENUBAR_H + TOOLBAR_H), (float)getWidth(), (float)(MENUBAR_H + TOOLBAR_H), 1.0f);
    g.setColour(Colors::bg1); g.fillRect(0, getHeight() - STATUSBAR_H, getWidth(), STATUSBAR_H);
    g.setColour(Colors::border);
    g.drawLine(0.f, (float)(getHeight() - STATUSBAR_H), (float)getWidth(), (float)(getHeight() - STATUSBAR_H), 1.0f);
}

void MainWindow::ContentComponent::resized()
{
    const int TH = TOOLBAR_H, SH = STATUSBAR_H;
    const int BTN_H = 36;
    const int btnY = MENUBAR_H + (TH - BTN_H) / 2;

    menuBar->setBounds(0, 0, getWidth(), MENUBAR_H);

    const int HW = showTrackHeaders ? TrackHeaderComponent::HEADER_W : 0;
    const int DW = showDSPPanel ? DSPPanelComponent::PANEL_W : 0;

    int x = 8;
    auto placeBtn = [&](juce::TextButton& b, int w) {
        b.setBounds(x, btnY, w, BTN_H); x += w + 5;
        };

    placeBtn(*btnScissors, 38); x += 4;
    placeBtn(*btnPlay, 46);
    placeBtn(*btnStop, 38);     x += 8;

    lblTime->setBounds(x, btnY, 120, BTN_H); x += 126;
    lblBpm->setBounds(x, btnY, 84, BTN_H); x += 90;

    x += 4;
    lblZoom->setBounds(x, btnY + 10, 38, 18); x += 40;
    placeBtn(*btnZoomIn, 30); placeBtn(*btnZoomOut, 30); placeBtn(*btnZoomReset, 38);
    x += 6;

    placeBtn(*btnSnap, 56);
    placeBtn(*btnMetronome, 64);

    lblVolTitle->setBounds(getWidth() - 178, btnY + 10, 52, 18);
    slMasterVol->setBounds(getWidth() - 124, btnY + 10, 84, 18);
    lblMasterVol->setBounds(getWidth() - 36, btnY + 10, 28, 18);

    auto mainArea = getLocalBounds().withTrimmedTop(MENUBAR_H + TH).withTrimmedBottom(SH);

    if (showTrackHeaders) {
        trackHeaders->setBounds(mainArea.withWidth(HW));
        trackHeaders->setVisible(true);
    }
    else {
        trackHeaders->setVisible(false);
    }

    if (showDSPPanel) {
        dspPanel->setBounds(mainArea.withLeft(mainArea.getRight() - DW));
        dspPanel->setVisible(true);
    }
    else {
        dspPanel->setVisible(false);
    }

    timeline->setBounds(mainArea.withLeft(HW).withRight(mainArea.getRight() - DW));

    lblStatus->setBounds(8, getHeight() - SH, getWidth() - 16, SH);
}

bool MainWindow::ContentComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
    {
        togglePlayback(); return true;
    }

    if (key == juce::KeyPress('z', juce::ModifierKeys::ctrlModifier, 0))
    {
        undoManager.undo(); return true;
    }

    if (key == juce::KeyPress('y', juce::ModifierKeys::ctrlModifier, 0))
    {
        undoManager.redo(); return true;
    }

    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        int ti = timeline->getSelectedTrackIdx();
        int ci = timeline->getSelectedClipIdx();
        if (ti >= 0 && ci >= 0) {
            trackManager.removeClip(ti, ci);
            timeline->clearSelection();
            return true;
        }
    }

    if (key == juce::KeyPress('d', juce::ModifierKeys::ctrlModifier, 0))
    {
        int ti = timeline->getSelectedTrackIdx();
        int ci = timeline->getSelectedClipIdx();
        if (ti >= 0 && ci >= 0)
            trackManager.duplicateClip(ti, ci);
        return true;
    }

    if (key == juce::KeyPress('d', juce::ModifierKeys::ctrlModifier
        | juce::ModifierKeys::shiftModifier, 0))
    {
        int ti = timeline->getSelectedTrackIdx();
        if (ti < 0) ti = trackManager.getNumTracks() - 1;
        if (ti >= 0) trackManager.duplicateTrack(ti);
        return true;
    }

    if (key == juce::KeyPress('c', juce::ModifierKeys::noModifiers, 0))
    {
        bool newState = !btnScissors->getToggleState();
        btnScissors->setToggleState(newState, juce::sendNotification);
        return true;
    }
    return false;
}

void MainWindow::ContentComponent::applyZoom(double dur)
{
    timeline->setVisibleDuration(dur);
}

void MainWindow::ContentComponent::applyBPM(double bpm)
{
    projectManager.getState().bpm = bpm;
    timeline->setBPM(bpm);
    trackManager.setMetronomeBPM(bpm);
}

void MainWindow::ContentComponent::togglePlayback()
{
    if (playing) pausePlayback(); else startPlayback();
}

void MainWindow::ContentComponent::startPlayback()
{
    playing = true;
    playStartPos = playPos;
    trackManager.play(playPos * TimelineComponent::TIMELINE_DURATION);
    btnPlay->setButtonText("||");
    btnPlay->setColour(juce::TextButton::buttonColourId, Colors::accent2);
}

void MainWindow::ContentComponent::pausePlayback()
{
    playing = false;
    trackManager.pause();
    btnPlay->setButtonText(juce::String::fromUTF8("\xe2\x96\xb6"));
    btnPlay->setColour(juce::TextButton::buttonColourId, Colors::accent2);

    if (returnToStart)
    {

        playPos = playStartPos;
        double secs = playPos * TimelineComponent::TIMELINE_DURATION;
        trackManager.seek(secs);
        timeline->setPlayPosition(playPos);
        updateTimeDisplay();
    }

}

void MainWindow::ContentComponent::stopPlayback()
{
    playing = false;
    trackManager.stop();
    playPos = 0.0;
    timeline->setPlayPosition(0.0);
    btnPlay->setButtonText(juce::String::fromUTF8("\xe2\x96\xb6"));
    btnPlay->setColour(juce::TextButton::buttonColourId, Colors::accent2);
    updateTimeDisplay();
}

void MainWindow::ContentComponent::syncPlayhead()
{
    double currentSecs = trackManager.getCurrentPosition();
    playPos = currentSecs / TimelineComponent::TIMELINE_DURATION;
    if (playPos >= 1.0) { stopPlayback(); return; }
    trackManager.updateClips(currentSecs);
    timeline->setPlayPosition(playPos);
    updateTimeDisplay();
}

void MainWindow::ContentComponent::updateTimeDisplay()
{
    double t = playPos * TimelineComponent::TIMELINE_DURATION;
    int mn = (int)(t / 60), sc = (int)std::fmod(t, 60.0), ms = (int)(std::fmod(t, 1.0) * 1000.0);
    lblTime->setText(juce::String(mn) + ":" +
        (sc < 10 ? "0" : "") + juce::String(sc) + "." +
        (ms < 100 ? "0" : "") + (ms < 10 ? "0" : "") + juce::String(ms),
        juce::dontSendNotification);
}

void MainWindow::ContentComponent::newProject()
{
    projectManager.newProject(); stopPlayback();
    applyBPM(projectManager.getState().bpm);
    lblBpm->setText(juce::String((int)projectManager.getState().bpm) + " BPM",
        juce::dontSendNotification);
    undoManager.clearUndoHistory();
}

void MainWindow::ContentComponent::openProject()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Open ITSounds Project",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.itsounds");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc) {
            auto r = fc.getResult();
            if (!r.existsAsFile()) return;
            if (!projectManager.loadProject(r)) {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::WarningIcon, "Error", "Could not open project.", "OK");
                return;
            }
            double bpm = projectManager.getState().bpm;
            applyBPM(bpm);
            lblBpm->setText(juce::String((int)bpm) + " BPM", juce::dontSendNotification);
            undoManager.clearUndoHistory();
        });
}

void MainWindow::ContentComponent::saveProject()
{
    if (projectManager.getLastFile().existsAsFile())
        projectManager.saveProject(projectManager.getLastFile());
    else saveProjectAs();
}

void MainWindow::ContentComponent::saveProjectAs()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Save Project",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.itsounds");
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc) {
            auto r = fc.getResult();
            if (r != juce::File{} && !projectManager.saveProject(r.withFileExtension(".itsounds")))
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::WarningIcon, "Error", "Could not save project.", "OK");
        });
}

void MainWindow::ContentComponent::importAudioFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Import Audio File",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.mp3;*.aiff;*.flac;*.ogg;*.aif");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc) {
            auto r = fc.getResult();
            if (!r.existsAsFile()) return;
            int target = 0;
            for (int i = 0; i < trackManager.getNumTracks(); ++i)
                if (!trackManager.getTrack(i).hasAudio()) { target = i; break; }
            if (!trackManager.loadAudioFile(target, r, 0.0))
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::WarningIcon, "Error", "Could not load audio.", "OK");
        });
}

void MainWindow::ContentComponent::exportToWAV()
{
    bool hasSel = timeline && timeline->getHasSelection()
        && timeline->getSelectionEnd() > timeline->getSelectionStart();

    auto doExport = [this, hasSel](bool useSelection) {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Export to WAV",
            juce::File::getSpecialLocation(juce::File::userMusicDirectory)
            .getChildFile("export.wav"),
            "*.wav");
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode |
            juce::FileBrowserComponent::warnAboutOverwriting,
            [this, useSelection](const juce::FileChooser& fc) {
                auto f = fc.getResult();
                if (f == juce::File()) return;

                double start = -1, end = -1;
                if (useSelection && timeline) {
                    start = timeline->getSelectionStart();
                    end = timeline->getSelectionEnd();
                }

                bool ok = trackManager.exportToWAV(f, start, end);
                if (ok)
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::MessageBoxIconType::InfoIcon,
                        "Export complete",
                        "Saved to:\n" + f.getFullPathName(), "OK");
                else
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::MessageBoxIconType::WarningIcon,
                        "Export failed",
                        "Could not write file.", "OK");
            });
        };

    if (hasSel) {
        juce::AlertWindow::showAsync(
            juce::MessageBoxOptions()
            .withTitle("Export to WAV")
            .withMessage("What to export?")
            .withButton("Selection only")
            .withButton("Full project"),
            [doExport](int result) { doExport(result == 1); });
    }
    else {
        doExport(false);
    }
}

