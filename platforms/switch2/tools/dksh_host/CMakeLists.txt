# dksh_cache (host): native/data/initial_pipeline_cache.db -> initial_dksh_cache.bin, the offline DKSH
# cache of the deko3d renderer (docs/DEKO3D_MIGRATION_PLAN.md, phase 1 and section 6). Links:
#   - Aurora's GX shader generator (lib/gx/shader.cpp, shader_info.cpp) from a copy of Aurora at
#     native/'s pin with native/patches/aurora and switch/native/aurora/patches applied, as the NRO;
#   - Tint's WGSL reader and GLSL writer from a copy of the NRO build's Dawn source (all of
#     switch/dawn/patches already applied there by the NRO's configure, including the Tint options
#     depth_zero_to_one and disable_position_y_negation), so both translate alike;
#   - uamlib (switch/uam) and the shared deko3d shader code (switch/deko).
# Built and run by build.sh in a Debian container (Containerfile). Inputs come as cache variables:
#   COS_DKSH_AURORA_SRC  Aurora at the pin (build/aurora-3227d76)
#   COS_DKSH_DAWN_SRC    the NRO build's Dawn source (build/switch-dawn-src/<key>)
#   FETCHCONTENT_SOURCE_DIR_FMT / _XXHASH  local copies of Aurora's fmt and xxHash pins (optional)
cmake_minimum_required(VERSION 3.28)
project(dksh_cache C CXX)
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif ()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)  # no C++20 modules (and no clang-scan-deps in the image)

set(COS_DKSH_AURORA_SRC "" CACHE PATH "Aurora at native/'s pin")
set(COS_DKSH_DAWN_SRC "" CACHE PATH "the Switch build's (patched) Dawn source tree")
if (NOT EXISTS "${COS_DKSH_AURORA_SRC}/lib/gx/shader.cpp")
    message(FATAL_ERROR "dksh_cache: COS_DKSH_AURORA_SRC (${COS_DKSH_AURORA_SRC}) is not an Aurora checkout")
endif ()
if (NOT EXISTS "${COS_DKSH_DAWN_SRC}/src/tint/lang/glsl/writer/writer.h")
    message(FATAL_ERROR "dksh_cache: COS_DKSH_DAWN_SRC (${COS_DKSH_DAWN_SRC}) is not a Dawn source tree")
endif ()

# ---- Dawn: a copy without the parts Tint does not need ---------------------------------------------
# The source must carry switch/dawn/patches' Tint options (dawn-switch-tint-depth-zero-to-one.patch,
# dawn-switch-tint-position-y-up.patch): the NRO's configure applies all of them the first time.
file(READ "${COS_DKSH_DAWN_SRC}/src/tint/lang/glsl/writer/common/options.h" _tint_options)
if (NOT _tint_options MATCHES "depth_zero_to_one" OR NOT _tint_options MATCHES "disable_position_y_negation")
    message(FATAL_ERROR "dksh_cache: ${COS_DKSH_DAWN_SRC} lacks switch/dawn/patches' Tint options; "
            "configure the Switch build once (scripts/switch/build_native.sh)")
endif ()
set(_dawn_copy "${CMAKE_BINARY_DIR}/dawn-src")
file(SHA256 "${COS_DKSH_DAWN_SRC}/src/tint/lang/glsl/writer/common/options.h" _opt_hash)
file(SHA256 "${COS_DKSH_DAWN_SRC}/src/tint/lang/glsl/writer/raise/raise.cc" _raise_hash)
file(SHA256 "${COS_DKSH_DAWN_SRC}/src/tint/lang/glsl/writer/raise/shader_io.cc" _io_hash)
# bump the "copy" number when the copy rules below change
set(_dawn_stamp "copy 3\n${COS_DKSH_DAWN_SRC}\n${_opt_hash}\n${_raise_hash}\n${_io_hash}\n")
set(_dawn_previous "")
if (EXISTS "${_dawn_copy}.stamp")
    file(READ "${_dawn_copy}.stamp" _dawn_previous)
endif ()
if (NOT EXISTS "${_dawn_copy}" OR NOT _dawn_previous STREQUAL _dawn_stamp)
    file(REMOVE_RECURSE "${_dawn_copy}" "${_dawn_copy}.stamp")
    message(STATUS "dksh_cache: copying Dawn's source (Tint and what its CMake needs)")
    # third_party trees Tint and Dawn's CMake (all backends off) do not need
    set(_dawn_skip angle swiftshader directx-shader-compiler directx-headers OpenGL-Registry
            EGL-Registry glslang protobuf libprotobuf-mutator gn emsdk depot_tools catapult
            llvm-libc libc\\+\\+ libc\\+\\+abi vulkan-deps vulkan-headers vulkan-loader vulkan-tools
            vulkan-utility-libraries vulkan-validation-layers googletest google_benchmark
            benchmark_shaders glfw3 dxc renderdoc partition_alloc fuzztest libFuzzer node-addon-api
            node-api-headers gpuweb langsvr libdrm mesa meson khronos jsoncpp spirv-tools
            agility-sdk clang-format closure_compiler)
    list(JOIN _dawn_skip "|" _dawn_skip)
    string(REGEX REPLACE "([][+.*()^$?|\\])" "\\\\\\1" _src_re "${COS_DKSH_DAWN_SRC}")
    file(COPY "${COS_DKSH_DAWN_SRC}/" DESTINATION "${_dawn_copy}"
            PATTERN ".git" EXCLUDE REGEX "^${_src_re}/(docs|test|webgpu-cts)$" EXCLUDE
            REGEX "^${_src_re}/third_party/(${_dawn_skip})$" EXCLUDE)
    file(WRITE "${_dawn_copy}.stamp" "${_dawn_stamp}")
