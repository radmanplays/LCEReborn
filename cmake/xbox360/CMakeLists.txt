cmake_minimum_required(VERSION 3.24)
project(LCERebornXbox360Smoke NONE)

set(OXDK_DIR "$ENV{OXDK_DIR}" CACHE PATH "Path to a local OXDK checkout")
set(XDK_DIR "$ENV{XDK_DIR}" CACHE PATH "Path to a locally supplied Xbox 360 XDK")
set(LCE_XBOX360_THIRD_PARTY "${CMAKE_CURRENT_LIST_DIR}/../../build/third_party" CACHE PATH
    "Third-party sources laid out for the game build")
set(LCE_XBOX360_TITLE_ID "0x0" CACHE STRING
    "Homebrew title ID. 0x0 disables title-keyed save storage.")

if(NOT OXDK_DIR OR NOT EXISTS "${OXDK_DIR}/oxdk.mk" OR NOT EXISTS "${OXDK_DIR}/xbox360/xbox360.mk")
  message(FATAL_ERROR
    "OXDK was not found. Set OXDK_DIR to a local OXDK checkout containing oxdk.mk and xbox360/xbox360.mk.")
endif()

if(NOT XDK_DIR OR NOT EXISTS "${XDK_DIR}/lib/xbox/xboxkrnl.lib")
  message(FATAL_ERROR
    "Xbox 360 XDK was not found. Set XDK_DIR to a locally supplied XDK root containing lib/xbox/xboxkrnl.lib.")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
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

add_custom_target(xbox360_modules
  COMMAND "${CMAKE_COMMAND}" -E env "OXDK_LLVM=$ENV{OXDK_LLVM}"
          "${LCE_MAKE_EXECUTABLE}" -C "${LCE_SOURCE_ROOT}/source/platform/xbox360/modules_test"
          "OXDK_DIR=${OXDK_DIR}"
          "XDK_DIR=${XDK_DIR}"
          "OUTPUT_DIR=${CMAKE_BINARY_DIR}/modules"
  BYPRODUCTS "${CMAKE_BINARY_DIR}/modules/default.xex"
  COMMENT "Compiling and linking the concrete Xbox 360 platform modules with OXDK"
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

# The real game target is separate from the smoke diagnostic. Its sources are
# discovered from the shared game tree, but PC/Wii U/Switch backends are kept
# out. Preflight reports missing Xbox platform classes and active platform
# includes instead of dropping game units silently.
set(LCE_XBOX360_GAME_SOURCE_LIST "${CMAKE_BINARY_DIR}/game-sources.txt")
set(LCE_XBOX360_GAME_STAGE_DIR "${CMAKE_BINARY_DIR}/game-source")
set(LCE_XBOX360_GAME_OUTPUT_DIR "${CMAKE_BINARY_DIR}/game")
set(LCE_XBOX360_GAME_TOOL "${LCE_SOURCE_ROOT}/tools/xbox360/game_build.py")
execute_process(
  COMMAND "${Python3_EXECUTABLE}" "${LCE_XBOX360_GAME_TOOL}"
          --repo "${LCE_SOURCE_ROOT}"
          list --output "${LCE_XBOX360_GAME_SOURCE_LIST}"
  RESULT_VARIABLE LCE_XBOX360_LIST_RESULT
  OUTPUT_VARIABLE LCE_XBOX360_LIST_OUTPUT
  ERROR_VARIABLE LCE_XBOX360_LIST_ERROR)
if(NOT LCE_XBOX360_LIST_RESULT EQUAL 0)
  message(FATAL_ERROR "Could not build the Xbox 360 game source plan:\n${LCE_XBOX360_LIST_ERROR}")
endif()
message(STATUS "${LCE_XBOX360_LIST_OUTPUT}")

set(LCE_XBOX360_GAME_INCLUDES
  "-I${LCE_SOURCE_ROOT}/source"
  "-I${LCE_XBOX360_THIRD_PARTY}/boost"
  "-I${LCE_XBOX360_THIRD_PARTY}/curl/include"
  "-I${LCE_XBOX360_THIRD_PARTY}/stb"
  "-I${LCE_XBOX360_THIRD_PARTY}/zlib"
  "-I${LCE_XBOX360_THIRD_PARTY}/libpng"
  "-I${LCE_XBOX360_THIRD_PARTY}/libpng-wiiu"
  "-I${LCE_XBOX360_THIRD_PARTY}/rapidxml")
set(LCE_XBOX360_GAME_DEFINES
  "-DLCE_PLATFORM_XBOX360=1"
  "-DLCE_DEVELOPER_BUILD=0"
  "-DNDEBUG"
  "-DBOOST_ENABLE_ASSERT_HANDLER"
  "-DBOOST_NO_EXCEPTIONS")
string(JOIN " " LCE_XBOX360_GAME_CFLAGS ${LCE_XBOX360_GAME_INCLUDES} ${LCE_XBOX360_GAME_DEFINES})
string(JOIN " " LCE_XBOX360_GAME_CXXFLAGS
  "-std=c++14" ${LCE_XBOX360_GAME_INCLUDES} ${LCE_XBOX360_GAME_DEFINES})

add_custom_target(xbox360_game_plan
  COMMAND "${Python3_EXECUTABLE}" "${LCE_XBOX360_GAME_TOOL}"
          --repo "${LCE_SOURCE_ROOT}"
          list --output "${LCE_XBOX360_GAME_SOURCE_LIST}"
  COMMENT "Writing the explicit Xbox 360 game source plan"
  VERBATIM)

add_custom_target(xbox360_game
  COMMAND "${Python3_EXECUTABLE}" "${LCE_XBOX360_GAME_TOOL}"
          --repo "${LCE_SOURCE_ROOT}"
          preflight --sources "${LCE_XBOX360_GAME_SOURCE_LIST}"
          --third-party "${LCE_XBOX360_THIRD_PARTY}"
  COMMAND "${Python3_EXECUTABLE}" "${LCE_XBOX360_GAME_TOOL}"
          --repo "${LCE_SOURCE_ROOT}"
          stage --sources "${LCE_XBOX360_GAME_SOURCE_LIST}"
          --dest "${LCE_XBOX360_GAME_STAGE_DIR}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${LCE_XBOX360_GAME_OUTPUT_DIR}"
  COMMAND "${LCE_MAKE_EXECUTABLE}" -C "${LCE_XBOX360_GAME_STAGE_DIR}"
          "OXDK_DIR=${OXDK_DIR}"
          "XDK_DIR=${XDK_DIR}"
          "OUTPUT_DIR=${LCE_XBOX360_GAME_OUTPUT_DIR}"
          "XEX_TITLE=LCEReborn"
          "XEX_TITLE_ID=${LCE_XBOX360_TITLE_ID}"
          "CFLAGS=${LCE_XBOX360_GAME_CFLAGS}"
          "CXXFLAGS=${LCE_XBOX360_GAME_CXXFLAGS}"
  BYPRODUCTS "${LCE_XBOX360_GAME_OUTPUT_DIR}/default.xex"
  COMMENT "Preflighting and building the real LCEReborn Xbox 360 game target"
  VERBATIM)
