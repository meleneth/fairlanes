cmake_minimum_required(VERSION 3.15)
# Production code may only name the composition root in its implementation
# or executable bootstrap translation units. Test fixture roots are separate.
file(GLOB_RECURSE sources
  "${SOURCE_ROOT}/src/*.cpp" "${SOURCE_ROOT}/src/*.hpp"
  "${SOURCE_ROOT}/src/*.cc" "${SOURCE_ROOT}/src/*.h"
  "${SOURCE_ROOT}/src/*.cxx" "${SOURCE_ROOT}/src/*.hh")
set(allowed
  "src/fairlanes.cpp"
  "src/fairlanes_regression.cpp"
  "src/fl/grand_central.cpp"
  "src/fl/grand_central.hpp")
foreach(source IN LISTS sources)
  file(RELATIVE_PATH relative "${SOURCE_ROOT}" "${source}")
  if(relative IN_LIST allowed)
    continue()
  endif()
  file(READ "${source}" contents)
  if(contents MATCHES "GrandCentral|grand_central")
    message(FATAL_ERROR "Composition root dependency forbidden in ${relative}")
  endif()
endforeach()
