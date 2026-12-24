cmake_minimum_required(VERSION 3.22)
project(Lila VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
set(LILA_JUCE_PATH "" CACHE PATH "Optional local JUCE source checkout")
if(LILA_JUCE_PATH)
  add_subdirectory("${LILA_JUCE_PATH}" JUCE)
else()
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()
juce_add_plugin(Lila
  COMPANY_NAME "Lila"
  BUNDLE_ID "audio.lila.master"
  PLUGIN_MANUFACTURER_CODE LilA
  PLUGIN_CODE Lla1
  FORMATS VST3
  PRODUCT_NAME "Lila"
  DESCRIPTION "Lila mastering clipper"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  VST3_CATEGORIES Fx Dynamics Mastering
  COPY_PLUGIN_AFTER_BUILD FALSE
)
juce_generate_juce_header(Lila)
target_sources(Lila PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Lila PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Lila PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
add_executable(lila_dsp_tests Tests/dsp_test.cpp)
enable_testing()
add_test(NAME DSPTests COMMAND lila_dsp_tests)
