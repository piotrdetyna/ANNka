cmake_minimum_required(VERSION 3.24)
project(annka LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(annka
  src/distance.cpp
  src/flat_index.cpp
)
target_include_directories(annka PUBLIC include)
target_compile_features(annka PUBLIC cxx_std_20)
set_target_properties(annka PROPERTIES CXX_EXTENSIONS OFF)
if(NOT MSVC)
  target_compile_options(annka PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(PROJECT_IS_TOP_LEVEL)
  add_executable(demo main.cpp)
  target_link_libraries(demo PRIVATE annka)
endif()


option(ANNKA_BUILD_TESTS "Build unit tests" ${PROJECT_IS_TOP_LEVEL})
if(ANNKA_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
