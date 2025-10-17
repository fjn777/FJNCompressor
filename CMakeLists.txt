cmake_minimum_required(VERSION 3.15)

project(FJNCompressor VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE path - adjust this to your JUCE installation
# Example: C:/JUCE or wherever you installed JUCE
set(JUCE_DIR "C:/JUCE" CACHE PATH "Path to JUCE framework")

# Add JUCE
add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)

# Plugin settings
juce_add_plugin(FJNCompressor
    COMPANY_NAME "FJN Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE FJNa
    PLUGIN_CODE FJc1
    FORMATS VST3 Standalone
    PRODUCT_NAME "FJN Compressor"
    VST3_CATEGORIES Dynamics
)

# Source files
target_sources(FJNCompressor
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

# Compile definitions
target_compile_definitions(FJNCompressor
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

# Link JUCE modules
target_link_libraries(FJNCompressor
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
