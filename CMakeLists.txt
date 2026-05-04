cmake_minimum_required(VERSION 3.22)
project(Knuckleball VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(COPY_AFTER_BUILD "Copy plugin to system directory after build" ON)
option(BUILD_AAX        "Build AAX format (requires AAX SDK)"         OFF)

# Use local JUCE on dev machines, FetchContent on CI
if(EXISTS "$ENV{HOME}/Desktop/JUCE")
    add_subdirectory($ENV{HOME}/Desktop/JUCE JUCE_build)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.12)
    FetchContent_MakeAvailable(JUCE)
endif()

set(PLUGIN_FORMATS AU VST3)
if(BUILD_AAX)
    set(AAX_SDK_PATH $ENV{HOME}/Desktop/aax-sdk-2-9-0)
    list(APPEND PLUGIN_FORMATS AAX)
endif()

juce_add_plugin(Knuckleball
    COMPANY_NAME            "KnuckleballAudio"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${COPY_AFTER_BUILD}
    PLUGIN_MANUFACTURER_CODE Knkb
    PLUGIN_CODE             Knk1
    FORMATS                 ${PLUGIN_FORMATS}
    AAX_SDK_PATH            "${AAX_SDK_PATH}"
    PRODUCT_NAME            "Knuckleball"
)

target_sources(Knuckleball PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PixelLookAndFeel.cpp
    Source/PixelSprites.cpp
    Source/TransientDetector.cpp
    Source/PitchCurveShaper.cpp
    Source/KnuckleballMode.cpp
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
