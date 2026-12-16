cmake_minimum_required(VERSION 3.16)
# list(APPEND) : PlatformIO ajoute déjà src/ dans EXTRA_COMPONENT_DIRS, un set() l'effacerait.
list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../components")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(trotalink_relay)
