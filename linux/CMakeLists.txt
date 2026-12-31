cmake_minimum_required(VERSION 3.24)

set(CMAKE_C_COMPILER "clang" CACHE STRING "C compiler" FORCE)
set(CMAKE_CXX_COMPILER "clang++" CACHE STRING "C++ compiler" FORCE)
project(LunaDInput LANGUAGES C CXX)

set(DOWS "${CMAKE_SOURCE_DIR}/dows-release" CACHE PATH "SDK of dows")
include(${DOWS}/cmake/dows.cmake)

set(SRC_DIR "${CMAKE_SOURCE_DIR}/../Luna's DirectInput8")

add_library(LunaDInput SHARED
    "${SRC_DIR}/config.c"
    "${SRC_DIR}/directinput.c"
    "${SRC_DIR}/dllmain.c"
    "${SRC_DIR}/gui.c"
)

target_compile_options(LunaDInput PRIVATE
    -Wall -Wextra
    -Wno-missing-field-initializers
    -Wno-empty-body
    -Wno-unused-parameter
    -Wno-nan-infinity-disabled
    -ffast-math
)
target_compile_definitions(LunaDInput PRIVATE LunaDInput_EXPORTS NOMINMAX _GNU_SOURCE)
target_link_libraries(LunaDInput PRIVATE dows::dinput dows::atl m)

dows_target(LunaDInput SYM dinput.sym RC "${SRC_DIR}/Luna's DirectInput8.rc")
