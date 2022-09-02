cmake_minimum_required(VERSION 3.16)

project(raw_pdb)

set(CMAKE_CXX_STANDARD 11)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(RAWPDB_BUILD_EXAMPLES "Build examples")

add_subdirectory(src)