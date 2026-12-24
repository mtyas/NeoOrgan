cmake_minimum_required(VERSION 3.22)

project(NeoOrgan VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_definitions(JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)

include(FetchContent)

# Add JUCE (use local libs/JUCE if available, otherwise fetch)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/JUCE/CMakeLists.txt")
    add_subdirectory(libs/JUCE EXCLUDE_FROM_ALL)
else()
    message(STATUS "Local libs/JUCE not found, fetching JUCE via FetchContent...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Add CLAP extensions (use local libs/clap-juce-extensions if available, otherwise fetch)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/clap-juce-extensions/CMakeLists.txt")
    add_subdirectory(libs/clap-juce-extensions EXCLUDE_FROM_ALL)
else()
    message(STATUS "Local libs/clap-juce-extensions not found, fetching via FetchContent...")
    FetchContent_Declare(
        clap-juce-extensions
        GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
        GIT_TAG main
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(clap-juce-extensions)
endif()

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(NeoOrgan
    COMPANY_NAME "mtyas"
    BUNDLE_ID com.mtyas.neoorgan
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    PLUGIN_MANUFACTURER_CODE MTYA
    PLUGIN_CODE NOrg
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "NeoOrgan"
)

target_sources(NeoOrgan PRIVATE
    # Common
    Source/Common/AudioBufferUtils.h
    Source/Common/ParameterIDs.h
    Source/Common/ParameterIDs.cpp

    # DSP Effects
    Source/DSP/Effects/RotarySpeaker.h
    Source/DSP/Effects/RotarySpeaker.cpp
    Source/DSP/Effects/ScannerVibrato.h
    Source/DSP/Effects/ScannerVibrato.cpp
    Source/DSP/Effects/TubeDrive.h
    Source/DSP/Effects/DelayEffect.h
    Source/DSP/Effects/ReverbEffect.h

    # DSP Engines
    Source/DSP/Engines/OrganEngine.h
    Source/DSP/Engines/HammondEngine.h
    Source/DSP/Engines/HammondEngine.cpp
    Source/DSP/Engines/VoxEngine.h
    Source/DSP/Engines/VoxEngine.cpp
    Source/DSP/Engines/FarfisaEngine.h
    Source/DSP/Engines/FarfisaEngine.cpp
    Source/DSP/Engines/BarrelEngine.h
    Source/DSP/Engines/BarrelEngine.cpp
    Source/DSP/Engines/NeoSpectralEngine.h
    Source/DSP/Engines/NeoSpectralEngine.cpp
    Source/DSP/LfoMatrix.h
    Source/DSP/NeoOrganSynth.h
    Source/DSP/NeoOrganSynth.cpp

    # Engine Subsystems
    Source/Engine/MidiLearnManager.h
    Source/Engine/MidiLearnManager.cpp
    Source/Engine/PresetManager.h
    Source/Engine/PresetManager.cpp
    Source/Engine/UndoHistoryManager.h
    Source/Engine/UndoHistoryManager.cpp

    # UI
    Source/Common/ValueText.h
    Source/UI/LookAndFeel.h
    Source/UI/LookAndFeel.cpp
    Source/UI/ParamControls.h
    Source/UI/Help.h
    Source/UI/FilterView.h
    Source/UI/HarmonicCanvasComponent.h
    Source/UI/HarmonicCanvasComponent.cpp
    Source/UI/HarmonicLfoMatrixComponent.h
    Source/UI/HarmonicLfoMatrixComponent.cpp
    Source/UI/DrawbarComponent.h
    Source/UI/DrawbarComponent.cpp
    Source/UI/RotaryVisualizer.h
    Source/UI/RotaryVisualizer.cpp
    Source/UI/KeyboardComponent.h
    Source/UI/KeyboardComponent.cpp
    Source/UI/HeaderComponent.h
    Source/UI/HeaderComponent.cpp
    Source/UI/ConsoleComponent.h
    Source/UI/ConsoleComponent.cpp
    Source/UI/ModelControlsComponent.h
    Source/UI/ModelControlsComponent.cpp
    Source/UI/FxSectionComponent.h
    Source/UI/FxSectionComponent.cpp
    Source/UI/NeoOrganEditor.h
    Source/UI/NeoOrganEditor.cpp

    # Plugin Core
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
)

target_include_directories(NeoOrgan PRIVATE
    Source
)

target_compile_definitions(NeoOrgan PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(NeoOrgan PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_data_structures
    juce::juce_graphics
    juce::juce_core
    juce::juce_audio_basics
    juce::juce_audio_formats
    clap_juce_extensions
)

clap_juce_extensions_plugin(TARGET NeoOrgan
    CLAP_ID "com.mtyas.neoorgan"
    CLAP_FEATURES instrument synthesizer
)

# Automated Unit Tests
add_executable(NeoOrganTests
    Tests/NeoOrganTests.cpp
    Source/Common/ParameterIDs.cpp
    Source/DSP/Effects/RotarySpeaker.cpp
    Source/DSP/Effects/ScannerVibrato.cpp
    Source/DSP/Engines/HammondEngine.cpp
    Source/DSP/Engines/VoxEngine.cpp
    Source/DSP/Engines/FarfisaEngine.cpp
    Source/DSP/Engines/BarrelEngine.cpp
    Source/DSP/Engines/NeoSpectralEngine.cpp
    Source/DSP/NeoOrganSynth.cpp
    Source/Engine/MidiLearnManager.cpp
    Source/Engine/PresetManager.cpp
    Source/Engine/UndoHistoryManager.cpp
)

target_link_libraries(NeoOrganTests PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_core
)

target_include_directories(NeoOrganTests PRIVATE Source)

# The tests check with assert(), which a Release build would otherwise compile out
target_compile_options(NeoOrganTests PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>)

# What needs a window: the editor with any settings, A/B compare
add_executable(NeoOrganEditorTests EXCLUDE_FROM_ALL Tests/EditorTests.cpp)
target_link_libraries(NeoOrganEditorTests PRIVATE NeoOrgan juce::juce_gui_extra)
target_include_directories(NeoOrganEditorTests PRIVATE Source)
target_compile_definitions(NeoOrganEditorTests PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)

# Screenshot Generation Utility (local dev utility)
add_executable(NeoOrganScreenshots EXCLUDE_FROM_ALL
    Tools/GenerateScreenshots.cpp
)

target_link_libraries(NeoOrganScreenshots PRIVATE
    NeoOrgan
    juce::juce_gui_extra
)
target_compile_definitions(NeoOrganScreenshots PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)

target_include_directories(NeoOrganScreenshots PRIVATE Source)



