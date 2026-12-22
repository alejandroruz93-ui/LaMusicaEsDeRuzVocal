cmake_minimum_required(VERSION 3.22)
project(LaMusicaEsDeRuzVocal VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.18-security
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LaMusicaEsDeRuzVocal
    COMPANY_NAME                "LaMusicaEsDeRuz"
    PRODUCT_NAME                "LaMusicaEsDeRuzVocal"
    PLUGIN_MANUFACTURER_CODE    Ruzv
    PLUGIN_CODE                 Lmrv
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             Fx
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(LaMusicaEsDeRuzVocal PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(LaMusicaEsDeRuzVocal PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(LaMusicaEsDeRuzVocal
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
