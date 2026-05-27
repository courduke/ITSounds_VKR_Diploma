#pragma once
#include <JuceHeader.h>
#include "ITSoundsLookAndFeel.h"
#include "TrackManager.h"
#include "ProjectManager.h"
#include "TrackHeaderComponent.h"
#include "TimelineComponent.h"
#include "DSPPanelComponent.h"
#include "CustomMenuBar.h"
#include "UserManualWindow.h"

class MainWindow : public juce::DocumentWindow,
                   public juce::MenuBarModel,
                   public juce::ApplicationCommandTarget,
                   public juce::Timer
{
public:
    explicit MainWindow(const juce::String& name);
    ~MainWindow() override;

    void closeButtonPressed() override;
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu   getMenuForIndex(int idx, const juce::String& name) override;
    void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;
    void timerCallback() override;

    juce::ApplicationCommandTarget* getNextCommandTarget() override { return nullptr; }
    void getAllCommands(juce::Array<juce::CommandID>&) override {}
    void getCommandInfo(juce::CommandID, juce::ApplicationCommandInfo&) override {}
    bool perform(const juce::ApplicationCommandTarget::InvocationInfo&) override { return false; }

private:
    std::unique_ptr<ITSoundsLookAndFeel> lookAndFeel;
    std::unique_ptr<TrackManager>        trackManager;
    std::unique_ptr<ProjectManager>      projectManager;

    class ContentComponent;
    std::unique_ptr<ContentComponent> content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
};

class MainWindow::ContentComponent : public juce::Component,
                                     public juce::MenuBarModel
{
public:
    ContentComponent(TrackManager& tm, ProjectManager& pm);
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu   getMenuForIndex(int idx, const juce::String& name) override;
    void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

    void startPlayback();
    void stopPlayback();
    void pausePlayback();
    void togglePlayback();
    bool isPlaying() const { return playing; }
    void syncPlayhead();

    void newProject();
    void openProject();
    void saveProject();
    void saveProjectAs();
    void importAudioFile();
    void exportToWAV();

    TrackManager&   getTrackManager()   { return trackManager; }
    ProjectManager& getProjectManager() { return projectManager; }

private:
    TrackManager&   trackManager;
    ProjectManager& projectManager;

    bool   playing        = false;
    double playPos        = 0.0;
    double playStartPos   = 0.0;
    bool   returnToStart  = false;

    bool showDSPPanel     = true;
    bool showTrackHeaders = true;

    juce::UndoManager undoManager;

    std::unique_ptr<TrackHeaderComponent> trackHeaders;
    std::unique_ptr<TimelineComponent>    timeline;
    std::unique_ptr<DSPPanelComponent>    dspPanel;

    std::unique_ptr<juce::TextButton> btnScissors;
    std::unique_ptr<juce::TextButton> btnPlay;
    std::unique_ptr<juce::TextButton> btnStop;
    std::unique_ptr<juce::Label>      lblTime;
    std::unique_ptr<juce::Label>      lblBpm;

    std::unique_ptr<juce::Label>      lblZoom;
    std::unique_ptr<juce::TextButton> btnZoomIn;
    std::unique_ptr<juce::TextButton> btnZoomOut;
    std::unique_ptr<juce::TextButton> btnZoomReset;

    std::unique_ptr<juce::TextButton> btnSnap;
    std::unique_ptr<juce::TextButton> btnMetronome;

    std::unique_ptr<juce::Slider>     slMasterVol;
    std::unique_ptr<juce::Label>      lblMasterVol;
    std::unique_ptr<juce::Label>      lblVolTitle;
    std::unique_ptr<juce::Label>      lblStatus;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<CustomMenuBar>    menuBar;

    void buildToolbar();
    void updateTimeDisplay();
    void applyZoom(double newVisibleDuration);
    void applyBPM(double bpm);

    static const int MENUBAR_H   = CustomMenuBar::BAR_H;
    static const int TOOLBAR_H   = 54;
    static const int STATUSBAR_H = 22;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ContentComponent)
};
