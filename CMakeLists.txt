cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
project(RADAR VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
add_subdirectory(ext/JUCE)

juce_add_binary_data(IRData SOURCES assets/impulse_dubna.wav assets/impulse_narofominsk.wav)
set_target_properties(IRData PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(RADAR
  COMPANY_NAME "ferluht"
  PLUGIN_MANUFACTURER_CODE Frlt
  PLUGIN_CODE Rdar
  FORMATS ${FORMATS}
  PRODUCT_NAME "RADAR"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx Reverb)

target_sources(RADAR PRIVATE
  Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Plate.cpp)
target_compile_definitions(RADAR PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(RADAR PRIVATE IRData
  juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
