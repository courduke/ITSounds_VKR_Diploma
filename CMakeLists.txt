cmake_minimum_required(VERSION 3.22)
project(ITSounds VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(../JUCE JUCE_build)

juce_add_gui_app(ITSounds
    PRODUCT_NAME "ITSounds"
    COMPANY_NAME "NSTU"
    BUNDLE_ID "ru.nstu.itsounds"
)

target_sources(ITSounds PRIVATE
    Source/Main.cpp
    Source/MainWindow.cpp
    Source/ITSoundsLookAndFeel.cpp
    Source/TrackManager.cpp
    Source/TrackHeaderComponent.cpp
    Source/TimelineComponent.cpp
    Source/DSPPanelComponent.cpp
    Source/ProjectManager.cpp
    
    
)

juce_generate_juce_header(ITSounds)

target_compile_options(ITSounds PRIVATE /utf-8)

target_compile_definitions(ITSounds PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:ITSounds,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:ITSounds,JUCE_VERSION>"
    JUCE_USE_MP3AUDIOFORMAT=1
)

target_link_libraries(ITSounds PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_dsp
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
