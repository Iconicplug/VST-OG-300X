cmake_minimum_required(VERSION 3.22)
project(OG300X VERSION 1.0.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(JUCE_DIR "" CACHE PATH "Carpeta local de JUCE (opcional)")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(OG_FORMATS VST3 AU Standalone)
# VST2 (.dll) solo si ya posees el SDK VST2 con licencia de Steinberg
set(VST2_SDK_PATH "" CACHE PATH "Ruta al SDK VST2")
if(VST2_SDK_PATH)
  juce_set_vst2_sdk_path(${VST2_SDK_PATH})
  list(APPEND OG_FORMATS VST)
endif()

juce_add_plugin(OG300X
  PRODUCT_NAME "OG-300X"
  COMPANY_NAME "ICONICO"
  BUNDLE_ID com.iconico.og300x
  PLUGIN_MANUFACTURER_CODE Icnc
  PLUGIN_CODE Og3x
  FORMATS ${OG_FORMATS}
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  MICROPHONE_PERMISSION_ENABLED TRUE
  VST3_CATEGORIES Fx Distortion
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(OG300XAssets SOURCES Assets/background.png)

target_sources(OG300X PRIVATE
  Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SynthEngine.cpp Source/PresetManager.cpp)

target_compile_definitions(OG300X PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(OG300X
  PRIVATE OG300XAssets juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(OG_BUILD_TESTS "Compilar prueba de DSP y captura de la interfaz" OFF)
if(OG_BUILD_TESTS)
  add_executable(og_test Tools/test.cpp)
  target_link_libraries(og_test PRIVATE OG300X)
  target_include_directories(og_test PRIVATE Source $<TARGET_PROPERTY:OG300X,INCLUDE_DIRECTORIES>)
  target_compile_definitions(og_test PRIVATE $<TARGET_PROPERTY:OG300X,COMPILE_DEFINITIONS>)
endif()
