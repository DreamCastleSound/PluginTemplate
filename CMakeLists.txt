cmake_minimum_required(VERSION 3.22)

# ==============================================================================
# Template Configuration — Edit these for each new plugin
# ==============================================================================
set(PLUGIN_TARGET_NAME      "PluginTemplate")
set(PLUGIN_PRODUCT_NAME     "Plugin Template")
set(PLUGIN_VERSION          "0.1.0")
set(PLUGIN_COMPANY_NAME     "Dream Castle Sound")
set(PLUGIN_MANUFACTURER_CODE "DcSd") # 4 chars, at least 1 uppercase
set(PLUGIN_CODE             "Tmpl") # 4 chars, unique per plugin (1 upper + 3 lower recommended for AU)
set(PLUGIN_IS_SYNTH         FALSE)
set(PLUGIN_NEEDS_MIDI_IN    FALSE)
set(PLUGIN_NEEDS_MIDI_OUT   FALSE)
set(PLUGIN_IS_MIDI_EFFECT   FALSE)
# ==============================================================================
# End Of Template Configuration 
# ==============================================================================

project(${PLUGIN_TARGET_NAME} VERSION ${PLUGIN_VERSION})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add JUCE from the submodule
add_subdirectory(extern/JUCE)

# On Windows, VST3 system folder (C:\Program Files\Common Files\VST3) often requires admin rights.
# Keep COPY_PLUGIN_AFTER_BUILD OFF by default, or enable if you set a user-writable VST3_COPY_DIR.
juce_add_plugin(${PLUGIN_TARGET_NAME}
    COMPANY_NAME                "${PLUGIN_COMPANY_NAME}"
    BUNDLE_ID                   "com.DreamCastleSound.${PLUGIN_TARGET_NAME}"
    IS_SYNTH                    ${PLUGIN_IS_SYNTH}
    NEEDS_MIDI_INPUT            ${PLUGIN_NEEDS_MIDI_IN}
    NEEDS_MIDI_OUTPUT           ${PLUGIN_NEEDS_MIDI_OUT}
    IS_MIDI_EFFECT              ${PLUGIN_IS_MIDI_EFFECT}
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    ${PLUGIN_MANUFACTURER_CODE}
    PLUGIN_CODE                 ${PLUGIN_CODE}
    FORMATS                     AU VST3 Standalone # AU is ignored automatically on Windows
    PRODUCT_NAME                "${PLUGIN_PRODUCT_NAME}"
    NEEDS_WEB_BROWSER           FALSE
    NEEDS_CURL                  FALSE
)

# Optional: generate JuceHeader.h (skip if you prefer direct module #includes like <juce_audio_processors/juce_audio_processors.h>)
# juce_generate_juce_header(${PLUGIN_TARGET_NAME})

# Force C++20 on your plugin target (overrides JUCE's default C++17 fallback)
target_compile_features(${PLUGIN_TARGET_NAME} PRIVATE cxx_std_20)

# Automatically finds all .cpp and .h files in Source/ and SharedUI/
file(GLOB_RECURSE PLUGIN_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SharedUI/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SharedUI/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/DreamCastleDSP/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/DreamCastleDSP/*.h"
)

target_sources(${PLUGIN_TARGET_NAME} PRIVATE ${PLUGIN_SOURCES})

# Allows clean #include of shared resources EG: "TopNavBar.h" from anywhere without ../ paths
target_include_directories(${PLUGIN_TARGET_NAME} 
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
        "${CMAKE_CURRENT_SOURCE_DIR}/SharedUI"
        "${CMAKE_CURRENT_SOURCE_DIR}/DreamCastleDSP"
)


target_compile_definitions(${PLUGIN_TARGET_NAME}
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)


# Optional: embed assets if you add files to Assets/
# juce_add_binary_data(${PLUGIN_TARGET_NAME}Data SOURCES Assets/...)

target_link_libraries(${PLUGIN_TARGET_NAME}
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)