cmake_minimum_required(VERSION 3.22)
project(BrunoEQ VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(BrunoEQ
    COMPANY_NAME "Bruno Teixeira"
    BUNDLE_ID "com.brunoteixeira.brunoeq"
    PLUGIN_MANUFACTURER_CODE BTei
    PLUGIN_CODE BrEQ
    FORMATS VST3 Standalone
    PRODUCT_NAME "Bruno EQ"
    DESCRIPTION "Three-band equalizer with a live spectrum display")

juce_generate_juce_header(BrunoEQ)
target_sources(BrunoEQ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)
target_compile_features(BrunoEQ PRIVATE cxx_std_17)
target_compile_definitions(BrunoEQ PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BrunoEQ PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
