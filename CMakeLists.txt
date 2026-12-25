cmake_minimum_required(VERSION 3.22)
project(ReverbPerc VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ReverbPerc
  COMPANY_NAME "Jezoar Martinez"
  PLUGIN_MANUFACTURER_CODE Jzmr
  PLUGIN_CODE Rvpc
  FORMATS VST3 Standalone
  PRODUCT_NAME "Reverb Perc"
  PLUGIN_NAME "Reverb Perc."
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Fx Reverb)

juce_add_binary_data(Assets SOURCES
  Assets/background.png Assets/icon0.png Assets/icon1.png Assets/icon2.png Assets/icon3.png
  Assets/icon4.png Assets/icon5.png Assets/icon6.png Assets/icon7.png)

target_sources(ReverbPerc PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(ReverbPerc PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ReverbPerc
  PRIVATE Assets juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
