set(animation_generated_dir "${CMAKE_CURRENT_BINARY_DIR}/animation")
set(battlefield_asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/mobile/battlefield.rb")
manyfold_repository_inputs("${CMAKE_CURRENT_SOURCE_DIR}/Manyfoldfile"
  battlefield_inputs battlefield_inventory)

set(battlefield_meshes ${battlefield_inputs})
list(FILTER battlefield_meshes INCLUDE REGEX "[.]obj$")
list(FILTER battlefield_inputs EXCLUDE REGEX "[.](obj|png|md)$")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${battlefield_inputs}
  "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_asset_sources.rb"
  "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_codegen.rb"
  "${CMAKE_CURRENT_SOURCE_DIR}/scripts/manyfold_sdk.rb")
string(JOIN "\n" inventory ${battlefield_inventory})
file(CONFIGURE OUTPUT "${animation_generated_dir}/inputs.txt" CONTENT "${inventory}\n" @ONLY)
set(model_dsl_sources
  "${battlefield_asset}" "${animation_generated_dir}/inputs.txt" ${battlefield_inputs}
  scripts/battlefield_asset_sources.rb scripts/battlefield_codegen.rb
  scripts/battlefield_animation_coverage.rb scripts/manyfold_sdk.rb
)

if(ANDROID OR FAIRLANES_BUILD_SDL)
  execute_process(COMMAND ${FAIRLANES_ASSET_RUBY_COMMAND}
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_codegen.rb" --texture-inputs
    RESULT_VARIABLE texture_result OUTPUT_VARIABLE battlefield_texture_inputs ERROR_VARIABLE texture_error)
  if(NOT texture_result STREQUAL "0")
    message(FATAL_ERROR "Could not resolve battlefield textures\n${texture_error}")
  endif()
  string(JSON atlas GET "${battlefield_texture_inputs}" atlas)
  set(battlefield_atlas_inventory "${animation_generated_dir}/atlas-inputs.json")
  file(CONFIGURE OUTPUT "${battlefield_atlas_inventory}" CONTENT "${atlas}\n" @ONLY)
  string(JSON atlas_count LENGTH "${atlas}")
  set(battlefield_atlas_textures)
  if(atlas_count GREATER 0)
    math(EXPR atlas_last "${atlas_count} - 1")
    foreach(index RANGE "${atlas_last}")
      string(JSON key MEMBER "${atlas}" "${index}")
      string(JSON source GET "${atlas}" "${key}")
      list(APPEND battlefield_atlas_textures "${source}")
    endforeach()
  endif()
endif()

add_custom_command(
  OUTPUT "${animation_generated_dir}/battlefield_content.hpp"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${animation_generated_dir}"
  COMMAND ${FAIRLANES_ASSET_RUBY_COMMAND} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_codegen.rb"
    "${battlefield_asset}" "${animation_generated_dir}/battlefield_content.hpp"
  DEPENDS ${model_dsl_sources} ${battlefield_meshes}
  VERBATIM
)
file(GLOB_RECURSE animation_content_dsl CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ruby/fairlanes_content/lib/*.rb")
add_custom_command(
  OUTPUT "${animation_generated_dir}/battlefield_actions.hpp"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${animation_generated_dir}"
  COMMAND ${FAIRLANES_ASSET_RUBY_COMMAND} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_codegen.rb"
    --actions "${battlefield_asset}" "${animation_generated_dir}/battlefield_actions.hpp"
  DEPENDS ${model_dsl_sources} ${animation_content_dsl}
    scripts/fairlanes_content_declarations.rb
  VERBATIM
)
add_custom_target(fairlanes_battlefield_model_content
  DEPENDS "${animation_generated_dir}/battlefield_content.hpp" "${animation_generated_dir}/battlefield_actions.hpp")

add_custom_command(
  OUTPUT "${animation_generated_dir}/rigs.txt"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${animation_generated_dir}"
  COMMAND ${FAIRLANES_ASSET_RUBY_COMMAND} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/battlefield_codegen.rb"
    --rigs "${battlefield_asset}" "${animation_generated_dir}/rigs.txt"
  DEPENDS ${model_dsl_sources}
  VERBATIM
)
manyfold_require_animation_runtime()
manyfold_add_animation_archive(TARGET fairlanes_battlefield_rigs
  DEFINITIONS "${animation_generated_dir}/rigs.txt")
if(CMAKE_CROSSCOMPILING)
  # CPM changes the source directory on SDK upgrades, while Manyfold reuses
  # the host compiler build directory. CMake refuses to reuse that cache.
  ExternalProject_Get_Property(manyfold_animation_host SOURCE_DIR BINARY_DIR)
  if(EXISTS "${BINARY_DIR}/CMakeCache.txt")
    load_cache("${BINARY_DIR}" READ_WITH_PREFIX manyfold_host_ CMAKE_HOME_DIRECTORY)
    if(NOT manyfold_host_CMAKE_HOME_DIRECTORY STREQUAL SOURCE_DIR)
      file(REMOVE "${BINARY_DIR}/CMakeCache.txt")
      file(REMOVE_RECURSE "${BINARY_DIR}/CMakeFiles")
    endif()
  endif()
endif()
get_target_property(battlefield_rig_archive fairlanes_battlefield_rigs MANYFOLD_ANIMATION_ARCHIVE)

add_library(fl_animation STATIC
  src/fl/presentation/animation/assets.cpp
  src/fl/presentation/animation/playback.cpp
)
manyfold_embed(TARGET fl_animation INPUT "${battlefield_rig_archive}" NAME battlefield_rigs
  PRODUCER fairlanes_battlefield_rigs)
target_include_directories(fl_animation PUBLIC src "${animation_generated_dir}")
target_link_libraries(fl_animation PUBLIC manyfold::animation EnTT::EnTT::system Boost::sml::system)
target_compile_features(fl_animation PUBLIC cxx_std_20)
fairlanes_set_warnings(fl_animation)
