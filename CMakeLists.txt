cmake_minimum_required(VERSION 3.22)
project(DubstepMIDIGenerator VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Must be set before project() — but project() is already above, so set cache vars
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

# ── Fetch JUCE ─────────────────────────────────────────────────
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# ── Plugin target ───────────────────────────────────────────────
juce_add_plugin(DubstepMIDIGenerator
    COMPANY_NAME            "WOLLER"
    PLUGIN_MANUFACTURER_CODE Wolr
    PLUGIN_CODE              Dbmg
    FORMATS                  VST3
    PRODUCT_NAME             "Dubstep MIDI Generator"
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        TRUE
    IS_MIDI_EFFECT           TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD  FALSE)

target_sources(DubstepMIDIGenerator PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(DubstepMIDIGenerator PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DubstepMIDIGenerator PRIVATE
    juce::juce_audio_utils
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags)
