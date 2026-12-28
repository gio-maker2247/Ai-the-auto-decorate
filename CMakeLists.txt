cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(AI_AUTO_DECORATOR VERSION 0.7.0)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK!")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    src/*.cpp
)

add_library(${PROJECT_NAME} SHARED ${SOURCES})

# Build Custom Objects API as an OBJECT library and link every API translation
# unit directly into AI AUTO DECORATOR. This embeds its registration, editor,
# serialization, loading and rendering hooks in the single mod binary.
if (NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/CustomObjectsAPI/CMakeLists.txt")
    message(FATAL_ERROR "Bundled Custom Objects API source is required")
endif()

add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/external/CustomObjectsAPI"
    "${CMAKE_CURRENT_BINARY_DIR}/custom-objects-api"
)

target_link_libraries(${PROJECT_NAME} PRIVATE CustomObjectsAPI)
target_compile_definitions(CustomObjectsAPI PRIVATE CUSTOM_OBJECTS_EXPORTING)

setup_geode_mod(${PROJECT_NAME})
