cmake_minimum_required(VERSION 3.22)
project(TEMPE VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── JUCE ─────────────────────────────────────────────────────
# Point this at your local JUCE checkout. The path may contain spaces;
# CMake handles it correctly as long as it's in a quoted string variable.
set(JUCE_PATH "C:/Users/jamar/Documents/juce-8.0.12-windows (1)/JUCE"
    CACHE PATH "Path to the JUCE SDK root directory")

if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR
        "JUCE not found at '${JUCE_PATH}'.\n"
        "Set -DJUCE_PATH=<path-to-juce> on the cmake command line, e.g.:\n"
        "  cmake -DJUCE_PATH=\"C:/path/to/juce\" ..")
endif()

add_subdirectory("${JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)

# ── Source layout ─────────────────────────────────────────────
#
# Layer 1  src/layers/1_scsi/      ScsiPassthrough + AkaiSamplerConnection impl
# Layer 2  src/layers/2_sampler/   AkaiSamplerConnection.h (interface)
# Layer 3  src/layers/3_structs/   AkaiStructs.h (header-only data model)
# Layer 4  src/layers/4_parser/    AkaiParser
# Layer 5  src/ui/                 JUCE AudioProcessor + Editor

set(TEMPE_LAYER_SOURCES
    src/layers/1_scsi/ScsiPassthrough.cpp
    src/layers/1_scsi/AkaiSamplerConnection.cpp
    src/layers/4_parser/AkaiParser.cpp
)

set(TEMPE_UI_SOURCES
    src/ui/TempeAudioProcessor.cpp
    src/ui/TempeEditor.cpp
)

# Every target needs these on its include path
set(TEMPE_INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/layers/1_scsi"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/layers/2_sampler"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/layers/3_structs"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/layers/4_parser"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui"
)

# ── Target: tempe_tests ───────────────────────────────────────
# Self-contained test runner. No JUCE dependency — compiles on any machine.
# Run: ./tempe_tests
add_executable(tempe_tests
    src/layers/4_parser/AkaiParserTests.cpp
    src/layers/4_parser/AkaiParser.cpp
    src/layers/1_scsi/AkaiSamplerConnection.cpp
    src/layers/1_scsi/ScsiPassthrough.cpp
)

target_include_directories(tempe_tests PRIVATE ${TEMPE_INCLUDE_DIRS})
target_compile_features(tempe_tests PRIVATE cxx_std_17)

if(WIN32)
    target_link_libraries(tempe_tests PRIVATE setupapi)
    # Suppress MSVC "unsafe CRT" warnings in test output
    target_compile_definitions(tempe_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# ── Target: TEMPE plugin (VST3 + Standalone) ──────────────────
juce_add_plugin(TEMPE
    COMPANY_NAME            "TempeAudio"
    BUNDLE_ID               "com.TempeAudio.TEMPE"
    COMPANY_WEBSITE         ""
    COMPANY_EMAIL           ""

    # Four-char codes — must be unique per plugin
    PLUGIN_MANUFACTURER_CODE MsAu
    PLUGIN_CODE             Tempe

    FORMATS                 VST3 Standalone

    PRODUCT_NAME            "TEMPE"
    PLUGIN_NAME             "TEMPE Sampler Editor"
    DESCRIPTION             "Akai S-series sampler editor over SCSI"

    # TEMPE is a hardware editor, not an audio processor.
    # Declare 0-in / 0-out so DAWs treat it as a utility.
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE

    EDITOR_WANTS_KEYBOARD_FOCUS TRUE

    # Set to TRUE once you want the plugin copied to the system VST3 folder
    COPY_PLUGIN_AFTER_BUILD FALSE

    VST3_CATEGORIES         "Tools"
)

target_sources(TEMPE PRIVATE
    ${TEMPE_LAYER_SOURCES}
    ${TEMPE_UI_SOURCES}
)

target_include_directories(TEMPE PRIVATE ${TEMPE_INCLUDE_DIRS})

target_compile_definitions(TEMPE PUBLIC
    # Disable JUCE features we don't need (keeps compile times down)
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0

    # Expose layer source to JUCE's unity-build system
    JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
)

target_link_libraries(TEMPE PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_plugin_client
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
)

# Enable MSVC warning level 4 (equivalent to recommended_warning_flags, which was removed in JUCE 8)
if(MSVC)
    target_compile_options(TEMPE PRIVATE /W4)
endif()

if(WIN32)
    target_link_libraries(TEMPE PRIVATE setupapi)
    target_compile_definitions(TEMPE PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# ── Install / packaging (optional) ───────────────────────────
# cmake --install build --prefix C:/VST3
install(TARGETS TEMPE_VST3
    LIBRARY DESTINATION "VST3"
    RUNTIME DESTINATION "VST3"
)
