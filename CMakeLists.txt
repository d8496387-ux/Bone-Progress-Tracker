cmake_minimum_required(VERSION 3.21)
project(damian.render VERSION 0.10.44)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (ANDROID)
    target_link_libraries(${PROJECT_NAME} EGL)
elseif (WIN32)
    target_link_libraries(${PROJECT_NAME} user32 opengl32)
endif()

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK is not set. Install the Geode SDK before building.")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)
setup_geode_mod(${PROJECT_NAME})

# Geode 5.11.2's iOS bindings unity target does not inherit its FMOD PCH.
# The generated binding wrappers use FMOD_* declarations, so provide the
# SDK's own public FMOD header directly for that target on legacy iOS builds.
if (APPLE AND CMAKE_SYSTEM_NAME STREQUAL "iOS"
    AND GEODE_VERSION VERSION_LESS "6.0.0"
    AND TARGET GeodeBindings)
    target_compile_options(GeodeBindings PRIVATE "-include" "fmod.hpp")
endif()
