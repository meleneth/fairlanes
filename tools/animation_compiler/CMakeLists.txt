cmake_minimum_required(VERSION 3.24)
project(fairlanes_animation_host LANGUAGES CXX)
include("../../cmake/ozz_animation.cmake")
fairlanes_add_ozz("${FAIRLANES_OZZ_SOURCE}")
add_executable(fairlanes_animation_compiler main.cpp)
target_include_directories(fairlanes_animation_compiler PRIVATE ../../src)
target_compile_features(fairlanes_animation_compiler PRIVATE cxx_std_20)
target_link_libraries(fairlanes_animation_compiler PRIVATE ozz_animation_offline)
# Make the cross-build byproduct name independent of the native generator.
set_target_properties(fairlanes_animation_compiler PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}")
