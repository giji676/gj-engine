cmake_minimum_required(VERSION 3.23)

project(gj-engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  set(GJ_OS_DIR windows)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(GJ_OS_DIR macos)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(GJ_OS_DIR linux)
else()
  message(FATAL_ERROR "Unsupported CMAKE_SYSTEM_NAME '${CMAKE_SYSTEM_NAME}'")
endif()

include(cmake/dependencies.cmake)

gj_add_dependency(gj-model)
gj_add_dependency(gj-image)

file(GLOB_RECURSE GJ_ENGINE_CPP_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_executable(gj-engine
  ${GJ_ENGINE_CPP_SOURCES}
  "${CMAKE_CURRENT_SOURCE_DIR}/src/glad.c"
)

target_compile_options(gj-engine PRIVATE -Wall)

target_include_directories(gj-engine
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(gj-engine
  PRIVATE
    gj-model
    gj-image
    glm
)

if(WIN32)
  target_link_libraries(gj-engine
    PRIVATE
      SDL2::SDL2main
      SDL2::SDL2
      Freetype::Freetype
      OpenGL::GL
  )
  target_link_options(gj-engine PRIVATE -mwindows)
else()
  target_link_libraries(gj-engine
    PRIVATE
      PkgConfig::SDL2
      PkgConfig::Freetype
      OpenGL::GL
  )
endif()

set(GJ_DIST_DIR "${CMAKE_SOURCE_DIR}/dist/${GJ_OS_DIR}")
set_target_properties(gj-engine PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${GJ_DIST_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_DEBUG "${GJ_DIST_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_RELEASE "${GJ_DIST_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${GJ_DIST_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${GJ_DIST_DIR}"
)

if(WIN32)
  set(_gj_runtime_dlls
    "${GJ_SDL2_PREFIX}/bin/SDL2.dll"
    "${GJ_FREETYPE_PREFIX}/bin/libfreetype.dll"
  )
  foreach(_gj_dll_name IN ITEMS libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
    execute_process(
      COMMAND "${CMAKE_CXX_COMPILER}" -print-file-name=${_gj_dll_name}
      OUTPUT_VARIABLE _gj_dll_path
      OUTPUT_STRIP_TRAILING_WHITESPACE
      RESULT_VARIABLE _gj_dll_rc
      COMMAND_ERROR_IS_FATAL ANY
    )
    if(NOT _gj_dll_rc EQUAL 0
        OR _gj_dll_path STREQUAL "${_gj_dll_name}"
        OR NOT EXISTS "${_gj_dll_path}")
      message(FATAL_ERROR "missing runtime DLL: ${_gj_dll_name}")
    endif()
    list(APPEND _gj_runtime_dlls "${_gj_dll_path}")
  endforeach()
  foreach(_gj_dll IN LISTS _gj_runtime_dlls)
    if(NOT EXISTS "${_gj_dll}")
      message(FATAL_ERROR "missing runtime DLL: ${_gj_dll}")
    endif()
  endforeach()

  add_custom_command(TARGET gj-engine POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${GJ_DIST_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${_gj_runtime_dlls} "${GJ_DIST_DIR}/"
    COMMENT "Copying runtime DLLs next to gj-engine.exe"
    VERBATIM
  )
endif()
