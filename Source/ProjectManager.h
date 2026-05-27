#pragma once
#include <JuceHeader.h>
#include "TrackManager.h"

struct ProjectState
{
    juce::String projectName = "Untitled Project";
    double       bpm         = 120.0;
    int          timeSigNum  = 4;
    int          timeSigDen  = 4;
    int          sampleRate  = 44100;
    int          bitDepth    = 32;
};

class ProjectManager
{
public:
    explicit ProjectManager(TrackManager& tm);

    bool saveProject(const juce::File& file);
    bool loadProject(const juce::File& file);

    void newProject();

    const ProjectState& getState() const { return state; }
    ProjectState&       getState()       { return state; }

    bool hasUnsavedChanges() const { return unsaved; }
    void markDirty()               { unsaved = true; }
    void markClean()               { unsaved = false; }

    juce::File getLastFile() const { return lastFile; }

private:
    TrackManager& trackManager;
    ProjectState  state;
    juce::File    lastFile;
    bool          unsaved = false;

    juce::var serializeTrack(const Track& t, int trackIdx);
};
