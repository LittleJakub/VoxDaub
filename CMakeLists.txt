cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")

project(BleuVox VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

set(BLEU_SOURCES
    Source/DSP.cpp
    Source/Effects.cpp
    Source/Theme.cpp
    Source/Canvas.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

juce_add_plugin(BleuVox
    COMPANY_NAME "skinboy.pro"
    COMPANY_WEBSITE "https://skinboy.pro"
    BUNDLE_ID "pro.skinboy.bleuvox"
    PLUGIN_MANUFACTURER_CODE Skbp
    PLUGIN_CODE Blvx
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "Bleu Vox"
    DESCRIPTION "Paint vocal effects over a take and export them as stems"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(BleuVox PRIVATE ${BLEU_SOURCES})

target_compile_definitions(BleuVox PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(BleuVox
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline test harness: renders every brush, exports stems, round-trips state and snapshots the UI.
option(BLEU_BUILD_TESTS "Build the Bleu Vox test harness" ON)
if(BLEU_BUILD_TESTS)
    juce_add_console_app(BleuVoxTests PRODUCT_NAME "BleuVoxTests")
    target_sources(BleuVoxTests PRIVATE Tests/TestMain.cpp ${BLEU_SOURCES})
    target_include_directories(BleuVoxTests PRIVATE Source)
    target_compile_definitions(BleuVoxTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="Bleu Vox"
        JucePlugin_VersionString="1.0.0"
        JucePlugin_IsSynth=0
        JucePlugin_WantsMidiInput=0
        JucePlugin_ProducesMidiOutput=0
        JucePlugin_IsMidiEffect=0
        JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(BleuVoxTests PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()
