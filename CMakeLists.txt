# tgma - ReXGlue Recompiled Project
#
# SDK boilerplate lives in generated/rexglue.cmake.

cmake_minimum_required(VERSION 3.25)
project(tgma LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(generated/rexglue.cmake)

# Sources
set(TGMA_SOURCES
    src/main.cpp
    src/tgma_translation.cpp
    src/tgma_translation_data.cpp
    src/game_root_dialog.cpp
)

if(WIN32)
    add_executable(tgma WIN32 ${TGMA_SOURCES})
else()
    add_executable(tgma ${TGMA_SOURCES})
endif()

rexglue_setup_target(tgma GPU_PLUGINS xenos)

# rex_app.cpp (compilé dans l'hôte) inclut les en-têtes rex/ui, qui nécessitent
# imgui et les en-têtes Vulkan. On ne récupère que les chemins d'inclusion :
# rex::ui, rex::input et rex::audio sont déjà exportés par librexruntime ;
# re-linker leurs object libraries dupliquerait le registre de cvars et ImGui.
foreach(_rexglue_ui_dep IN ITEMS rex::ui imgui::imgui Vulkan::Headers GPUOpen::VulkanMemoryAllocator spirv-tools-headers)
    if(TARGET ${_rexglue_ui_dep})
        target_include_directories(tgma PRIVATE $<TARGET_PROPERTY:${_rexglue_ui_dep},INTERFACE_INCLUDE_DIRECTORIES>)
    endif()
endforeach()
