# [Documentation](../../SKILL.md)
# Builds a CUI reproduction against a CUI source tree, usually an upstream worktree.
cmake_minimum_required(VERSION 3.20)
project(cui_repro C)

set(CUI_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../wt" CACHE PATH "CUI source tree to test")
set(CUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CUI_WITH_APP OFF CACHE BOOL "" FORCE)
add_subdirectory("${CUI_SOURCE_DIR}" cui)

add_executable(repro repro.c)
target_link_libraries(repro PRIVATE cui::cui)
