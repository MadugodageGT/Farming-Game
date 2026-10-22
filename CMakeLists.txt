# =============================================================================
# Farm Game - build description
#
# Read top to bottom. Each block says what it does, in the same terms as the
# project settings you would click through in a Visual Studio .vcxproj.
# =============================================================================

# Oldest CMake version this file works with. Visual Studio 2022 ships a newer one.
cmake_minimum_required(VERSION 3.24)

# Project name. LANGUAGES: glad is a C file, the rest of the game is C++.
project(farm-game LANGUAGES C CXX)

# ---- Compiler settings ------------------------------------------------------
# Use C++17 everywhere. EXTENSIONS OFF keeps the code portable (no compiler-only features).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optional: also build the small unit-test program. Turn it on with -DFARM_BUILD_TESTS=ON
option(FARM_BUILD_TESTS "Build the unit tests" OFF)

# ---- Libraries downloaded at configure time ---------------------------------
# FetchContent downloads a source archive the first time CMake runs and builds it
# together with the game. The tag after /tags/ pins the exact version, so every
# machine gets the same code. Needs an internet connection the first time only.
include(FetchContent)

# GLFW: creates the window and the OpenGL context, and delivers input.
FetchContent_Declare(glfw URL https://github.com/glfw/glfw/archive/refs/tags/3.4.tar.gz)

# GLM: the math library (vectors and matrices). Header-only, nothing to compile.
# SOURCE_SUBDIR points at a folder that does not exist, so CMake downloads GLM but does not run GLM's own
# CMakeLists.txt (it is old and makes newer CMake print deprecation warnings). We only need the headers.
FetchContent_Declare(glm
	URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz
	SOURCE_SUBDIR no-cmake-needed)

# GLFW ships docs, tests and examples. We only want the library itself.
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw glm)

# GLM is header-only: an INTERFACE library is just "add this include folder".
# The alias lets the rest of this file say glm::glm.
add_library(glm INTERFACE)
target_include_directories(glm INTERFACE ${glm_SOURCE_DIR})
add_library(glm::glm ALIAS glm)

# ---- Libraries that live inside this repo (third_party/) --------------------
# Each add_library(...) compiles those files into a static library.
# target_include_directories(... PUBLIC dir) means "anything that links this library
# can #include files from dir".

# glad: loads the OpenGL functions. Generated for OpenGL 3.3 core and committed to the repo.
add_library(glad STATIC third_party/glad/src/gl.c)
target_include_directories(glad PUBLIC third_party/glad/include)

# Dear ImGui: the debug / UI panels, with its GLFW and OpenGL3 backends.
# The include folder is third_party/, so code writes #include "imgui/imgui.h".
add_library(imgui STATIC
	third_party/imgui/imgui.cpp
	third_party/imgui/imgui_draw.cpp
	third_party/imgui/imgui_tables.cpp
	third_party/imgui/imgui_widgets.cpp
	third_party/imgui/imgui_impl_glfw.cpp
	third_party/imgui/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC third_party)
target_link_libraries(imgui PUBLIC glfw)

# stb_image: loads png / jpg files for textures.
add_library(stb_image STATIC third_party/stb_image/stb_image.cpp)
target_include_directories(stb_image PUBLIC third_party)

# ---- The game code ----------------------------------------------------------
# Everything in src/engine (OpenGL wrappers) and src/game (the farm) goes into one library.
# GLOB finds the files for you, so a new .cpp file is picked up automatically.
# CONFIGURE_DEPENDS makes CMake notice when you add or remove a file.
file(GLOB_RECURSE FARM_CORE_SOURCES CONFIGURE_DEPENDS
	src/engine/*.cpp
	src/game/*.cpp)

add_library(farmcore STATIC ${FARM_CORE_SOURCES})

# Code includes files relative to src/, for example #include "engine/Shader.h"
target_include_directories(farmcore PUBLIC src)

# Libraries the game code uses. PUBLIC means whoever links farmcore gets them too.
target_link_libraries(farmcore PUBLIC glad glm::glm imgui stb_image)

# ---- The executable ---------------------------------------------------------
# main.cpp is the window / input layer. It links the game library and GLFW.
add_executable(farm-game src/main.cpp)
target_link_libraries(farm-game PRIVATE farmcore glfw)

# glad provides the OpenGL declarations, so stop glfw3.h from including a second set of them.
target_compile_definitions(farm-game PRIVATE GLFW_INCLUDE_NONE)

# Show farm-game as the startup project when the Visual Studio generator is used.
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT farm-game)

# Warnings. /utf-8 makes MSVC read source files as UTF-8 like other compilers do.
if (MSVC)
	target_compile_options(farm-game PRIVATE /W3 /utf-8)
	target_compile_options(farmcore PRIVATE /W3 /utf-8)
else ()
	target_compile_options(farm-game PRIVATE -Wall -Wextra)
	target_compile_options(farmcore PRIVATE -Wall -Wextra)
endif ()

# ---- Assets -----------------------------------------------------------------
# After every build, copy assets/ (shaders, models, textures) next to the executable.
# The game finds them from there (see src/engine/Paths.cpp), whatever folder it is started from.
add_custom_command(TARGET farm-game POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_SOURCE_DIR}/assets
		$<TARGET_FILE_DIR:farm-game>/assets
	COMMENT "Copying assets")

# ---- Tests (optional) -------------------------------------------------------
if (FARM_BUILD_TESTS)
	enable_testing()
	add_executable(farm-tests tests/logic_tests.cpp)
	target_include_directories(farm-tests PRIVATE src)
	target_link_libraries(farm-tests PRIVATE glm::glm)
	add_test(NAME logic COMMAND farm-tests)
endif ()
