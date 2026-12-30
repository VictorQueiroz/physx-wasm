# CPU PhysX compiled from the pinned source (fetch.sh) with this project's own compiler: native Clang for
# tests and Clang/wasm-ld with the WASI sysroot for the browser reactor. No GPU, PVD, OmniPVD or
# Emscripten paths; the WASI build replaces the POSIX thread/socket layer with platform/wasi.
set(PORT_PHYSX_DIR ${CMAKE_CURRENT_LIST_DIR})
set(PORT_PHYSX_SDK ${PORT_PHYSX_DIR}/sdk/physx)
execute_process(COMMAND sh ${PORT_PHYSX_DIR}/fetch.sh RESULT_VARIABLE port_physx_fetch)
if(NOT port_physx_fetch EQUAL 0)
  message(FATAL_ERROR "Fetching the pinned PhysX SDK failed (fetch.sh)")
endif()
set_property(
  DIRECTORY
  APPEND
  PROPERTY CMAKE_CONFIGURE_DEPENDS ${PORT_PHYSX_DIR}/PINNED)
file(GLOB PORT_PHYSX_PATCHES CONFIGURE_DEPENDS ${PORT_PHYSX_DIR}/patches/*.patch)
set_property(
  DIRECTORY
  APPEND
  PROPERTY CMAKE_CONFIGURE_DEPENDS ${PORT_PHYSX_PATCHES})

set(PORT_PHYSX_SRC ${PORT_PHYSX_SDK}/source)
set(PORT_PHYSX_MODULES
    foundation
    common
    geomutils
    lowlevel
    lowlevelaabb
    lowleveldynamics
    simulationcontroller
    scenequery
    physx
    task
    physxcharacterkinematic
    physxextensions)
set(PORT_PHYSX_SOURCES)
foreach(module ${PORT_PHYSX_MODULES})
  file(GLOB_RECURSE found CONFIGURE_DEPENDS ${PORT_PHYSX_SRC}/${module}/*.cpp)
  list(APPEND PORT_PHYSX_SOURCES ${found})
endforeach()
# Out of scope for the CPU build: OS-specific layers we replace, GPU/CUDA, PhysX Visual Debugger
# transports, serialization and the tetrahedral/deformable authoring tools.
list(FILTER PORT_PHYSX_SOURCES EXCLUDE REGEX
     "/(windows|gpu[a-z]*|cudamanager|pvd|omnipvd|serialization|tet)/")
list(
  FILTER
  PORT_PHYSX_SOURCES
  EXCLUDE
  REGEX
  "/(PvdMetaDataPvdBinding|PvdPhysicsClient|NpPvdSceneClient|NpPvdSceneQueryCollector|ExtPvd|ExtPvdClient|ExtTetMakerExt|ExtTetrahedronMeshExt|ExtRemeshingExt|ExtDeformableSurfaceExt|ExtDeformableVolumeExt|ExtDeformableSkinning|ExtParticleExt|ExtCpuWorkerThread|ExtDefaultCpuDispatcher|ExtSerialization|ExtCollection|ExtPxStringTable|ExtDefaultStreams|ExtExtensions)\\.cpp$"
)
if(CMAKE_SYSTEM_NAME STREQUAL "WASI")
  list(FILTER PORT_PHYSX_SOURCES EXCLUDE REGEX "/foundation/unix/")
  file(GLOB PORT_PHYSX_PLATFORM CONFIGURE_DEPENDS ${PORT_PHYSX_DIR}/platform/wasi/*.cpp)
  if(PORT_WASM_THREADS)
    list(FILTER PORT_PHYSX_PLATFORM EXCLUDE REGEX "/FdWasi(Atomic|Mutex|SList|Sync|Thread)\\.cpp$")
    file(GLOB PORT_PHYSX_SHARED_PLATFORM CONFIGURE_DEPENDS
         ${PORT_PHYSX_DIR}/platform/wasi_threads/*.cpp)
    list(APPEND PORT_PHYSX_PLATFORM ${PORT_PHYSX_SHARED_PLATFORM})
  endif()
  list(APPEND PORT_PHYSX_SOURCES ${PORT_PHYSX_PLATFORM})
else()
  list(FILTER PORT_PHYSX_SOURCES EXCLUDE REGEX "/foundation/unix/(FdUnixSocket)\\.cpp$")
endif()

# Bionic has no POSIX priority-ceiling mutexes; its priority-inheritance API also
# starts at API 28. Preserve the SDK's ordinary recursive mutex implementation on
# Android without editing the pinned source or importing a newer API at startup.
if(ANDROID)
  list(FILTER PORT_PHYSX_SOURCES EXCLUDE REGEX "/foundation/unix/FdUnixMutex\\.cpp$")
  file(READ "${PORT_PHYSX_SRC}/foundation/unix/FdUnixMutex.cpp" PORT_ANDROID_MUTEX)
  string(REPLACE "#if PX_LINUX" "#if PX_LINUX && !defined(__ANDROID__)" PORT_ANDROID_MUTEX
                 "${PORT_ANDROID_MUTEX}")
  file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/FdAndroidMutex.cpp" CONTENT
       "${PORT_ANDROID_MUTEX}" @ONLY)
  list(APPEND PORT_PHYSX_SOURCES "${CMAKE_CURRENT_BINARY_DIR}/FdAndroidMutex.cpp")
  list(FILTER PORT_PHYSX_SOURCES EXCLUDE REGEX "/foundation/unix/FdUnixThread\\.cpp$")
  file(READ "${PORT_PHYSX_SRC}/foundation/unix/FdUnixThread.cpp" PORT_ANDROID_THREAD)
  string(REPLACE "<bits/local_lim.h>" "<limits.h>" PORT_ANDROID_THREAD "${PORT_ANDROID_THREAD}")
  # Bionic intentionally has no asynchronous pthread cancellation. The host's
  # InlineDispatcher creates no SDK workers; any future worker must honor quit.
  string(REPLACE "pthread_cancel(getThread(this)->thread);" "{ signalQuit(); waitForQuit(); }"
                 PORT_ANDROID_THREAD "${PORT_ANDROID_THREAD}")
  file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/FdAndroidThread.cpp" CONTENT
       "${PORT_ANDROID_THREAD}" @ONLY)
  list(APPEND PORT_PHYSX_SOURCES "${CMAKE_CURRENT_BINARY_DIR}/FdAndroidThread.cpp")
endif()

add_library(port_physx_sdk STATIC ${PORT_PHYSX_SOURCES})
if(ANDROID AND ANDROID_ABI MATCHES "^x86")
  # Bionic is not glibc. Preinclude the otherwise unchanged math header so the
  # SDK's Linux-only symbol-version assembly cannot leak into Android/x86.
  file(READ "${PORT_PHYSX_SDK}/include/foundation/PxMath.h" PORT_ANDROID_MATH)
  string(REPLACE "#if (PX_LINUX_FAMILY && !PX_ARM_FAMILY)"
                 "#if (PX_LINUX_FAMILY && !PX_ARM_FAMILY && !defined(__ANDROID__))" PORT_ANDROID_MATH
                 "${PORT_ANDROID_MATH}")
  file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/PxAndroidMath.h" CONTENT "${PORT_ANDROID_MATH}"
       @ONLY)
  target_compile_options(port_physx_sdk
                         PUBLIC "SHELL:-include ${CMAKE_CURRENT_BINARY_DIR}/PxAndroidMath.h")
endif()

set(PORT_PHYSX_INCLUDES
    ${PORT_PHYSX_SDK}/include
    ${PORT_PHYSX_SRC}/foundation
    ${PORT_PHYSX_SRC}/common/include
    ${PORT_PHYSX_SRC}/common/src
    ${PORT_PHYSX_SRC}/geomutils/include
    ${PORT_PHYSX_SRC}/geomutils/src
    ${PORT_PHYSX_SRC}/geomutils/src/ccd
    ${PORT_PHYSX_SRC}/geomutils/src/common
    ${PORT_PHYSX_SRC}/geomutils/src/contact
    ${PORT_PHYSX_SRC}/geomutils/src/convex
    ${PORT_PHYSX_SRC}/geomutils/src/cooking
    ${PORT_PHYSX_SRC}/geomutils/src/distance
    ${PORT_PHYSX_SRC}/geomutils/src/gjk
    ${PORT_PHYSX_SRC}/geomutils/src/hf
    ${PORT_PHYSX_SRC}/geomutils/src/intersection
    ${PORT_PHYSX_SRC}/geomutils/src/mesh
    ${PORT_PHYSX_SRC}/geomutils/src/pcm
    ${PORT_PHYSX_SRC}/geomutils/src/sweep
    ${PORT_PHYSX_SRC}/lowlevel/api/include
    ${PORT_PHYSX_SRC}/lowlevel/common/include
    ${PORT_PHYSX_SRC}/lowlevel/common/include/collision
    ${PORT_PHYSX_SRC}/lowlevel/common/include/pipeline
    ${PORT_PHYSX_SRC}/lowlevel/common/include/utils
    ${PORT_PHYSX_SRC}/lowlevel/software/include
    ${PORT_PHYSX_SRC}/lowlevelaabb/include
    ${PORT_PHYSX_SRC}/lowlevelaabb/src
    ${PORT_PHYSX_SRC}/lowleveldynamics/include
    ${PORT_PHYSX_SRC}/lowleveldynamics/shared
    ${PORT_PHYSX_SRC}/lowleveldynamics/src
    ${PORT_PHYSX_SRC}/simulationcontroller/include
    ${PORT_PHYSX_SRC}/simulationcontroller/src
    ${PORT_PHYSX_SRC}/scenequery/include
    ${PORT_PHYSX_SRC}/scenequery/src
    ${PORT_PHYSX_SRC}/physx/src
    ${PORT_PHYSX_SRC}/physx/src/device
    ${PORT_PHYSX_SRC}/physx/src/omnipvd
    ${PORT_PHYSX_SRC}/physxextensions/src
    ${PORT_PHYSX_SRC}/physxextensions/src/omnipvd
    ${PORT_PHYSX_SRC}/physxcharacterkinematic/src
    ${PORT_PHYSX_SRC}/pvd/include
    ${PORT_PHYSX_SRC}/physxmetadata/core/include
    ${PORT_PHYSX_SRC}/physxmetadata/extensions/include)
target_include_directories(port_physx_sdk SYSTEM PUBLIC ${PORT_PHYSX_SDK}/include
                                                      ${PORT_PHYSX_DIR}/platform/include)
target_include_directories(port_physx_sdk SYSTEM PRIVATE ${PORT_PHYSX_INCLUDES})
# Use the scalar vector backend consistently across architectures.
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|i[3-6]86)$")
  target_compile_definitions(port_physx_sdk PUBLIC PX_SIMD_DISABLED=1)
endif()
target_compile_definitions(port_physx_sdk PUBLIC PX_PHYSX_STATIC_LIB NDEBUG PX_SUPPORT_PVD=0
                                               PX_SUPPORT_OMNI_PVD=0 PX_PUBLIC_RELEASE=1 PX_NVTX=0)
target_compile_definitions(port_physx_sdk PRIVATE DISABLE_CUDA_PHYSX PX_PHYSX_FOUNDATION_EXPORTS
                                                PX_PHYSX_CORE_EXPORTS PX_PHYSX_COMMON_EXPORTS)
# The SDK's own Clang settings (strict aliasing, contracted FP off for reproducibility), minus its warnings.
target_compile_options(
  port_physx_sdk
  PRIVATE -fno-rtti
          -fno-exceptions
          -ffunction-sections
          -fdata-sections
          -ffp-contract=off
          -fstrict-aliasing
          -w)
if(CMAKE_SYSTEM_NAME STREQUAL "WASI")
  target_compile_options(port_physx_sdk PRIVATE -O3 -flto)
else()
  target_compile_options(port_physx_sdk PRIVATE -O2)
endif()
