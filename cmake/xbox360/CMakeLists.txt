cmake_minimum_required(VERSION 3.24)
project(LCERebornXbox360Smoke NONE)

set(OXDK_DIR "$ENV{OXDK_DIR}" CACHE PATH "Path to a local OXDK checkout")
set(XDK_DIR "$ENV{XDK_DIR}" CACHE PATH "Path to a locally supplied Xbox 360 XDK")

if(NOT OXDK_DIR OR NOT EXISTS "${OXDK_DIR}/oxdk.mk" OR NOT EXISTS "${OXDK_DIR}/xbox360/xbox360.mk")
  message(FATAL_ERROR
    "OXDK was not found. Set OXDK_DIR to a local OXDK checkout containing oxdk.mk and xbox360/xbox360.mk.")
endif()

if(NOT XDK_DIR OR NOT EXISTS "${XDK_DIR}/lib/xbox/xboxkrnl.lib")
  message(FATAL_ERROR
    "Xbox 360 XDK was not found. Set XDK_DIR to a locally supplied XDK root containing lib/xbox/xboxkrnl.lib.")
endif()

find_program(LCE_MAKE_EXECUTABLE NAMES gmake make REQUIRED)

get_filename_component(OXDK_DIR "${OXDK_DIR}" REALPATH)
get_filename_component(XDK_DIR "${XDK_DIR}" REALPATH)
get_filename_component(LCE_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." REALPATH)
set(LCE_XBOX360_SMOKE_DIR "${LCE_SOURCE_ROOT}/source/platform/xbox360/smoke")
set(LCE_XBOX360_SMOKE_BUILD_DIR "${CMAKE_BINARY_DIR}/smoke-source")
set(LCE_XBOX360_XEX "${CMAKE_BINARY_DIR}/default.xex")

add_custom_target(xbox360_smoke
  COMMAND "${CMAKE_COMMAND}" -E copy_directory
          "${LCE_XBOX360_SMOKE_DIR}" "${LCE_XBOX360_SMOKE_BUILD_DIR}"
  COMMAND "${LCE_MAKE_EXECUTABLE}" -C "${LCE_XBOX360_SMOKE_BUILD_DIR}"
          "OXDK_DIR=${OXDK_DIR}"
          "XDK_DIR=${XDK_DIR}"
          "OXDK_TARGET=xbox360"
          "XENON_ABI=1"
          "OUTPUT_DIR=${CMAKE_BINARY_DIR}"
  BYPRODUCTS "${LCE_XBOX360_XEX}"
  COMMENT "Building the minimal Xbox 360 XEX2 smoke title with OXDK"
  VERBATIM)

add_custom_target(xbox360_doctor
  COMMAND "${CMAKE_COMMAND}" -E env "XDK_DIR=${XDK_DIR}" "${OXDK_DIR}/oxdk" doctor
  WORKING_DIRECTORY "${OXDK_DIR}"
  COMMENT "Checking local OXDK/XDK discovery"
  VERBATIM)

foreach(LCE_OXDK_SAMPLE IN ITEMS abitest d3dclear title)
  set(LCE_OXDK_SAMPLE_DIR "${CMAKE_BINARY_DIR}/sample-source/${LCE_OXDK_SAMPLE}")
  if(LCE_OXDK_SAMPLE STREQUAL "d3dclear")
    set(LCE_OXDK_SAMPLE_ABI 0)
  else()
    set(LCE_OXDK_SAMPLE_ABI 1)
  endif()
  add_custom_target(xbox360_${LCE_OXDK_SAMPLE}
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${OXDK_DIR}/xbox360/samples/${LCE_OXDK_SAMPLE}" "${LCE_OXDK_SAMPLE_DIR}"
    COMMAND "${LCE_MAKE_EXECUTABLE}" -C "${LCE_OXDK_SAMPLE_DIR}"
            "OXDK_DIR=${OXDK_DIR}"
            "XDK_DIR=${XDK_DIR}"
            "OXDK_TARGET=xbox360"
            "XENON_ABI=${LCE_OXDK_SAMPLE_ABI}"
            "OUTPUT_DIR=${CMAKE_BINARY_DIR}/samples/${LCE_OXDK_SAMPLE}"
    BYPRODUCTS "${CMAKE_BINARY_DIR}/samples/${LCE_OXDK_SAMPLE}/default.xex"
    COMMENT "Building OXDK Xbox 360 ${LCE_OXDK_SAMPLE} sample"
    VERBATIM)
endforeach()
