cmake_minimum_required(VERSION 3.22)

# Keep binaries compatible with the user's macOS 14.2 host; set before project()
# so CMake uses this deployment target while initializing the Apple toolchain.
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(PimpMyCut VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(vendor/JUCE)

juce_add_binary_data(PimpMyCutAssets SOURCES assets/pimpmycutportrait.jpg)

juce_add_plugin(PimpMyCut
    PRODUCT_NAME "Pimp my Cut"
    COMPANY_NAME "Religare Audio"
    BUNDLE_ID com.religareaudio.pimpmycut
    PLUGIN_MANUFACTURER_CODE Rlga
    PLUGIN_CODE Pmct
    FORMATS AU VST3 Standalone
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(PimpMyCut PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/dsp/BBCutter.cpp
    src/dsp/BitCrusher.cpp
    src/dsp/Comb.cpp
    src/dsp/DelayLine.cpp
    src/dsp/FirstOrderLowpass.cpp
)

target_compile_definitions(PimpMyCut PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(PimpMyCut
    PRIVATE
        juce::juce_audio_utils
        PimpMyCutAssets
    PUBLIC
        juce::juce_recommended_config_flags
)

enable_testing()

add_executable(KernelSilenceTest
    tests/KernelSilenceTest.cpp
    src/dsp/BBCutter.cpp
    src/dsp/BitCrusher.cpp
    src/dsp/Comb.cpp
    src/dsp/DelayLine.cpp
    src/dsp/FirstOrderLowpass.cpp
)
target_include_directories(KernelSilenceTest PRIVATE src/dsp)

add_test(NAME KernelSilenceTest COMMAND KernelSilenceTest)
