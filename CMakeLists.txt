cmake_minimum_required(VERSION 3.10)
project(GraphicalWorldMap LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(flightmap_core
    src/Project.cpp
    src/Graph/graph.cpp
    src/ImageData/Image.cpp
    third_party/cs225/HSLAPixel.cpp
    third_party/cs225/PNG.cpp
    third_party/cs225/lodepng/lodepng.cpp
)
target_include_directories(flightmap_core PUBLIC src PRIVATE third_party)

add_executable(flightmap src/main.cpp)
target_link_libraries(flightmap PRIVATE flightmap_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(flightmap_tests tests/routing.cpp)
    target_link_libraries(flightmap_tests PRIVATE flightmap_core)
    add_test(NAME route_regressions COMMAND flightmap_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
endif()
