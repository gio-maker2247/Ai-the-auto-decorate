cmake_minimum_required(VERSION 3.21)

project(AI_AUTO_DECORATOR)

include($ENV{GEODE_SDK}/cmake/Geode.cmake)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
)

setup_geode_mod(${PROJECT_NAME})
