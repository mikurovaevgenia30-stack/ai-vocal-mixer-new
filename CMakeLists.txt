cmake_minimum_required(VERSION 3.22)
project(AIVocalMixer VERSION 0.2.0)

if(NOT DEFINED JUCE_DIR)
    message(FATAL_ERROR "JUCE_DIR is missing. Pass -DJUCE_DIR=C:/JUCE")
endif()
add_subdirectory("${JUCE_DIR}" JUCE)

juce_add_plugin(AIVocalMixer
    COMPANY_NAME "Independent Audio Tools"
    BUNDLE_ID "com.independentaudiotools.aivocalmixer"
    PLUGIN_MANUFACTURER_CODE IATl
    PLUGIN_CODE Avm2
    FORMATS VST3
    PRODUCT_NAME "AI Vocal Mixer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(AIVocalMixer PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)
target_compile_features(AIVocalMixer PRIVATE cxx_std_17)
target_compile_definitions(AIVocalMixer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(AIVocalMixer PRIVATE
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
