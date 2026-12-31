cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")

project(VoxDaub VERSION 1.1.3 LANGUAGES C CXX)

set(VOXDAUB_ICONS "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons")

option(VOXDAUB_COPY_PLUGIN "Copy the built plug-in into the system VST3 folder" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

set(VOXDAUB_SOURCES
    Source/DSP.cpp
    Source/Effects.cpp
    Source/Theme.cpp
    Source/Canvas.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

juce_add_plugin(VoxDaub
    COMPANY_NAME "VoxDaub"
    COMPANY_WEBSITE "https://github.com/LittleJakub/VoxDaub"
    BUNDLE_ID "com.voxdaub.voxdaub"
    PLUGIN_MANUFACTURER_CODE Vxdb
    PLUGIN_CODE Vxda
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "VoxDaub"
    DESCRIPTION "Paint vocal effects over a take and export them as stems"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect
    ICON_BIG "${VOXDAUB_ICONS}/voxdaub-512.png"
    ICON_SMALL "${VOXDAUB_ICONS}/voxdaub-64.png"
    COPY_PLUGIN_AFTER_BUILD ${VOXDAUB_COPY_PLUGIN})

target_sources(VoxDaub PRIVATE ${VOXDAUB_SOURCES})

target_compile_definitions(VoxDaub PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(VoxDaub
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline test harness: renders every brush, exports stems, round-trips state and snapshots the UI.
option(VOXDAUB_BUILD_TESTS "Build the VoxDaub test harness" ON)
if(VOXDAUB_BUILD_TESTS)
    juce_add_console_app(VoxDaubTests PRODUCT_NAME "VoxDaubTests")
    target_sources(VoxDaubTests PRIVATE Tests/TestMain.cpp ${VOXDAUB_SOURCES})
    target_include_directories(VoxDaubTests PRIVATE Source)
    target_compile_definitions(VoxDaubTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="VoxDaub"
        JucePlugin_VersionString="1.1.3"
        JucePlugin_IsSynth=0
        JucePlugin_WantsMidiInput=0
        JucePlugin_ProducesMidiOutput=0
        JucePlugin_IsMidiEffect=0
        JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(VoxDaubTests PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()
