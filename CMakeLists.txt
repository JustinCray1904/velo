cmake_minimum_required(VERSION 3.22)

# must be set before project()
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(Velo VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(VELO_JUCE_TAG "8.0.4" CACHE STRING "JUCE git tag to build against")
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG ${VELO_JUCE_TAG}
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(VELO_FORMATS VST3 AU Standalone)
else()
    set(VELO_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Velo
    COMPANY_NAME "Velo Audio"
    BUNDLE_ID com.veloaudio.velo
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Vlab
    PLUGIN_CODE Velo
    FORMATS ${VELO_FORMATS}
    PRODUCT_NAME "Velo"
    VST3_CATEGORIES Instrument Synth)

target_sources(Velo PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

# all artwork is embedded into the plugin (see tools/gen_assets.py)
juce_add_binary_data(VeloAssets SOURCES
    assets/logo.svg
    assets/sym_chip.svg
    assets/sym_bolt.svg
    assets/sym_skull.svg
    assets/sym_cat.svg
    assets/sym_robot.svg
    assets/sym_gem.svg
    assets/mascot_idle.svg
    assets/mascot_blink.svg
    assets/mascot_wow.svg)

target_include_directories(Velo PRIVATE Source)

target_compile_definitions(Velo PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Velo
    PRIVATE
        VeloAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

juce_generate_juce_header(Velo)
