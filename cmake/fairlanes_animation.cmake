CPMAddPackage(
  NAME fairlanes_ozz
  VERSION 0.16.0
  URL "https://codeload.github.com/guillaumeblanc/ozz-animation/tar.gz/refs/tags/0.16.0"
  URL_HASH "SHA256=a7a34322344e9d839eaf637bbc463404c6aed3f52583dea95c856fea580c2693"
  DOWNLOAD_ONLY YES
)
include("${CMAKE_CURRENT_LIST_DIR}/ozz_animation.cmake")
fairlanes_add_ozz("${fairlanes_ozz_SOURCE_DIR}")

if(CMAKE_CROSSCOMPILING)
  include(ExternalProject)
  # Deliberately configure a native project without the target toolchain or
  # compiler. Re-enter its incremental build so host source edits are tracked.
  set(host_suffix "")
  if(CMAKE_HOST_WIN32)
    set(host_suffix ".exe")
  endif()
  set(animation_compiler "${CMAKE_CURRENT_BINARY_DIR}/animation-host/fairlanes_animation_compiler${host_suffix}")
  ExternalProject_Add(fairlanes_animation_host
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tools/animation_compiler"
    BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/animation-host"
    CMAKE_GENERATOR Ninja
    CONFIGURE_COMMAND "${CMAKE_COMMAND}" -E env --unset=CC --unset=CXX --unset=CMAKE_TOOLCHAIN_FILE
      "${CMAKE_COMMAND}" -G Ninja -S <SOURCE_DIR> -B <BINARY_DIR>
      "-DFAIRLANES_OZZ_SOURCE=${fairlanes_ozz_SOURCE_DIR}" -DCMAKE_BUILD_TYPE=Release
    BUILD_COMMAND "${CMAKE_COMMAND}" --build <BINARY_DIR>
    BUILD_ALWAYS TRUE
    BUILD_BYPRODUCTS "${animation_compiler}"
    INSTALL_COMMAND ""
  )
  set(animation_compiler_dependencies fairlanes_animation_host "${animation_compiler}")
else()
  add_executable(fairlanes_animation_compiler EXCLUDE_FROM_ALL tools/animation_compiler/main.cpp)
  target_include_directories(fairlanes_animation_compiler PRIVATE src)
  target_link_libraries(fairlanes_animation_compiler PRIVATE ozz_animation_offline)
  set(animation_compiler fairlanes_animation_compiler)
  set(animation_compiler_dependencies fairlanes_animation_compiler)
endif()

set(animation_generated_dir "${CMAKE_CURRENT_BINARY_DIR}/animation")
set(animation_scene "${CMAKE_CURRENT_SOURCE_DIR}/assets/mobile/scenes/woodland.rb")
file(GLOB battlefield_meshes CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/mobile/meshes/*.obj")
file(GLOB creature_animation_catalogs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/mobile/animation/*.rb")
list(REMOVE_ITEM creature_animation_catalogs
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/mobile/animation/clips.rb"
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/mobile/animation/actions.rb")
set(model_dsl_sources
  "${animation_scene}" ${creature_animation_catalogs}
  scripts/battlefield_codegen.rb
  scripts/battlefield_animation_coverage.rb scripts/manyfold_sdk.rb
  "${manyfold_SOURCE_DIR}/ruby/lib/manyfold/mesh.rb"
  "${manyfold_SOURCE_DIR}/ruby/lib/manyfold/animation.rb"
  "${manyfold_SOURCE_DIR}/ruby/lib/manyfold/rig_writer.rb"
)
add_custom_command(
  OUTPUT "${animation_generated_dir}/battlefield_content.hpp"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${animation_generated_dir}"
  COMMAND ${FAIRLANES_ASSET_RUBY_COMMAND} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_codegen.rb"
    "${animation_scene}" "${animation_generated_dir}/battlefield_content.hpp"
  DEPENDS ${model_dsl_sources} ${battlefield_meshes}
  VERBATIM
)
file(GLOB_RECURSE animation_content_dsl CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ruby/fairlanes_content/lib/*.rb")
add_custom_command(
  OUTPUT "${animation_generated_dir}/battlefield_actions.hpp"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${animation_generated_dir}"
  COMMAND ${FAIRLANES_ASSET_RUBY_COMMAND} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_codegen.rb"
    --actions "${animation_scene}" "${animation_generated_dir}/battlefield_actions.hpp"
  DEPENDS ${model_dsl_sources} ${animation_content_dsl}
    assets/mobile/animation/clips.rb assets/mobile/animation/actions.rb
    scripts/fairlanes_content_declarations.rb
  VERBATIM
)
add_custom_target(fairlanes_battlefield_model_content
  DEPENDS "${animation_generated_dir}/battlefield_content.hpp" "${animation_generated_dir}/battlefield_actions.hpp")

add_custom_command(
  OUTPUT "${animation_generated_dir}/rigs.txt"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${animation_generated_dir}"
  COMMAND ${FAIRLANES_ASSET_RUBY_COMMAND} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_codegen.rb"
    --rigs "${animation_scene}" "${animation_generated_dir}/rigs.txt"
  DEPENDS ${model_dsl_sources} assets/mobile/animation/clips.rb assets/mobile/animation/actions.rb
  VERBATIM
)
add_custom_command(
  OUTPUT "${animation_generated_dir}/battlefield_rigs.hpp"
  BYPRODUCTS "${animation_generated_dir}/battlefield_rigs.ozz"
  COMMAND ${animation_compiler} "${animation_generated_dir}/rigs.txt" "${animation_generated_dir}/battlefield_rigs.ozz"
  COMMAND "${CMAKE_COMMAND}" "-DINPUT=${animation_generated_dir}/battlefield_rigs.ozz"
    "-DOUTPUT=${animation_generated_dir}/battlefield_rigs.hpp" -DNAME=battlefield_rigs
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake"
  DEPENDS ${animation_compiler_dependencies} "${animation_generated_dir}/rigs.txt" cmake/embed_shader.cmake
  VERBATIM
)


add_library(fl_animation STATIC
  src/fl/presentation/animation/assets.cpp
  src/fl/presentation/animation/playback.cpp
  "${animation_generated_dir}/battlefield_rigs.hpp"
)
target_include_directories(fl_animation PUBLIC src "${animation_generated_dir}")
target_link_libraries(fl_animation PUBLIC ozz_animation EnTT::EnTT::system Boost::sml::system)
target_compile_features(fl_animation PUBLIC cxx_std_20)
fairlanes_set_warnings(fl_animation)
