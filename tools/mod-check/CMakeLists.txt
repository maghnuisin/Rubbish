# Plays a test note through the whole plugin with an LFO on a knob and reports
# whether, and how smoothly, the sound moves. No DAW needed.
# Build: cmake -S tools/mod-check -B tools/mod-check/build -DCMAKE_BUILD_TYPE=Release && cmake --build tools/mod-check/build
cmake_minimum_required(VERSION 3.22)
project(RubbishModCheck VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(RUBBISH_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
include(${RUBBISH_ROOT}/cmake/CPM.cmake)
set(CPM_JUCE_SOURCE "$ENV{HOME}/JUCE" CACHE PATH "Local JUCE 9.0.5 checkout")
CPMAddPackage(NAME JUCE GITHUB_REPOSITORY juce-framework/JUCE GIT_TAG 9.0.5)

juce_add_console_app(RubbishModCheck PRODUCT_NAME "RubbishModCheck")

file(GLOB RUBBISH_SOURCES CONFIGURE_DEPENDS
    ${RUBBISH_ROOT}/Source/*.cpp ${RUBBISH_ROOT}/Source/dsp/*.cpp ${RUBBISH_ROOT}/Source/ui/*.cpp)
target_sources(RubbishModCheck PRIVATE main.cpp ${RUBBISH_SOURCES})
target_include_directories(RubbishModCheck PRIVATE ${RUBBISH_ROOT}/Source)
target_compile_definitions(RubbishModCheck PRIVATE
    JucePlugin_Name="Rubbish" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
juce_add_binary_data(RubbishFonts SOURCES
    ${RUBBISH_ROOT}/Resources/fonts/RubikDirt-Regular.ttf
    ${RUBBISH_ROOT}/Resources/fonts/PermanentMarker-Regular.ttf
    ${RUBBISH_ROOT}/Resources/fonts/SpaceMono-Regular.ttf
    ${RUBBISH_ROOT}/Resources/fonts/SpaceMono-Bold.ttf)
target_link_libraries(RubbishModCheck PRIVATE
    RubbishFonts juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
