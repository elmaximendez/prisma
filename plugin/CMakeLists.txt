cmake_minimum_required(VERSION 3.22)
project(Prisma VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # sin instalar redistribuibles
option(PRISMA_PRUEBAS "Compilar las pruebas del plugin" OFF)
set(PRISMA_JUCE_DIR "" CACHE PATH "Carpeta local de JUCE (vacía: se descarga)")
if(PRISMA_JUCE_DIR)
    add_subdirectory(${PRISMA_JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE GIT_TAG 8.0.18-security GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(PrismaDatos NAMESPACE datos SOURCES fuentes/ArchivoTitulo.ttf fuentes/ArchivoTexto.ttf)
# Los códigos y el BUNDLE_ID identifican al plugin en los proyectos de FL: no cambiarlos después de publicarlo.
juce_add_plugin(Prisma
    PRODUCT_NAME "Prisma" COMPANY_NAME "Phone Studio" BUNDLE_ID com.phonestudio.prisma
    PLUGIN_MANUFACTURER_CODE Phne PLUGIN_CODE Prsm
    FORMATS VST3 VST3_CATEGORIES Fx EQ
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE)
target_sources(Prisma PRIVATE Processor.cpp Editor.cpp Escena.cpp)
target_include_directories(Prisma PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../motor)
target_compile_definitions(Prisma PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_MODAL_LOOPS_PERMITTED=0)
if(MSVC)
    target_compile_options(Prisma PUBLIC /utf-8)
endif()
target_link_libraries(Prisma
    PRIVATE PrismaDatos juce::juce_audio_utils juce::juce_opengl
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(PRISMA_PRUEBAS)
    juce_add_gui_app(PrismaPruebas PRODUCT_NAME "PrismaPruebas")
    target_sources(PrismaPruebas PRIVATE pruebas.cpp)
    target_link_libraries(PrismaPruebas PRIVATE Prisma PrismaDatos juce::juce_audio_utils juce::juce_opengl)
endif()
