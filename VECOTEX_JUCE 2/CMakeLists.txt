cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
project(VECOTEX VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# JUCE is fetched automatically on the first configure. An internet connection
# is required unless JUCE_SOURCE_DIR points to an existing JUCE checkout.
set(JUCE_SOURCE_DIR "" CACHE PATH "Optional path to an existing JUCE source checkout")
if(JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_SOURCE_DIR}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Press Start 2P is distributed under the SIL Open Font License 1.1.
# Fetch it at configure time so it can be embedded in the plugin binary.
set(VECOTEX_PIXEL_FONT_DIR "${CMAKE_CURRENT_BINARY_DIR}/VECOTEXFonts")
file(MAKE_DIRECTORY "${VECOTEX_PIXEL_FONT_DIR}")
set(VECOTEX_PIXEL_FONT "${VECOTEX_PIXEL_FONT_DIR}/PressStart2P-Regular.ttf")
file(DOWNLOAD
    "https://raw.githubusercontent.com/google/fonts/main/ofl/pressstart2p/PressStart2P-Regular.ttf"
    "${VECOTEX_PIXEL_FONT}"
    STATUS VECOTEX_FONT_DOWNLOAD_STATUS
    TLS_VERIFY ON
)
list(GET VECOTEX_FONT_DOWNLOAD_STATUS 0 VECOTEX_FONT_DOWNLOAD_CODE)
if(VECOTEX_FONT_DOWNLOAD_CODE EQUAL 0 AND EXISTS "${VECOTEX_PIXEL_FONT}")
    juce_add_binary_data(VECOTEXPixelFont SOURCES "${VECOTEX_PIXEL_FONT}")
    set(VECOTEX_HAS_PIXEL_FONT TRUE)
else()
    message(WARNING "Press Start 2P could not be downloaded; using a system font fallback.")
endif()

# Embedded artwork and optional pixel font share one BinaryData namespace.
set(VECOTEX_ASSET_SOURCES Assets/VECOTEX-Wordmark.svg)
if(VECOTEX_HAS_PIXEL_FONT)
    list(APPEND VECOTEX_ASSET_SOURCES "${VECOTEX_PIXEL_FONT}")
endif()
juce_add_binary_data(VECOTEXAssets SOURCES ${VECOTEX_ASSET_SOURCES})

juce_add_plugin(VECOTEX
    COMPANY_NAME "VECOTEX"
    BUNDLE_ID "asia.unfiltered.vecotex"
    PLUGIN_MANUFACTURER_CODE Unfl
    PLUGIN_CODE VcTx
    PRODUCT_NAME "VECOTƎX"
    DESCRIPTION "Three-box signal morphology system"
    FORMATS VST3 AU Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

add_library(vecotex_dsp STATIC Source/vecotex_dsp.cpp Source/vecotex_dsp.hpp)
target_include_directories(vecotex_dsp PUBLIC Source)
set_target_properties(vecotex_dsp PROPERTIES POSITION_INDEPENDENT_CODE ON)

option(VECOTEX_BUILD_WAV_TOOL "Build the offline WAV processor" ON)
if(VECOTEX_BUILD_WAV_TOOL)
    add_executable(vecotex_wav Source/vecotex_wav.cpp)
    target_link_libraries(vecotex_wav PRIVATE vecotex_dsp)
endif()

juce_generate_juce_header(VECOTEX)

target_sources(VECOTEX PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_definitions(VECOTEX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(VECOTEX PRIVATE
    vecotex_dsp
    VECOTEXArtwork
    $<$<BOOL:${VECOTEX_HAS_PIXEL_FONT}>:VECOTEXPixelFont>
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags
)

