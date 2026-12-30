cmake_minimum_required(VERSION 3.24)
project(PhysXWasm LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
add_compile_options("-ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=.")
include(physx.cmake)
add_executable(physx-wasm physx_smoke.cpp)
target_compile_definitions(physx-wasm PRIVATE PORT_PHYSX_SMOKE_REACTOR=1)
target_compile_options(physx-wasm PRIVATE -O3 -flto -fno-exceptions -fno-rtti)
target_link_libraries(physx-wasm PRIVATE port_physx_sdk)
set_target_properties(physx-wasm PROPERTIES SUFFIX ".wasm")
target_link_options(physx-wasm PRIVATE -mexec-model=reactor -flto -O3
  "-Wl,--initial-memory=67108864,--max-memory=1073741824,--export-memory,--strip-all"
  "-Wl,-z,stack-size=1048576")
