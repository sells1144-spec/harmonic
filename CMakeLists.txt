cmake_minimum_required(VERSION 3.22)
project(HMPS VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.13
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(HMPS
    PRODUCT_NAME "HMPS"
    COMPANY_NAME "HMPS Audio"
    PLUGIN_MANUFACTURER_CODE Hmps
    PLUGIN_CODE Hm01
    FORMATS VST3
    VST3_CATEGORIES Fx Distortion
    IS_SYNTH FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(HMPS PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(HMPS PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(HMPS
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
