cmake_minimum_required(VERSION 3.22)
project(Knuckleball VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory($ENV{HOME}/Desktop/JUCE JUCE_build)

juce_add_plugin(Knuckleball
    COMPANY_NAME            "KnuckleballAudio"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Knkb
    PLUGIN_CODE             Knk1
    FORMATS                 AU VST3
    PRODUCT_NAME            "Knuckleball"
)

target_sources(Knuckleball PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(Knuckleball PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_include_directories(Knuckleball PRIVATE
    $ENV{HOME}/Desktop/JUCE/modules
)

target_link_libraries(Knuckleball
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
