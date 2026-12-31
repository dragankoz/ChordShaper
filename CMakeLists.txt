cmake_minimum_required(VERSION 3.22)

# Mac: one build for Apple Silicon and Intel, macOS 10.13 or later. The environment variable also covers JUCE's own build helper.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
  set(CMAKE_OSX_DEPLOYMENT_TARGET 10.13 CACHE STRING "")
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
  set(ENV{MACOSX_DEPLOYMENT_TARGET} 10.13)
endif()

project(ChordShaper VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Visual Studio: build the C++ runtime in, so the plugin loads on PCs without the Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Uses a local JUCE if you pass -DJUCE_DIR_LOCAL=path, otherwise downloads it.
set(JUCE_DIR_LOCAL "" CACHE PATH "Path to a JUCE 7.0.12 checkout")
if(JUCE_DIR_LOCAL)
  add_subdirectory(${JUCE_DIR_LOCAL} juce EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 7.0.12 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(CHORDSHAPER_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND CHORDSHAPER_FORMATS AU)
endif()

juce_add_plugin(ChordShaper
  PRODUCT_NAME "ChordShaper"
  COMPANY_NAME "Dragan Kocovski"
  BUNDLE_ID "com.dragankoz.chordshaper"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/logo/icon-512.png"
  ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/logo/icon-128.png"
  PLUGIN_MANUFACTURER_CODE Drgk
  PLUGIN_CODE Chsh
  FORMATS ${CHORDSHAPER_FORMATS}
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Tools
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  VST3_AUTO_MANIFEST FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(ChordShaperData SOURCES fonts/Barlow-Medium.ttf fonts/Barlow-SemiBold.ttf)

# Version, build number and build time, shown at the top right of the plugin
set(BUILD_INFO_CPP ${CMAKE_CURRENT_BINARY_DIR}/BuildInfo.cpp)
add_custom_target(ChordShaperBuildTime
  COMMAND ${CMAKE_COMMAND} -DOUT=${BUILD_INFO_CPP} -DVERSION=${PROJECT_VERSION} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/BuildInfo.cmake
  BYPRODUCTS ${BUILD_INFO_CPP} VERBATIM)
add_library(ChordShaperBuildInfo STATIC ${BUILD_INFO_CPP})
set_source_files_properties(${BUILD_INFO_CPP} PROPERTIES GENERATED TRUE)
set_target_properties(ChordShaperBuildInfo PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(ChordShaperBuildInfo PRIVATE src)
add_dependencies(ChordShaperBuildInfo ChordShaperBuildTime)

target_sources(ChordShaper PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp src/Builder.cpp src/Sketchpad.cpp src/Rhythmpad.cpp)
target_include_directories(ChordShaper PUBLIC src)
target_compile_definitions(ChordShaper PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0 JUCE_MODAL_LOOPS_PERMITTED=0)
target_link_libraries(ChordShaper
  PRIVATE ChordShaperData ChordShaperBuildInfo juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags)
if(MINGW)
  target_link_options(ChordShaper PUBLIC -static -static-libgcc -static-libstdc++)
  if(TARGET ChordShaper_VST3)
    target_link_options(ChordShaper_VST3 PRIVATE -s)
  endif()
  if(TARGET ChordShaper_Standalone)
    target_link_options(ChordShaper_Standalone PRIVATE -s)
  endif()
endif()

option(CHORDSHAPER_TESTS "Build the tests" OFF)
if(CHORDSHAPER_TESTS)
  juce_add_console_app(ChordShaperTests)
  target_sources(ChordShaperTests PRIVATE tests/Tests.cpp src/PluginProcessor.cpp src/PluginEditor.cpp src/Builder.cpp src/Sketchpad.cpp src/Rhythmpad.cpp)
  target_include_directories(ChordShaperTests PRIVATE src)
  target_compile_definitions(ChordShaperTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JucePlugin_Name="ChordShaper")
  target_link_libraries(ChordShaperTests PRIVATE ChordShaperData ChordShaperBuildInfo juce::juce_audio_utils juce::juce_recommended_config_flags)
  if(MINGW)
    target_link_options(ChordShaperTests PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
endif()
