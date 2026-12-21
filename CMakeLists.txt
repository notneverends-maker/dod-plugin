cmake_minimum_required(VERSION 3.22)
project(Dod VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# Bygg universal binary (Apple Silicon + Intel) på macOS
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

# Använd lokal JUCE-mapp om den finns, annars hämta automatiskt
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(DOD_FORMATS AU VST3 Standalone)
else()
    set(DOD_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Dod
    COMPANY_NAME "Dod Audio"
    PLUGIN_MANUFACTURER_CODE Ddau
    PLUGIN_CODE Dod1
    FORMATS ${DOD_FORMATS}
    PRODUCT_NAME "Död"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Distortion
    BUNDLE_ID com.dodaudio.dod)

target_sources(Dod PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(Dod PRIVATE Source)

target_compile_definitions(Dod PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Dod
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline-test: renderar ett syntetiskt riff genom DSP-kedjan till WAV
option(DOD_BUILD_TEST "Bygg offline-renderingstest" OFF)
if(DOD_BUILD_TEST)
    juce_add_console_app(DodRender PRODUCT_NAME "DodRender")
    target_sources(DodRender PRIVATE Test/RenderTest.cpp
        Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(DodRender PRIVATE Source)
    target_compile_definitions(DodRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="Död")
    target_link_libraries(DodRender PRIVATE juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