endif ()

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_MONOLITHIC_LIBRARY OFF CACHE STRING "" FORCE)
set(DAWN_BUILD_PROTOBUF OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_FUZZERS OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_NODE_BINDINGS OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_OPENGLES OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_DESKTOP_GL OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_VULKAN OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_NULL ON CACHE BOOL "" FORCE)
set(DAWN_ENABLE_D3D11 OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_D3D12 OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_METAL OFF CACHE BOOL "" FORCE)
set(DAWN_USE_X11 OFF CACHE BOOL "" FORCE)
set(DAWN_USE_WAYLAND OFF CACHE BOOL "" FORCE)
set(DAWN_USE_GLFW OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_SPIRV_VALIDATION OFF CACHE BOOL "" FORCE)
set(DAWN_FETCH_DEPENDENCIES OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_CMD_TOOLS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_FUZZERS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_SPV_READER OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_SPV_WRITER OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_HLSL_WRITER OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_MSL_WRITER OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_GLSL_VALIDATOR OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_GLSL_WRITER ON CACHE BOOL "" FORCE)
set(TINT_BUILD_WGSL_READER ON CACHE BOOL "" FORCE)
set(TINT_BUILD_WGSL_WRITER ON CACHE BOOL "" FORCE)
set(TINT_BUILD_IR_BINARY OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_TINTD OFF CACHE BOOL "" FORCE)
add_subdirectory("${_dawn_copy}" "${CMAKE_BINARY_DIR}/dawn" EXCLUDE_FROM_ALL SYSTEM)

# ---- Aurora: the NRO's patched copy, only its GX shader generator (and attr_fmt.cpp) is compiled -----------------------
set(_aurora_copy "${COS_DKSH_AURORA_SRC}")

include(FetchContent)
# Aurora's pins (extern/CMakeLists.txt)
FetchContent_Declare(fmt
        URL https://github.com/fmtlib/fmt/archive/refs/tags/12.1.0.tar.gz
        URL_HASH SHA256=ea7de4299689e12b6dddd392f9896f08fb0777ac7168897a244a6d6085043fea
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE EXCLUDE_FROM_ALL)
FetchContent_Declare(xxhash
        URL https://github.com/Cyan4973/xxHash/archive/refs/tags/v0.8.3.tar.gz
        URL_HASH SHA256=aae608dfe8213dfd05d909a57718ef82f30722c392344583d3f39050c7f29a80
        SOURCE_SUBDIR cmake_unofficial DOWNLOAD_EXTRACT_TIMESTAMP FALSE EXCLUDE_FROM_ALL)
set(XXHASH_BUILD_XXHSUM OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(fmt xxhash)

add_library(dksh_aurora_gx STATIC
        "${_aurora_copy}/lib/gx/shader.cpp"
        "${_aurora_copy}/lib/gx/shader_info.cpp"
        "${_aurora_copy}/lib/gx/attr_fmt.cpp")
target_include_directories(dksh_aurora_gx PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"  # tracy/Tracy.hpp without Tracy
        "${_aurora_copy}/include" "${_aurora_copy}/lib")
target_compile_definitions(dksh_aurora_gx PUBLIC AURORA TARGET_PC AURORA_ENABLE_GX WEBGPU_DAWN)
target_compile_options(dksh_aurora_gx PRIVATE -w)
target_link_libraries(dksh_aurora_gx PUBLIC fmt::fmt xxHash::xxhash absl::flat_hash_map absl::flat_hash_set
        dawn::dawncpp_headers)

# ---- the tool: Alex's deko3d shader translation, uam2 (command line) as the compiler -----------------
set(ALEX_DEKO "${COS_DKSH_AURORA_SRC}/lib/deko")
set(SQLITE_SRC "" CACHE PATH "folder with sqlite3.c")
add_library(dksh_sqlite STATIC "${SQLITE_SRC}/sqlite3.c")
target_include_directories(dksh_sqlite PUBLIC "${SQLITE_SRC}")
target_compile_options(dksh_sqlite PRIVATE -w)
find_package(ZLIB REQUIRED)
add_executable(dksh_cache dksh_cache.cpp aurora_host.cpp uam_cli.cpp
        "${ALEX_DEKO}/shader_translate.cpp" "${ALEX_DEKO}/mpl/dksh_file.cpp")
target_compile_definitions(dksh_cache PRIVATE __SWITCH2__=1)
target_include_directories(dksh_cache PRIVATE "${ALEX_DEKO}" "${ALEX_DEKO}/mpl" "${ALEX_DEKO}/switch2/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/include" "${_dawn_copy}" "${_dawn_copy}/include")
target_compile_options(dksh_cache PRIVATE -Wall -Wno-unused-parameter)
set_source_files_properties(aurora_host.cpp PROPERTIES COMPILE_OPTIONS "-Wno-deprecated-copy-with-user-provided-copy")
target_link_libraries(dksh_cache PRIVATE dksh_aurora_gx tint_api tint_lang_glsl_writer
        tint_lang_wgsl_reader tint_lang_wgsl_inspector ZLIB::ZLIB dksh_sqlite pthread dl)
