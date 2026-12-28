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

# The API is fetched by the CI workflow; expose its public headers to this build.
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/CustomObjectsAPI/include")
    target_include_directories(${PROJECT_NAME} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/external/CustomObjectsAPI/include"
    )
endif()

setup_geode_mod(${PROJECT_NAME}
    EXTERNALS glow12.custom-objects-api:>=1.0.0-beta.1
)
