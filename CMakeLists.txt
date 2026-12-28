cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(AI_AUTO_DECORATOR VERSION 0.6.6)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK!")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    src/*.cpp
)

add_library(${PROJECT_NAME} SHARED ${SOURCES})

# Build the matching Custom Objects API from source for this exact
# Geode/GD toolchain. This provides both its headers and Android64 binary.
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/CustomObjectsAPI/CMakeLists.txt")
    target_include_directories(${PROJECT_NAME} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/external/CustomObjectsAPI/include"
    )
    add_subdirectory(
        "${CMAKE_CURRENT_SOURCE_DIR}/external/CustomObjectsAPI"
        "${CMAKE_CURRENT_BINARY_DIR}/custom-objects-api"
    )
    target_link_libraries(${PROJECT_NAME} PRIVATE CustomObjectsAPI)
else()
    message(FATAL_ERROR "Custom Objects API source is required for custom sprite blocks")
endif()

setup_geode_mod(${PROJECT_NAME})
