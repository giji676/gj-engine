# First-party submodules and third-party link targets.
# This file does not download anything. Run ./scripts/fetch-deps.sh for that.

function(gj_add_dependency name)
  set(_src "${CMAKE_SOURCE_DIR}/deps/${name}")
  if(NOT EXISTS "${_src}/CMakeLists.txt")
    message(FATAL_ERROR
      "deps/${name}/CMakeLists.txt was not found. Run ./scripts/fetch-deps.sh submodules")
  endif()
  add_subdirectory(
    "${_src}"
    "${CMAKE_BINARY_DIR}/_deps/${name}"
    EXCLUDE_FROM_ALL
  )
endfunction()

# Vendored headers live at include/glm and are included as <glm/...>.
add_library(glm INTERFACE)
target_include_directories(glm INTERFACE "${CMAKE_SOURCE_DIR}/include")

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  set(GJ_MINGW_TRIPLE "x86_64-w64-mingw32")
  set(GJ_SDL2_PREFIX "${CMAKE_SOURCE_DIR}/deps/SDL2/${GJ_MINGW_TRIPLE}")
  set(GJ_FREETYPE_PREFIX "${CMAKE_SOURCE_DIR}/deps/freetype/${GJ_MINGW_TRIPLE}")

  # Cross builds set CMAKE_FIND_ROOT_PATH_MODE_PACKAGE to ONLY, so the
  # fetched prefixes must be searched explicitly.
  find_package(SDL2 CONFIG REQUIRED
    PATHS "${GJ_SDL2_PREFIX}"
    NO_DEFAULT_PATH
    NO_CMAKE_FIND_ROOT_PATH
  )
  # The imported target publishes include/SDL2. Sources use <SDL2/SDL.h>,
  # which also needs the parent include directory (SDL2_INCLUDE_DIRS).
  if(TARGET SDL2::SDL2 AND SDL2_INCLUDE_DIRS)
    set_property(TARGET SDL2::SDL2
      PROPERTY INTERFACE_INCLUDE_DIRECTORIES "${SDL2_INCLUDE_DIRS}")
  endif()

  # FreeType's config requests a CMake policy older than 3.5. CMake 4
  # rejects that unless a minimum policy version is set.
  set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
  find_package(Freetype CONFIG REQUIRED
    PATHS "${GJ_FREETYPE_PREFIX}"
    NO_DEFAULT_PATH
    NO_CMAKE_FIND_ROOT_PATH
  )
  if(TARGET freetype)
    set_target_properties(freetype PROPERTIES
      MAP_IMPORTED_CONFIG_RELWITHDEBINFO Release
      MAP_IMPORTED_CONFIG_MINSIZEREL Release
      MAP_IMPORTED_CONFIG_DEBUG Release
    )
  endif()

  find_package(OpenGL REQUIRED)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
  pkg_check_modules(Freetype REQUIRED IMPORTED_TARGET freetype2)
  find_package(OpenGL REQUIRED)
else()
  message(FATAL_ERROR "Unsupported CMAKE_SYSTEM_NAME '${CMAKE_SYSTEM_NAME}'")
endif()
