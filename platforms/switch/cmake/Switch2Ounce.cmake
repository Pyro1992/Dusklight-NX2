# Toolchain file for the Switch 2 (kaiHEN) with the ounce devkit: the same as
# DevkitA64Libnx.cmake, with libounce in place of libnx and the Switch 2
# portlibs (OunceVK's Vulkan, drako3d) searched before the Switch 1 ones.
#
#   cmake --preset switch2-release
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ENV{DEVKITPRO})
  message(FATAL_ERROR "DEVKITPRO is not set; point it at the devkitPro install.")
endif()
set(DEVKITPRO "$ENV{DEVKITPRO}")
set(DEVKITA64 "${DEVKITPRO}/devkitA64")
set(NX_ROOT "${DEVKITPRO}/libounce")
set(SWITCH_PORTLIBS "${DEVKITPRO}/portlibs/switch")
set(SWITCH2_PORTLIBS "${DEVKITPRO}/portlibs/switch2")
set(OUNCE_PORTLIBS "${SWITCH2_PORTLIBS}")
set(DUSK_SWITCH2 ON CACHE BOOL "Switch 2 (libounce) build" FORCE)

set(CMAKE_SYSTEM_NAME NintendoSwitch)
set(CMAKE_SYSTEM_VERSION "DKA-NX-19")
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(SWITCH TRUE)
set(NINTENDO_SWITCH2 TRUE)

# libounce's Platform/NintendoSwitch.cmake (NX_ROOT = libounce, __SWITCH2__) comes first.
list(APPEND CMAKE_MODULE_PATH "${NX_ROOT}/cmake" "${DEVKITPRO}/cmake")

macro(_dusk_find_cross_tool variable program)
  find_program(${variable} NAMES ${program} HINTS "${DEVKITA64}/bin" NO_DEFAULT_PATH REQUIRED)
endmacro()
_dusk_find_cross_tool(CMAKE_C_COMPILER aarch64-none-elf-gcc)
_dusk_find_cross_tool(CMAKE_CXX_COMPILER aarch64-none-elf-g++)
_dusk_find_cross_tool(CMAKE_ASM_COMPILER aarch64-none-elf-gcc)
_dusk_find_cross_tool(CMAKE_AR aarch64-none-elf-gcc-ar)
_dusk_find_cross_tool(CMAKE_RANLIB aarch64-none-elf-gcc-ranlib)

list(APPEND CMAKE_PROGRAM_PATH "${DEVKITPRO}/tools/bin" "${DEVKITA64}/bin")
find_program(NX_ELF2NRO_EXE NAMES elf2nro HINTS "${DEVKITPRO}/tools/bin" NO_DEFAULT_PATH)
find_program(NX_NACPTOOL_EXE NAMES nacptool HINTS "${DEVKITPRO}/tools/bin" NO_DEFAULT_PATH)
find_file(NX_DEFAULT_ICON NAMES default_icon.jpg HINTS "${NX_ROOT}" NO_CMAKE_FIND_ROOT_PATH)

set(CMAKE_FIND_ROOT_PATH "${DEVKITPRO}" "${DEVKITA64}" "${SWITCH2_PORTLIBS}" "${SWITCH_PORTLIBS}" "${NX_ROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(CMAKE_INSTALL_PREFIX "${SWITCH2_PORTLIBS}" CACHE PATH "Install prefix")
set(CMAKE_PREFIX_PATH "${SWITCH2_PORTLIBS};${SWITCH_PORTLIBS}" CACHE PATH "Find prefix")
find_program(PKG_CONFIG_EXECUTABLE NAMES aarch64-none-elf-pkg-config HINTS "${SWITCH2_PORTLIBS}/bin" "${SWITCH_PORTLIBS}/bin" NO_DEFAULT_PATH)

set_property(GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS FALSE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# libounce first, then the Switch 2 portlibs, then the Switch 1 ones; never libnx.
add_compile_options(-fPIE "-I${NX_ROOT}/include" "-I${SWITCH2_PORTLIBS}/include")
add_link_options("-fPIE" "-L${NX_ROOT}/lib" "-L${SWITCH2_PORTLIBS}/lib")
add_compile_definitions(SWITCH __SWITCH__=1 __SWITCH2__=1 DUSK_PLATFORM_SWITCH=1 DUSK_SWITCH2=1 TARGET_SWITCH=1 _DEFAULT_SOURCE)
