cmake_minimum_required(VERSION 3.22)

# Runtime estático de MSVC: los plugins no dependen del "Visual C++ Redistributable"
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(GORGE VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(GORGE_BUILD_TESTS "Compila el test de render (sin interfaz de host)" OFF)
set(GORGE_JUCE_PATH "" CACHE PATH "Ruta local a JUCE (si está vacía se descarga sola)")

# ---------------------------------------------------------------- JUCE
if(GORGE_JUCE_PATH)
    add_subdirectory(${GORGE_JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------- Fuentes
set(GORGE_SOURCES
    Source/Model.cpp
    Source/Parameters.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

# ---------------------------------------------------------------- Un plugin por modelo
#   gorge_add_model(<target> <nombre visible> <número de modelo> <código de 4 letras>)
function(gorge_add_model TARGET PRODUCT MODEL CODE)
    juce_add_plugin(${TARGET}
        COMPANY_NAME                "Galan"
        COMPANY_WEBSITE             "https://github.com"
        BUNDLE_ID                   "com.galan.${TARGET}"
        PLUGIN_MANUFACTURER_CODE    Galn
        PLUGIN_CODE                 ${CODE}
        PRODUCT_NAME                "${PRODUCT}"
        DESCRIPTION                 "GORGE ${PRODUCT} - sintetizador 8 bit"
        FORMATS                     VST3 Standalone
        IS_SYNTH                    TRUE
        NEEDS_MIDI_INPUT            TRUE
        NEEDS_MIDI_OUTPUT           FALSE
        IS_MIDI_EFFECT              FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD     FALSE
        VST3_CATEGORIES             Instrument Synth)

    target_sources(${TARGET} PRIVATE ${GORGE_SOURCES})

    target_compile_definitions(${TARGET} PUBLIC
        GORGE_MODEL=${MODEL}
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(${TARGET}
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()

gorge_add_model(GorgeM1    "GORGE M1"     1   Gm01)
gorge_add_model(GorgeMS20  "GORGE MS-20"  20  Gm20)
gorge_add_model(GorgePoly6 "GORGE POLY-6" 6   Gp06)
gorge_add_model(Gorge01W   "GORGE 01W"    101 Gw01)

# ---------------------------------------------------------------- Test de render
if(GORGE_BUILD_TESTS)
    foreach(M IN ITEMS "M1;1" "MS20;20" "Poly6;6" "01W;101")
        list(GET M 0 NAME)
        list(GET M 1 NUM)
        juce_add_console_app(GorgeTest${NAME} PRODUCT_NAME "GorgeTest${NAME}")
        target_sources(GorgeTest${NAME} PRIVATE ${GORGE_SOURCES} tests/RenderTest.cpp)
        target_compile_definitions(GorgeTest${NAME} PRIVATE
            GORGE_MODEL=${NUM} GORGE_TEST_NAME="${NAME}"
            JucePlugin_Name="GORGE ${NAME}" JucePlugin_IsSynth=1
            JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
        target_link_libraries(GorgeTest${NAME} PRIVATE
            juce::juce_audio_utils juce::juce_dsp
            juce::juce_recommended_config_flags)
    endforeach()
endif()
