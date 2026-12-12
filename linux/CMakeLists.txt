cmake_minimum_required(VERSION 3.24)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_COMPILER "clang" CACHE STRING "C compiler" FORCE)
set(CMAKE_CXX_COMPILER "clang++" CACHE STRING "C++ compiler" FORCE)

# set (CMAKE_C_FLAGS "" CACHE STRING "C flags" FORCE)
# set (CMAKE_CXX_FLAGS "" CACHE STRING "C++ flags" FORCE)

project(LunaDInput LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
set(CMAKE_INSTALL_RPATH "$ORIGIN/../../rt")
set(CMAKE_BUILD_RPATH "$ORIGIN/../../rt")
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)

# Optional: keep the source tree clean by using an out-of-source build.
if("${CMAKE_SOURCE_DIR}" STREQUAL "${CMAKE_BINARY_DIR}")
    message(WARNING "In-source build detected. It is recommended to build in a separate directory.")
endif()

get_filename_component(SRC_ROOT ${CMAKE_SOURCE_DIR}/.. ABSOLUTE)
set(SRC_DIR ${SRC_ROOT})

set(DOWS ${CMAKE_SOURCE_DIR}/dows-release)

add_compile_options(
    -mssse3
    -fms-extensions
    -ivfsoverlay ${DOWS}/win.yaml
    -Wall -Wextra
    -Wno-missing-field-initializers
    -Wno-empty-body
    -Wno-unused-parameter
    -Wno-nan-infinity-disabled
    -ffast-math
    -ggdb
)

# TODO: enable LTO for Release when ready.
# add_compile_options($<$<CONFIG:Release>:-flto=thin>)

set(RC_FILE "${SRC_DIR}/Luna's DirectInput8/Luna's DirectInput8.rc")
set(RES_FILE "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/LunaDInput.res")
add_custom_command(
    OUTPUT ${RES_FILE}
    COMMAND env ASAN_OPTIONS=detect_leaks=0 ${DOWS}/wrc
        -I${SRC_DIR}/LunaDInput
        -I${DOWS}/include
        -I${DOWS}/idl
        -o ${RES_FILE}
        ${RC_FILE}
    DEPENDS ${RC_FILE} "${SRC_DIR}/Luna's DirectInput8/resource.h"
    COMMENT "Compiling UI.rc with wrc"
    VERBATIM
)
add_custom_target(LunaDInput_res ALL DEPENDS ${RES_FILE})

set(LunaDInput_SOURCES
    "${SRC_DIR}/Luna's DirectInput8/config.c"
    "${SRC_DIR}/Luna's DirectInput8/directinput.c"
    "${SRC_DIR}/Luna's DirectInput8/dllmain.c"
    "${SRC_DIR}/Luna's DirectInput8/gui.c"
)

add_library(LunaDInput SHARED ${LunaDInput_SOURCES})

target_compile_definitions(LunaDInput PRIVATE
    LunaDInput_EXPORTS NOMINMAX _GNU_SOURCE
    DOWS __WINESRC__ WINE_UNICODE_NATIVE WINE_UNIX_LIB _M_X64
    WINVER=0x0600 _WIN32_WINNT=0x0600 _WIN32_IE=0x0600 _RICHEDIT_VER=0x0300
    _CRT_SECURE_NO_WARNINGS _ATL_NO_DOCHOSTUIHANDLER _WCHAR_T_DEFINED _WCTYPE_T_DEFINED
)

target_include_directories(LunaDInput PRIVATE
    /dows
    ${SRC_DIR}/LunaDInput
    ${DOWS}/include
    ${DOWS}/include/ddk
    ${DOWS}/include/atl
    ${DOWS}/idl
)

target_link_libraries(LunaDInput PRIVATE
    ${DOWS}/lib/libdinput.so
    ${DOWS}/libatl.a
    m
)

target_link_options(LunaDInput PRIVATE
    "-Wl,--version-script=${CMAKE_SOURCE_DIR}/dinput.sym")

add_dependencies(LunaDInput LunaDInput_res)
