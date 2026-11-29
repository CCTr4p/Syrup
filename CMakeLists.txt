cmake_minimum_required(VERSION 3.22)
project(Syrup VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(SYRUP_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SYRUP_FORMATS AU)
endif()

juce_add_plugin(Syrup
    COMPANY_NAME "Syrup Audio"
    PLUGIN_MANUFACTURER_CODE Syrp
    PLUGIN_CODE Syr1
    FORMATS ${SYRUP_FORMATS}
    PRODUCT_NAME "Syrup"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Syrup PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Syrup PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Syrup PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Standalone DSP tests (no JUCE needed): cmake --build . --target syrup_tests
add_executable(syrup_tests tests/test_chain.cpp)
set_target_properties(syrup_tests PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_compile_features(syrup_tests PRIVATE cxx_std_17)
target_compile_definitions(syrup_tests PRIVATE _USE_MATH_DEFINES)
