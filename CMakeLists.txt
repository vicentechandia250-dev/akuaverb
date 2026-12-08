cmake_minimum_required(VERSION 3.22)
project(Akuaverb VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Prueba del motor DSP (no necesita JUCE): ctest --------------------------
enable_testing()
add_executable(akuaverb_dsp_test test/dsp_test.cpp)
add_test(NAME akuaverb_dsp COMMAND akuaverb_dsp_test)

# --- Plugin ------------------------------------------------------------------
option(AKUAVERB_BUILD_PLUGIN "Compilar el plugin (descarga JUCE)" ON)

if(AKUAVERB_BUILD_PLUGIN)
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)

    set(AKUA_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND AKUA_FORMATS AU)
    endif()

    juce_add_plugin(Akuaverb
        COMPANY_NAME "Akua Audio"
        PLUGIN_MANUFACTURER_CODE Akua
        PLUGIN_CODE Akvb
        FORMATS ${AKUA_FORMATS}
        PRODUCT_NAME "Akuaverb"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        VST3_CATEGORIES Fx Reverb
        AU_MAIN_TYPE kAudioUnitType_Effect
        COPY_PLUGIN_AFTER_BUILD FALSE
        BUNDLE_ID com.akuaaudio.akuaverb)

    target_sources(Akuaverb PRIVATE
        Source/AkuaverbDSP.h
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp)

    target_compile_definitions(Akuaverb PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(Akuaverb
        PRIVATE juce::juce_audio_utils
        PUBLIC  juce::juce_recommended_config_flags
                juce::juce_recommended_warning_flags)
endif()
