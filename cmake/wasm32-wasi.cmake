# Toolchain: clang targeting wasm32-wasip1 with a WASI sysroot that provides libc and libc++.
# Homebrew: `brew install llvm lld wasi-libc wasi-runtimes`. Override PORT_WASI_SYSROOT / PORT_CLANG if needed.
set(CMAKE_SYSTEM_NAME WASI)
set(CMAKE_SYSTEM_VERSION 1)
set(CMAKE_SYSTEM_PROCESSOR wasm32)
list(
  APPEND
  CMAKE_TRY_COMPILE_PLATFORM_VARIABLES
  PORT_CLANG
  PORT_WASM_LD
  PORT_WASI_SYSROOT
  PORT_WASI_SDK
  PORT_WASM_THREADS)
if(NOT PORT_WASI_SDK AND DEFINED ENV{PORT_WASI_SDK})
  set(PORT_WASI_SDK "$ENV{PORT_WASI_SDK}")
endif()
if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64|ARM64)$")
  set(_port_wasi_arch arm64)
else()
  set(_port_wasi_arch x86_64)
endif()
if(CMAKE_HOST_APPLE)
  set(_port_wasi_os macos)
else()
  set(_port_wasi_os linux)
endif()
set(_port_wasi_pinned
    "${CMAKE_CURRENT_LIST_DIR}/../build/toolchains/wasi-sdk-34.0-${_port_wasi_arch}-${_port_wasi_os}")
if(NOT PORT_WASI_SDK AND EXISTS "${_port_wasi_pinned}")
  set(PORT_WASI_SDK "${_port_wasi_pinned}")
endif()

find_program(
  PORT_CLANG
  NAMES clang++
  HINTS ${PORT_WASI_SDK}/bin
        /opt/homebrew/opt/llvm/bin
        /usr/local/opt/llvm/bin
        /usr/lib/llvm-23/bin
        /usr/lib/llvm-22/bin
        /usr/lib/llvm-21/bin
        REQUIRED
        NO_CACHE)
# The SDK's own linker must match its compiler; a cached system wasm-ld from an earlier configure would
# reject the SDK's newer bitcode.
if(PORT_WASI_SDK AND EXISTS "${PORT_WASI_SDK}/bin/wasm-ld")
  set(PORT_WASM_LD
      "${PORT_WASI_SDK}/bin/wasm-ld"
      CACHE FILEPATH "wasm-ld matching PORT_CLANG" FORCE)
endif()
find_program(
  PORT_WASM_LD
  NAMES wasm-ld
  HINTS ${PORT_WASI_SDK}/bin /opt/homebrew/bin /opt/homebrew/opt/lld/bin /usr/local/bin REQUIRED)
if(NOT PORT_WASI_SYSROOT)
  foreach(candidate "${PORT_WASI_SDK}/share/wasi-sysroot" /opt/homebrew/share/wasi-sysroot
                    /usr/local/share/wasi-sysroot /opt/wasi-sdk/share/wasi-sysroot)
    if(EXISTS ${candidate})
      set(PORT_WASI_SYSROOT ${candidate})
      break()
    endif()
  endforeach()
endif()
if(NOT PORT_WASI_SYSROOT)
  message(FATAL_ERROR "No WASI sysroot found; set PORT_WASI_SYSROOT")
endif()

set(CMAKE_CXX_COMPILER "${PORT_CLANG}")
if(PORT_WASM_THREADS)
  set(CMAKE_CXX_COMPILER_TARGET wasm32-wasip1-threads)
else()
  set(CMAKE_CXX_COMPILER_TARGET wasm32-wasip1)
endif()
set(CMAKE_SYSROOT "${PORT_WASI_SYSROOT}")
set(CMAKE_CXX_FLAGS_INIT "-fno-exceptions -fno-rtti")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=${PORT_WASM_LD}")
if(PORT_WASM_THREADS)
  string(APPEND CMAKE_CXX_FLAGS_INIT " -pthread")
  string(APPEND CMAKE_EXE_LINKER_FLAGS_INIT " -pthread -Wl,--import-memory")
endif()
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
