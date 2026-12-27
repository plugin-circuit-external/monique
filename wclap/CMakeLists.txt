# Monique as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. The original's CMakeLists.txt builds
# with its own JUCE for desktop systems.
cmake_minimum_required(VERSION 3.25)
project(monique-wclap VERSION 1.2.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")
option(MONIQUE_FIXED_NOISE "The noise generators' seeds are fixed, to compare with the original" OFF)

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="Monique" JucePlugin_Desc="Monique" JucePlugin_Manufacturer="Surge Synth Team" JucePlugin_ManufacturerWebsite="https://surge-synth-team.org/"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 JUCE_USE_FLAC=0 JUCE_USE_LAME_AUDIO_FORMAT=0 JUCE_USE_MP3AUDIOFORMAT=0
    JUCE_WEBCLAP_CLAP_JUCE_EXTENSIONS_IDS=1)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/src")
set(FILES "${ROOT}/resources/files")
set(BUNDLE "${CMAKE_BINARY_DIR}/monique.wclap")
set(CORE "${SRC}/core/monique_core_Datastructures.cpp" "${SRC}/core/monique_core_Parameters.cpp" "${SRC}/core/monique_core_Processor.cpp"
    "${SRC}/core/monique_core_Synth.cpp" "${SRC}/core/mono_AudioDeviceManager.cpp" version.cpp)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    circuit_forge_binary_data(WEB_FONTS WebFonts "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf")
    circuit_forge_binary_data(DATA BinaryData "${FILES}/FACTORTY DEFAULT.mlprog" "${FILES}/DARK.mcol"
        "${ROOT}/resources/fonts/SourceCodePro-Medium.otf" "${ROOT}/resources/fonts/lato/Lato-Semibold.ttf")
    file(GLOB UI CONFIGURE_DEPENDS "${SRC}/ui/*.cpp")
    add_executable(plugin_editor editor.cpp ${CORE} ${UI} ${WEB_FONTS} ${DATA})
    set(TARGET plugin_editor)
    target_compile_definitions(plugin_editor PRIVATE MONIQUE_EDITOR=1)
    # The original unpacks bank A and the themes from archives on its first start
    foreach(FOLDER A Themes)
        target_link_options(plugin_editor PRIVATE "SHELL:--embed-file \"${FILES}/${FOLDER}@/user/Monoplugs/Monique/${FOLDER}\"")
    endforeach()
    file(GLOB PROGRAMS CONFIGURE_DEPENDS "${FILES}/A/*" "${FILES}/Themes/*")
    set_property(TARGET plugin_editor PROPERTY LINK_DEPENDS ${PROGRAMS})
    circuit_forge_editor(plugin_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    circuit_forge_binary_data(DATA BinaryData "${FILES}/FACTORTY DEFAULT.mlprog")
    add_executable(plugin_module module.cpp ${CORE} ${DATA} "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    set(TARGET plugin_module)
    target_compile_definitions(plugin_module PRIVATE MONIQUE_HEADLESS=1)
    target_include_directories(plugin_module BEFORE PRIVATE "${CMAKE_CURRENT_LIST_DIR}/headless")
    circuit_forge_module(plugin_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET plugin_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE-gpl3" "${BUNDLE}/LICENSE" VERBATIM)
endif()

target_compile_definitions(${TARGET} PRIVATE MONIQUE_WCLAP=1 MONIQUE_COMMIT="df7d339" IS_STANDALONE_WITH_OWN_AUDIO_MANAGER_AND_MIDI_HANDLING=0
    $<$<BOOL:${MONIQUE_FIXED_NOISE}>:MONIQUE_FIXED_NOISE=1>)
target_include_directories(${TARGET} PRIVATE "${CMAKE_CURRENT_LIST_DIR}" stubs "${SRC}" "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_options(${TARGET} PRIVATE -w)
target_link_libraries(${TARGET} PRIVATE circuit_forge_juce)
