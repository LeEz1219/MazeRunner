cmake_minimum_required(VERSION 3.20)
project(MazeRunner VERSION 5.5.0 LANGUAGES CXX)
set(MAZERUNNER_RELEASE "${PROJECT_VERSION}")

# Configure out of source: cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
option(MAZERUNNER_BUILD_GRAPHICS "Build the GLFW/OpenGL game" ON)
option(MAZERUNNER_BUILD_HEADLESS "Build the simulator without graphics dependencies" ON)
option(MAZERUNNER_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(MAZERUNNER_EGL_TESTS "Build real-OpenGL app/render tests with EGL (Linux, Mesa)" ON)
option(MAZERUNNER_ART "Enable local PNG and SVG imports" ${MAZERUNNER_BUILD_GRAPHICS})
option(MAZERUNNER_FIGMA "Also read supported offline .fig files" OFF)
if(MAZERUNNER_FIGMA)
    set(MAZERUNNER_ART ON)
endif()
include(CTest) # Defines BUILD_TESTING and enables CTest when requested.
find_package(Threads REQUIRED)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()

# Keep output paths identical for Makefiles, Ninja, and multi-configuration IDEs.
function(maze_configure_target target output_name)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_link_libraries(${target} PRIVATE Threads::Threads)
    # One version string everywhere; the source falls back to the same default.
    target_compile_definitions(${target} PRIVATE MAZERUNNER_VERSION="${MAZERUNNER_RELEASE}")
    set_target_properties(${target} PROPERTIES
        CXX_EXTENSIONS OFF
        OUTPUT_NAME "${output_name}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
        string(TOUPPER "${config}" config_upper)
        set_target_properties(${target} PROPERTIES
            "RUNTIME_OUTPUT_DIRECTORY_${config_upper}" "${CMAKE_BINARY_DIR}/bin")
    endforeach()
    if(WIN32)
        target_compile_definitions(${target} PRIVATE NOMINMAX)
    endif()
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
        if(MAZERUNNER_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(MAZERUNNER_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

# Compile gameplay once, without any GLFW, GLEW, or presentation flags.
add_library(mazerunner_core STATIC
    src/core/Difficulty.cpp
    src/maze/MazeGenerator.cpp
    src/maze/MazeGraph.cpp
    src/simulation/Diagnostics.cpp
    src/simulation/Maze.cpp
    src/simulation/PlayerController.cpp
    src/ai/DirectorRadio.cpp
    src/ai/EncounterPacing.cpp
    src/ai/Inspection.cpp
    src/ai/Interception.cpp
    src/ai/MonsterAI.cpp
    src/ai/MonsterMovement.cpp
    src/ai/MonsterState.cpp
    src/ai/MonsterTurns.cpp
    src/ai/PackCoordinator.cpp
    src/ai/PackLearning.cpp
    src/ai/Perception.cpp
    src/ai/RadioPolicy.cpp
    src/solver/AutoSolver.cpp
    src/solver/Recovery.cpp
    src/solver/RouteGuidance.cpp
    src/solver/RoutePlanner.cpp
    src/solver/ThreatForecast.cpp)
maze_configure_target(mazerunner_core mazerunner_core)
target_include_directories(mazerunner_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(mazerunner_core INTERFACE cxx_std_17)

add_library(mazerunner_cli STATIC src/cli/Simulation.cpp)
maze_configure_target(mazerunner_cli mazerunner_cli)
target_link_libraries(mazerunner_cli PUBLIC mazerunner_core)

if(MAZERUNNER_BUILD_GRAPHICS OR BUILD_TESTING OR MAZERUNNER_ART)
    add_library(mazerunner_presentation STATIC
        src/graphics/Geometry.cpp src/ui/UiState.cpp src/ui/Font.cpp)
    maze_configure_target(mazerunner_presentation mazerunner_presentation)
    target_link_libraries(mazerunner_presentation PUBLIC mazerunner_core)
endif()

if(MAZERUNNER_ART)
    find_package(PNG REQUIRED)
    find_package(EXPAT REQUIRED)
    add_library(mazerunner_art STATIC src/art/MonsterArt.cpp src/art/Palette.cpp
        src/art/Png.cpp src/art/Svg.cpp)
    maze_configure_target(mazerunner_art mazerunner_art)
    target_link_libraries(mazerunner_art PUBLIC mazerunner_presentation PRIVATE PNG::PNG EXPAT::EXPAT)
    target_compile_definitions(mazerunner_art PUBLIC MAZERUNNER_ART)
    if(MAZERUNNER_FIGMA)
        find_package(LibArchive REQUIRED)
        find_package(ZLIB REQUIRED)
        find_path(MAZERUNNER_ZSTD_INCLUDE_DIR NAMES zstd.h REQUIRED)
        find_library(MAZERUNNER_ZSTD_LIBRARY NAMES zstd REQUIRED)
        target_sources(mazerunner_art PRIVATE src/fig/FigArchive.cpp src/fig/Kiwi.cpp src/fig/FigFrames.cpp)
        target_include_directories(mazerunner_art PRIVATE "${MAZERUNNER_ZSTD_INCLUDE_DIR}")
        target_link_libraries(mazerunner_art PRIVATE LibArchive::LibArchive ZLIB::ZLIB "${MAZERUNNER_ZSTD_LIBRARY}")
        target_compile_definitions(mazerunner_art PUBLIC MAZERUNNER_FIGMA)
    endif()
endif()

# The EGL test harness has a different GL ABI from GLEW. Compile these same
# sources with the appropriate headers for each backend.
set(_maze_render src/graphics/Themes.cpp src/graphics/Renderer.cpp src/graphics/Shaders.cpp src/ui/UiRenderer.cpp)
set(_maze_app src/app/GameApplication.cpp src/app/InputHandler.cpp)

if(MAZERUNNER_BUILD_GRAPHICS)
    find_package(OpenGL REQUIRED)
    find_package(GLEW REQUIRED)
    find_package(glfw3 3.3 CONFIG QUIET)
    if(TARGET glfw)
        set(_maze_glfw glfw)
    elseif(TARGET glfw3::glfw)
        set(_maze_glfw glfw3::glfw)
    elseif(TARGET glfw3)
        set(_maze_glfw glfw3)
    else()
        # Distribution packages without a CMake config may still supply glfw3.pc.
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(MAZERUNNER_GLFW QUIET IMPORTED_TARGET glfw3>=3.3)
        endif()
        if(NOT TARGET PkgConfig::MAZERUNNER_GLFW)
            message(FATAL_ERROR "GLFW 3.3+ development files were not found. Install GLFW/GLEW/OpenGL development packages, set CMAKE_PREFIX_PATH, or use -DMAZERUNNER_BUILD_GRAPHICS=OFF for a headless build.")
        endif()
        set(_maze_glfw PkgConfig::MAZERUNNER_GLFW)
    endif()

    if(TARGET GLEW::GLEW)
        set(_maze_glew GLEW::GLEW)
    elseif(TARGET GLEW::glew)
        set(_maze_glew GLEW::glew)
    elseif(TARGET GLEW::glew_s)
        set(_maze_glew GLEW::glew_s)
    else()
        message(FATAL_ERROR "GLEW was found but did not provide a supported imported target.")
    endif()

    add_library(mazerunner_graphics STATIC ${_maze_render})
    target_compile_definitions(mazerunner_graphics PUBLIC GLFW_INCLUDE_NONE GLEW_NO_GLU)
    maze_configure_target(mazerunner_graphics mazerunner_graphics)
    target_link_libraries(mazerunner_graphics PUBLIC mazerunner_presentation ${_maze_glew} OpenGL::GL)

    # Retain the Windows console so player and monster logs remain visible.
    add_executable(mazerunner src/main.cpp src/app/Desktop.cpp ${_maze_app})
    maze_configure_target(mazerunner "mazerunnerV${MAZERUNNER_RELEASE}")
    target_link_libraries(mazerunner PRIVATE mazerunner_cli mazerunner_graphics ${_maze_glfw})
    if(MAZERUNNER_ART)
        target_link_libraries(mazerunner PRIVATE mazerunner_art)
    endif()
    get_target_property(_maze_glfw_type ${_maze_glfw} TYPE)
    if(WIN32 AND _maze_glfw_type STREQUAL "SHARED_LIBRARY")
        target_compile_definitions(mazerunner PRIVATE GLFW_DLL)
    endif()
endif()

if(MAZERUNNER_BUILD_HEADLESS)
    add_executable(maze-headless src/main.cpp)
    target_link_libraries(maze-headless PRIVATE mazerunner_cli)
    maze_configure_target(maze-headless "maze-headless")
    target_compile_definitions(maze-headless PRIVATE MAZERUNNER_HEADLESS)
    if(MAZERUNNER_ART)
        target_link_libraries(maze-headless PRIVATE mazerunner_art)
    endif()
endif()

if(MAZERUNNER_ART AND (TARGET maze-headless OR TARGET mazerunner))
    if(TARGET maze-headless)
        set(_art_cli maze-headless)
    else()
        set(_art_cli mazerunner)
    endif()
    find_package(Python3 3.8 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_custom_target(generate-art
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/import_art.py"
                    --game "$<TARGET_FILE:${_art_cli}>"
            DEPENDS ${_art_cli} VERBATIM)
        add_custom_target(check-art
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/import_art.py"
                    --game "$<TARGET_FILE:${_art_cli}>" --check
            DEPENDS ${_art_cli} VERBATIM)
    endif()
endif()

if(BUILD_TESTING)
    if(MAZERUNNER_ART)
        add_executable(maze-art-tests tests/art_import.cpp)
        maze_configure_target(maze-art-tests maze-art-tests)
        target_link_libraries(maze-art-tests PRIVATE mazerunner_art)
        add_test(NAME artwork-import COMMAND maze-art-tests "${CMAKE_CURRENT_SOURCE_DIR}/art")
        if(DEFINED _art_cli)
            add_test(NAME artwork-cli COMMAND ${_art_cli} --check-art "${CMAKE_CURRENT_SOURCE_DIR}/design/masters" --strict)
            if(Python3_Interpreter_FOUND)
                foreach(check IN ITEMS import_art verify_art)
                    add_test(NAME ${check} COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/${check}.py"
                             --game "$<TARGET_FILE:${_art_cli}>" --check)
                endforeach()
            endif()
            if(MAZERUNNER_FIGMA)
                add_test(NAME figma-cli COMMAND ${_art_cli} --check-figma "${CMAKE_CURRENT_SOURCE_DIR}/art/MazeRunner-Monsters.fig")
                add_test(NAME figma-invalid COMMAND ${_art_cli} --check-figma "${CMAKE_CURRENT_SOURCE_DIR}/art/README.md")
                set_tests_properties(figma-invalid PROPERTIES WILL_FAIL TRUE)
            endif()
        endif()
    endif()
    add_executable(maze-regressions
        tests/regressions.cpp tests/feedback_tests.cpp tests/director_tests.cpp
        tests/difficulty_tests.cpp tests/visual_tests.cpp tests/v542_tests.cpp
        tests/v543a_tests.cpp tests/stalker_tests.cpp tests/ui_tests.cpp)
    maze_configure_target(maze-regressions maze-regressions)
    target_link_libraries(maze-regressions PRIVATE mazerunner_cli mazerunner_presentation)
    foreach(suite IN ITEMS feedback director difficulty visual v542 v543a stalker ui radio)
        add_test(NAME regression-${suite} COMMAND maze-regressions ${suite})
        set_tests_properties(regression-${suite} PROPERTIES TIMEOUT 300)
    endforeach()

    if(MAZERUNNER_EGL_TESTS AND UNIX AND NOT APPLE)
        find_library(MAZERUNNER_EGL_LIBRARY NAMES EGL libEGL.so.1)
        find_library(MAZERUNNER_GL_LIBRARY NAMES GL libGL.so.1)
        if(MAZERUNNER_EGL_LIBRARY AND MAZERUNNER_GL_LIBRARY)
            file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/screenshots")
            add_executable(maze-visibility tests/visibility.cpp ${_maze_render})
            maze_configure_target(maze-visibility maze-visibility)
            target_include_directories(maze-visibility PRIVATE tests/support/egl)
            target_link_libraries(maze-visibility PRIVATE mazerunner_presentation
                                  "${MAZERUNNER_EGL_LIBRARY}" "${MAZERUNNER_GL_LIBRARY}")
            add_test(NAME state-visibility COMMAND maze-visibility 5)
            set_tests_properties(state-visibility PROPERTIES TIMEOUT 180)
            foreach(suite IN ITEMS render app)
                set(target maze-${suite}-tests)
                add_executable(${target} tests/${suite}_tests.cpp ${_maze_render})
                maze_configure_target(${target} ${target})
                if(suite STREQUAL "app")
                    target_sources(${target} PRIVATE ${_maze_app})
                    target_include_directories(${target} PRIVATE tests/support/app)
                else()
                    target_include_directories(${target} PRIVATE tests/support/egl)
                    if(MAZERUNNER_ART)
                        target_link_libraries(${target} PRIVATE mazerunner_art)
                    endif()
                    if(MAZERUNNER_FIGMA)
                        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/figma/artifacts/screenshots")
                        add_test(NAME artwork-egl COMMAND ${target}
                                 "${CMAKE_CURRENT_SOURCE_DIR}/art/MazeRunner-Monsters.fig")
                        set_tests_properties(artwork-egl PROPERTIES TIMEOUT 600
                                             WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/figma")
                    endif()
                endif()
                target_link_libraries(${target} PRIVATE mazerunner_presentation
                                      "${MAZERUNNER_EGL_LIBRARY}" "${MAZERUNNER_GL_LIBRARY}")
                add_test(NAME ${suite}-egl COMMAND ${target})
                set_tests_properties(${suite}-egl PROPERTIES TIMEOUT 600
                                     WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")
            endforeach()
        else()
            message(STATUS "EGL/GL libraries missing, skipping offscreen tests.")
        endif()
    endif()

    if(TARGET maze-headless)
        add_test(NAME cli-help COMMAND maze-headless --help)
        string(REPLACE "." "\\." _maze_version_regex "${MAZERUNNER_RELEASE}")
        set_tests_properties(cli-help PROPERTIES
            PASS_REGULAR_EXPRESSION "Maze Runner V${_maze_version_regex}" TIMEOUT 30)
        foreach(size IN ITEMS 33 63 101)
            foreach(difficulty IN ITEMS low medium high)
                add_test(NAME "smoke-${size}-${difficulty}" COMMAND maze-headless
                    --simulate ${size} ${size} 10 42 1000 --difficulty ${difficulty} --quiet)
                set_tests_properties("smoke-${size}-${difficulty}" PROPERTIES
                    PASS_REGULAR_EXPRESSION "Maze Runner V${_maze_version_regex}.*${size}x${size}.*monsters=10"
                    TIMEOUT 300)
            endforeach()
        endforeach()
    endif()
endif()

if(NOT TARGET mazerunner AND NOT TARGET maze-headless AND NOT TARGET maze-regressions)
    message(FATAL_ERROR "No build targets selected. Enable graphics, headless, or the bundled tests.")
endif()
