# =============================================================================
#  Blind - a "mix by ear" tone-shaping plugin (VST3, Windows x64)
#
#  This file downloads JUCE 8 automatically the first time you configure the
#  project, so you never have to download JUCE yourself.
# =============================================================================
cmake_minimum_required(VERSION 3.22)

project(Blind VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Link the Visual C++ runtime statically, so the plugin works on any Windows PC
# without needing the "Visual C++ Redistributable" installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# -----------------------------------------------------------------------------
#  Fetch JUCE 8 (a plain .zip download - Git is not required)
# -----------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    JUCE
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.15.zip
)
FetchContent_MakeAvailable(JUCE)

# -----------------------------------------------------------------------------
#  The plugin itself
# -----------------------------------------------------------------------------
juce_add_plugin(Blind
    COMPANY_NAME                "Blind Audio"
    PRODUCT_NAME                "Blind"
    BUNDLE_ID                   "com.blindaudio.blind"
    PLUGIN_MANUFACTURER_CODE    Blau
    PLUGIN_CODE                 Blnd
    FORMATS                     VST3
    VST3_CATEGORIES             Fx EQ Dynamics
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

# The hand-written font (Patrick Hand, SIL Open Font License) is compiled
# into the plugin so it looks the same on every computer.
juce_add_binary_data(BlindData
    SOURCES Resources/PatrickHand-Regular.ttf)
set_target_properties(BlindData PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(Blind PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(Blind PRIVATE Source)

target_compile_definitions(Blind PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Blind
    PRIVATE
        BlindData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
