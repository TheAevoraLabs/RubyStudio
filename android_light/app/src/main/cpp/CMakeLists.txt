cmake_minimum_required(VERSION 3.22)
project(rubylight CXX C ASM)

# Locate the external CaverEngine checkout without forking or copying it.
if(NOT CAVER_ROOT)
    get_filename_component(CAVER_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../../../CaverEngine" ABSOLUTE)
endif()
if(NOT EXISTS "${CAVER_ROOT}/engine/caver/editor/EditorViewportTouch.h")
    message(FATAL_ERROR "CaverEngine checkout not found at ${CAVER_ROOT}. Pass -DCAVER_ROOT=/path/to/CaverEngine.")
endif()

include("${CAVER_ROOT}/android/cmake/CaverAndroidPageSize.cmake")

option(CAVER_VULKAN "Build ReCaver Vulkan backend" ON)

set(CAVER_INCLUDES
    ${CAVER_ROOT}/engine
    ${CAVER_ROOT}/engine/caver/editor
    ${CAVER_ROOT}/thirdparty
    ${CAVER_ROOT}/thirdparty/protobuf/src
    ${CAVER_ROOT}/thirdparty/boost
    ${CAVER_ROOT}/thirdparty/pvrtools
    ${CAVER_ROOT}/thirdparty/luajit_compat
    ${CAVER_ROOT}/thirdparty/luajit/src
    ${CAVER_ROOT}/android/app/src/main/cpp/proto_inc
)

set(CAVER_COMMON_FLAGS
    -O2
    -fstack-protector-strong
    -fPIC
    -DNDEBUG
    -DCAVER_MOD_SUPPORT
    -DCAVER_USE_LUAJIT
    -DRUBY_CAVER=1
    -DCAVER_MOBILE_EDITOR=1
    -DBOOST_NO_AUTO_PTR
    -Wno-deprecated-declarations
    -Wno-macro-redefined
    -U_FORTIFY_SOURCE
    -D_FORTIFY_SOURCE=0
)

# --- First-party ReCaver sources + embedded editor layer ---
file(GLOB CAVER_FIRST_PARTY CONFIGURE_DEPENDS
    ${CAVER_ROOT}/engine/caver/component/*.cpp
    ${CAVER_ROOT}/engine/caver/component/*.cc
    ${CAVER_ROOT}/engine/caver/gui/*.cpp
    ${CAVER_ROOT}/engine/caver/gui/*.cc
    ${CAVER_ROOT}/engine/caver/gui/controls/*.cpp
    ${CAVER_ROOT}/engine/caver/gui/toolkit/DiagnosticsView.cpp
    ${CAVER_ROOT}/engine/caver/scene/*.cpp
    ${CAVER_ROOT}/engine/caver/scene/*.cc
    ${CAVER_ROOT}/engine/caver/systems/*.cpp
    ${CAVER_ROOT}/engine/caver/systems/*.cc
    ${CAVER_ROOT}/engine/caver/core/*.cpp
    ${CAVER_ROOT}/engine/caver/core/*.cc
    ${CAVER_ROOT}/engine/caver/navigation/*.cpp
    ${CAVER_ROOT}/engine/caver/model/*.cpp
    ${CAVER_ROOT}/engine/caver/model/*.cc
    ${CAVER_ROOT}/engine/caver/render/*.cpp
    ${CAVER_ROOT}/engine/caver/render/*.cc
    ${CAVER_ROOT}/engine/caver/render/shadows/*.cpp
    ${CAVER_ROOT}/engine/caver/render/video/*.cpp
    ${CAVER_ROOT}/engine/caver/render/video/*.cc
    ${CAVER_ROOT}/engine/caver/animation/*.cpp
    ${CAVER_ROOT}/engine/caver/animation/*.cc
    ${CAVER_ROOT}/engine/caver/audio/*.cpp
    ${CAVER_ROOT}/engine/caver/audio/*.cc
    ${CAVER_ROOT}/engine/caver/physics/*.cpp
    ${CAVER_ROOT}/engine/caver/physics/*.cc
    ${CAVER_ROOT}/engine/caver/scripting/*.cpp
    ${CAVER_ROOT}/engine/caver/scripting/*.cc
    ${CAVER_ROOT}/engine/caver/proto/*.cpp
    ${CAVER_ROOT}/engine/caver/proto/*.cc
    ${CAVER_ROOT}/engine/caver/mod/*.cpp
    ${CAVER_ROOT}/engine/caver/mod/*.cc
    ${CAVER_ROOT}/engine/caver/terminal/*.cpp
    ${CAVER_ROOT}/engine/caver/terminal/*.cc
    ${CAVER_ROOT}/engine/caver/security/*.cpp
    ${CAVER_ROOT}/engine/caver/console/*.cpp
    ${CAVER_ROOT}/engine/caver/crash/*.cpp
    ${CAVER_ROOT}/engine/caver/interaction/*.cpp
    ${CAVER_ROOT}/engine/caver/text/*.cpp
    ${CAVER_ROOT}/engine/caver/input/*.cpp
    ${CAVER_ROOT}/engine/caver/gui/xml/*.cpp
    ${CAVER_ROOT}/engine/platform/*.cpp
    ${CAVER_ROOT}/engine/platform/*.cc
)

# Android uses POSIX OS backend; exclude desktop/win32 and Jolt TU (built in jolt_objs).
list(FILTER CAVER_FIRST_PARTY EXCLUDE REGEX "/OS_(posix|win32)\\.cpp$")
list(APPEND CAVER_FIRST_PARTY ${CAVER_ROOT}/engine/platform/OS_posix.cpp)
list(FILTER CAVER_FIRST_PARTY EXCLUDE REGEX "/GlossHookShim\\.cpp$")
list(FILTER CAVER_FIRST_PARTY EXCLUDE REGEX "/ChooseAgeView\\.cpp$")
list(FILTER CAVER_FIRST_PARTY EXCLUDE REGEX "/World3DSession\\.cpp$")

# Embedded editor services (strictly Qt-free!)
list(APPEND CAVER_FIRST_PARTY
    ${CAVER_ROOT}/engine/caver/editor/EditorSession.cpp
    ${CAVER_ROOT}/engine/caver/editor/EditorViewportTouch.cpp
    ${CAVER_ROOT}/engine/caver/editor/EditorMath.cpp
    ${CAVER_ROOT}/engine/caver/editor/FileRift.cpp
)

file(GLOB CAVER_MESHOPT_SOURCES CONFIGURE_DEPENDS "${CAVER_ROOT}/thirdparty/meshoptimizer/src/*.cpp")
list(APPEND CAVER_MESHOPT_SOURCES "${CAVER_ROOT}/thirdparty/pugixml/pugixml.cpp")

add_library(caver_objs OBJECT ${CAVER_FIRST_PARTY} ${CAVER_MESHOPT_SOURCES})

find_program(RUBY_PYTHON3 NAMES python3 PATHS /usr/bin /usr/local/bin)
if(NOT RUBY_PYTHON3)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(RUBY_PYTHON3 "${Python3_EXECUTABLE}")
endif()
set(CAVER_BUILD_IDENTITY_FILE "${CMAKE_CURRENT_BINARY_DIR}/CaverBuildIdentity.inc")
add_custom_target(caver_build_identity
    COMMAND "${RUBY_PYTHON3}" "${CAVER_ROOT}/tools/build_identity.py" "${CAVER_BUILD_IDENTITY_FILE}" --ruby
    BYPRODUCTS "${CAVER_BUILD_IDENTITY_FILE}"
    VERBATIM)
add_dependencies(caver_objs caver_build_identity)
set_property(SOURCE "${CAVER_ROOT}/engine/caver/core/BuildInfo.cpp" APPEND PROPERTY
    COMPILE_DEFINITIONS CAVER_BUILD_IDENTITY)
set_property(SOURCE "${CAVER_ROOT}/engine/caver/mod/NativeHook.cpp"
    APPEND PROPERTY INCLUDE_DIRECTORIES "${CAVER_ROOT}/thirdparty/dobby/include")

target_include_directories(caver_objs PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" ${CAVER_INCLUDES})
target_compile_options(caver_objs PRIVATE ${CAVER_COMMON_FLAGS})
set_target_properties(caver_objs PROPERTIES
    CXX_STANDARD 14
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS ON)

# --- LuaJIT static build for Android ABI ---
find_program(LUAJIT_MAKE_PROGRAM NAMES make gmake REQUIRED)
include(ProcessorCount)
ProcessorCount(LUAJIT_JOBS)
if(NOT LUAJIT_JOBS OR LUAJIT_JOBS EQUAL 0)
    set(LUAJIT_JOBS 4)
endif()

set(LUAJIT_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/luajit-src")
set(LUAJIT_LIB "${LUAJIT_BUILD_DIR}/libluajit.a")
set(LUAJIT_TARGET_CFLAGS "-fPIC -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0")
if(CMAKE_SYSROOT)
    string(APPEND LUAJIT_TARGET_CFLAGS " --sysroot=${CMAKE_SYSROOT}")
endif()
set(LUAJIT_STATIC_CC "${CMAKE_C_COMPILER}")
if(CMAKE_C_COMPILER_TARGET)
    string(APPEND LUAJIT_STATIC_CC " --target=${CMAKE_C_COMPILER_TARGET}")
endif()
set(LUAJIT_HOST_CC "cc")

file(GLOB_RECURSE CAVER_LUAJIT_INPUTS CONFIGURE_DEPENDS
    "${CAVER_ROOT}/thirdparty/luajit/src/*.c"
    "${CAVER_ROOT}/thirdparty/luajit/src/*.h"
    "${CAVER_ROOT}/thirdparty/luajit/src/*.lua"
    "${CAVER_ROOT}/thirdparty/luajit/src/*.dasc"
    "${CAVER_ROOT}/thirdparty/luajit/src/Makefile")

add_custom_command(
    OUTPUT "${LUAJIT_LIB}"
    BYPRODUCTS "${LUAJIT_BUILD_DIR}/luajit.h"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CAVER_ROOT}/thirdparty/luajit/src" "${LUAJIT_BUILD_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CAVER_ROOT}/thirdparty/luajit/dynasm" "${CMAKE_CURRENT_BINARY_DIR}/dynasm"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CAVER_ROOT}/thirdparty/luajit/.relver" "${CMAKE_CURRENT_BINARY_DIR}/.relver"
    COMMAND "${LUAJIT_MAKE_PROGRAM}" -C "${LUAJIT_BUILD_DIR}" -j${LUAJIT_JOBS}
        BUILDMODE=static TARGET_SYS=Linux
        "HOST_CC=${LUAJIT_HOST_CC}"
        "STATIC_CC=${LUAJIT_STATIC_CC}"
        "TARGET_AR=${CMAKE_AR} rcus"
        "TARGET_CFLAGS=${LUAJIT_TARGET_CFLAGS}"
        libluajit.a
    COMMAND "${CMAKE_RANLIB}" "${LUAJIT_LIB}"
    DEPENDS ${CAVER_LUAJIT_INPUTS}
    COMMENT "Building LuaJIT static library for ${ANDROID_ABI}"
    VERBATIM)
add_custom_target(luajit_build DEPENDS "${LUAJIT_LIB}")
add_library(luajit_static STATIC IMPORTED)
set_target_properties(luajit_static PROPERTIES IMPORTED_LOCATION "${LUAJIT_LIB}")
add_dependencies(luajit_static luajit_build)
add_dependencies(caver_objs luajit_build)
target_include_directories(caver_objs BEFORE PRIVATE "${LUAJIT_BUILD_DIR}")

# --- Full Protobuf (needed for FileRift descriptors/reflection) + PVRTools ---
file(GLOB CAVER_PROTO_SOURCES CONFIGURE_DEPENDS
    "${CAVER_ROOT}/thirdparty/protobuf/src/google/protobuf/*.cc"
    "${CAVER_ROOT}/thirdparty/protobuf/src/google/protobuf/io/*.cc"
    "${CAVER_ROOT}/thirdparty/protobuf/src/google/protobuf/stubs/*.cc")
list(FILTER CAVER_PROTO_SOURCES EXCLUDE REGEX "(test|unittest)")
set_source_files_properties("${CAVER_ROOT}/thirdparty/protobuf/src/google/protobuf/message.cc"
    PROPERTIES COMPILE_OPTIONS "-include;istream;-include;ostream")

set(CAVER_PVR_SOURCES
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTModelPOD.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTString.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTResourceFile.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTBoneBatch.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTDecompress.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTError.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTMisc.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTGeometry.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTTriStrip.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTVertex.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTMatrixF.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTQuaternionF.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTTrans.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTTexture.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/PVRTTextureBuffer.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/OGLES/PVRTglesExt.cpp
    ${CAVER_ROOT}/thirdparty/pvrtools/OGLES/PVRTTextureAPI.cpp
)

add_library(vendor_objs OBJECT ${CAVER_PROTO_SOURCES} ${CAVER_PVR_SOURCES})
target_include_directories(vendor_objs PRIVATE ${CAVER_INCLUDES} ${CAVER_ROOT}/thirdparty/pvrtools/OGLES)
target_compile_options(vendor_objs PRIVATE ${CAVER_COMMON_FLAGS} -DHAVE_PTHREAD)
set_target_properties(vendor_objs PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

# --- Jolt Physics (C++17) + World3DSession ---
file(GLOB_RECURSE CAVER_JOLT_SOURCES CONFIGURE_DEPENDS ${CAVER_ROOT}/thirdparty/jolt/Jolt/*.cpp)
set(CAVER_JOLT_MODULE_LIST "${CAVER_ROOT}/cmake/CaverJoltFullOnlyModules.txt")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CAVER_JOLT_MODULE_LIST}")
file(STRINGS "${CAVER_JOLT_MODULE_LIST}" CAVER_JOLT_FULL_ONLY_MODULES)
foreach(module IN LISTS CAVER_JOLT_FULL_ONLY_MODULES)
    list(FILTER CAVER_JOLT_SOURCES EXCLUDE REGEX "/Jolt/${module}")
endforeach()
set_property(SOURCE "${CAVER_ROOT}/thirdparty/jolt/Jolt/RegisterTypes.cpp"
    APPEND PROPERTY COMPILE_DEFINITIONS CAVER_JOLT_RUNTIME_REGISTRY=1)

add_library(jolt_objs OBJECT ${CAVER_JOLT_SOURCES} ${CAVER_ROOT}/engine/caver/physics/World3DSession.cpp)
target_include_directories(jolt_objs PRIVATE ${CAVER_INCLUDES} ${CAVER_ROOT}/thirdparty/jolt)
target_compile_options(jolt_objs PRIVATE ${CAVER_COMMON_FLAGS})
set_target_properties(jolt_objs PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)

# --- ARM64 hand-written assembly routines ---
file(GLOB CAVER_ASM_SOURCES CONFIGURE_DEPENDS ${CAVER_ROOT}/engine/asm/*.s)
add_library(asm_objs OBJECT ${CAVER_ASM_SOURCES})
target_compile_options(asm_objs PRIVATE -Wno-unused-command-line-argument)

# --- Dobby ---
include("${CAVER_ROOT}/android/cmake/CaverAndroidDobby.cmake")

# --- OpenAL Soft (16 KiB-aligned imported library) ---
add_library(openal_soft SHARED IMPORTED)
set_target_properties(openal_soft PROPERTIES
    IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/../jniLibs/${ANDROID_ABI}/libopenal-soft.so)

# --- Ruby Light native shell + JNI bridge ---
add_library(rubylight_shell OBJECT
    rubylight/SceneOperations.cpp
    rubylight/RubyShellEngine.cpp
    rubylight/RubyLightJni.cpp
)
target_include_directories(rubylight_shell PRIVATE ${CAVER_INCLUDES} "${CMAKE_CURRENT_LIST_DIR}/rubylight")
target_compile_options(rubylight_shell PRIVATE ${CAVER_COMMON_FLAGS})
set_target_properties(rubylight_shell PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)

# --- Final 16 KiB-aligned native library: librubylight.so ---
add_library(rubylight SHARED
    $<TARGET_OBJECTS:caver_objs>
    $<TARGET_OBJECTS:vendor_objs>
    $<TARGET_OBJECTS:jolt_objs>
    $<TARGET_OBJECTS:asm_objs>
    $<TARGET_OBJECTS:rubylight_shell>
)

target_link_options(rubylight PRIVATE
    -static-libstdc++
    -Wl,--no-undefined
    -Wl,--allow-multiple-definition
    -Wl,--gc-sections
    -Wl,-soname,librubylight.so)
caver_android_enable_16k_pages(rubylight)

if(CAVER_VULKAN)
    include("${CAVER_ROOT}/android/cmake/CaverAndroidVulkan.cmake")
    caver_add_android_vulkan(caver_objs rubylight "${CAVER_ROOT}")
    target_compile_definitions(rubylight_shell PRIVATE CAVER_VULKAN=1 CAVER_VULKAN_MOBILE=1)
    target_include_directories(rubylight_shell PRIVATE "${CAVER_ROOT}/thirdparty/vulkan-headers/include")
endif()

include("${CAVER_ROOT}/cmake/CaverNavigation.cmake")
caver_navigation_targets("${CAVER_ROOT}" caver_objs jolt_objs FALSE)

target_link_libraries(rubylight PRIVATE
    dobby_caver
    openal_soft
    luajit_static
    caver_detour
    log
    android
    mediandk
    EGL
    GLESv1_CM
    GLESv2
    z
    OpenSLES
    dl
    m
    c)
