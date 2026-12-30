# Build the Linux ReCaver editor from source with the same C++ runtime as Qt.
function(ruby_add_recaver_editor studio_target engine_root)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        message(FATAL_ERROR "The ReCaver editor requires Linux and Clang with GNU libstdc++. Use the editor preset in a fresh build directory, or the legacy preset for compatibility work.")
    endif()
    if(NOT EXISTS "${engine_root}/engine/caver/scene/Scene.h")
        message(FATAL_ERROR "ReCaver source was not found at ${engine_root}. Set -DCAVER_ENGINE_PATH=/path/to/CaverEngine or use the legacy preset for compatibility work.")
    endif()

    find_package(PkgConfig REQUIRED)
    pkg_check_modules(RECAVER_SDL3 REQUIRED IMPORTED_TARGET sdl3)
    find_package(OpenGL REQUIRED COMPONENTS EGL)
    find_package(OpenAL REQUIRED)
    find_package(Threads REQUIRED)

    set(engine "${engine_root}/engine")
    set(thirdparty "${engine_root}/thirdparty")
    set(compat "${engine_root}/linux/compat")
    set(protobuf "${thirdparty}/protobuf/src")
    set(luajit_inc "${thirdparty}/luajit/src")
    set(luajit_compat "${thirdparty}/luajit_compat")
    set(luajit_lib "${engine_root}/linux/build/luajit-desktop/src/libluajit.a")
    if(NOT EXISTS "${luajit_lib}")
        message(FATAL_ERROR "ReCaver LuaJIT archive not found at ${luajit_lib}. Run tools/build.py in ${engine_root} first.")
    endif()
    set(pvr "${thirdparty}/pvrtools")
    add_subdirectory("${thirdparty}/dobby" "${CMAKE_CURRENT_BINARY_DIR}/dobby" EXCLUDE_FROM_ALL)
    set_target_properties(dobby_static PROPERTIES AUTOMOC OFF AUTORCC OFF AUTOUIC OFF)
    target_compile_options(dobby_static PRIVATE
        "$<$<COMPILE_LANGUAGE:ASM>:-x;assembler-with-cpp>"
        "$<$<COMPILE_LANGUAGE:CXX>:-Wno-macro-redefined>")

    # Keep generated messages first, as in the standalone Linux link.
    file(GLOB proto_sources CONFIGURE_DEPENDS "${engine}/caver/proto/*.pb.cc")
    file(GLOB schema_files CONFIGURE_DEPENDS "${engine}/caver/proto/*.proto")
    set(filerift_dir "${CMAKE_CURRENT_BINARY_DIR}/filerift")
    set(filerift_descriptors "${filerift_dir}/FileRiftDescriptors.h")
    set(filerift_embed "${engine_root}/tools/EmbedFileRiftDescriptors.cmake")
    set(caver_identity_inc "${filerift_dir}/CaverBuildIdentity.inc")
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND AND EXISTS "${engine_root}/tools/build_identity.py")
        execute_process(
            COMMAND "${Python3_EXECUTABLE}" "${engine_root}/tools/build_identity.py"
                "${caver_identity_inc}" --ruby
            RESULT_VARIABLE caver_id_rc
        )
        if(NOT caver_id_rc EQUAL 0)
            message(WARNING "Failed to generate RubyCaver CaverBuildIdentity.inc")
        endif()
    endif()
    if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64)$" AND
       EXISTS "${engine_root}/tools/bin/protoc-2.3.0")
        set(filerift_protoc "${engine_root}/tools/bin/protoc-2.3.0")
    else()
        find_program(filerift_protoc NAMES protoc REQUIRED)
    endif()
    add_custom_command(OUTPUT "${filerift_descriptors}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${filerift_dir}"
        COMMAND "${filerift_protoc}" "--proto_path=${engine}/caver/proto"
            --include_imports "--descriptor_set_out=${filerift_dir}/schema.pb" ${schema_files}
        COMMAND "${CMAKE_COMMAND}" "-DINPUT=${filerift_dir}/schema.pb"
            "-DOUTPUT=${filerift_descriptors}" -P "${filerift_embed}"
        DEPENDS ${schema_files} "${filerift_embed}" "${filerift_protoc}"
        VERBATIM)
    file(GLOB_RECURSE engine_sources CONFIGURE_DEPENDS
        "${engine}/caver/*.cpp"
        "${engine}/platform/*.cpp"
        "${engine}/desktop/*.cpp"
    )
    list(FILTER engine_sources EXCLUDE REGEX "/render/vulkan/")
    list(FILTER engine_sources EXCLUDE REGEX "/physics/World3DSession\\.cpp$")
    file(GLOB_RECURSE jolt_sources CONFIGURE_DEPENDS "${thirdparty}/jolt/Jolt/*.cpp")
    file(GLOB protobuf_sources CONFIGURE_DEPENDS
        "${protobuf}/google/protobuf/*.cc"
        "${protobuf}/google/protobuf/io/*.cc"
        "${protobuf}/google/protobuf/stubs/*.cc"
    )
    list(FILTER protobuf_sources EXCLUDE REGEX "(test|unittest)")
    set_source_files_properties("${protobuf}/google/protobuf/message.cc" PROPERTIES
        COMPILE_OPTIONS "-include;istream;-include;ostream"
    )
    set_source_files_properties("${engine}/caver/scene/Scene.cpp" PROPERTIES
        COMPILE_OPTIONS "-include;${engine}/caver/physics/World3DSession.h"
    )

    set(imgui "${PROJECT_SOURCE_DIR}/include/imGui")
    set(imguizmo "${PROJECT_SOURCE_DIR}/include/ImGuizmo/ImGuizmo-master/src")
    set(implot "${PROJECT_SOURCE_DIR}/include/ImPlot/implot-master")
    foreach(required IN ITEMS "${imgui}/imgui.cpp" "${imguizmo}/ImGuizmo.cpp" "${implot}/implot.cpp")
        if(NOT EXISTS "${required}")
            message(FATAL_ERROR "RubyNeo's vendored viewport dependency is missing: ${required}. Restore the include directory from a complete RubyNeo checkout.")
        endif()
    endforeach()

    file(GLOB meshopt_sources CONFIGURE_DEPENDS "${thirdparty}/meshoptimizer/src/*.cpp")
    add_library(recaver_editor OBJECT
        ${meshopt_sources}
        "${thirdparty}/pugixml/pugixml.cpp"
        "${filerift_descriptors}"
        ${proto_sources}
        ${engine_sources}
        "${compat}/android/asset_manager.cpp"
        ${protobuf_sources}
        "${thirdparty}/etc1/etc1.cpp"
        "${pvr}/PVRTModelPOD.cpp"
        "${pvr}/PVRTString.cpp"
        "${pvr}/PVRTResourceFile.cpp"
        "${pvr}/PVRTDecompress.cpp"
        "${pvr}/PVRTMatrixF.cpp"
        "${pvr}/PVRTVector.cpp"
        "${pvr}/PVRTVertex.cpp"
        "${pvr}/PVRTError.cpp"
        "${pvr}/PVRTMisc.cpp"
        "${pvr}/PVRTGeometry.cpp"
        "${pvr}/PVRTQuaternionF.cpp"
        "${pvr}/PVRTTexture.cpp"
        "${pvr}/PVRTTrans.cpp"
        "${pvr}/PVRTTextureBuffer.cpp"
        "${pvr}/OGLES/PVRTglesExt.cpp"
        "${imgui}/imgui.cpp"
        "${imgui}/imgui_draw.cpp"
        "${imgui}/imgui_tables.cpp"
        "${imgui}/imgui_widgets.cpp"
        "${imgui}/backends/imgui_impl_opengl3.cpp"
        "${imgui}/backends/imgui_impl_sdl3.cpp"
        "${imguizmo}/ImGuizmo.cpp"
        "${implot}/implot.cpp"
        "${implot}/implot_items.cpp"
    )
    set_target_properties(recaver_editor PROPERTIES
        AUTOMOC OFF AUTORCC OFF AUTOUIC OFF
        POSITION_INDEPENDENT_CODE ON
        CXX_STANDARD 14
        CXX_STANDARD_REQUIRED ON
    )
    target_compile_definitions(recaver_editor PUBLIC
        CAVER_DESKTOP=1
        CAVER_DESKTOP_EXPERIMENTAL=1
        CAVER_EXPT=1
        CAVER_HAS_LUAJIT=1
        CAVER_MOD_SUPPORT=1
        RUBY_CAVER=1
        CAVER_BUILD_IDENTITY=1
    )
    target_compile_options(recaver_editor PRIVATE
        -stdlib=libstdc++
        -Wno-deprecated-declarations
        -Wno-invalid-offsetof
        -Wno-macro-redefined
        -Wno-unused-parameter
        -Wno-unused-variable
    )
    target_include_directories(recaver_editor SYSTEM PUBLIC
        "${compat}"
        "${engine}"
        "${thirdparty}/boost"
        "${protobuf}"
    )
    target_include_directories(recaver_editor SYSTEM PRIVATE
        "${filerift_dir}"
        "${thirdparty}"
        "${thirdparty}/desktop"
        "${luajit_compat}"
        "${luajit_inc}"
        "${engine_root}/linux/build/luajit-desktop/src"
        "${pvr}"
        "${pvr}/OGLES"
        "${imgui}"
        "${imguizmo}"
        "${implot}"
    )
    target_link_libraries(recaver_editor PUBLIC
        PkgConfig::RECAVER_SDL3
        "${luajit_lib}"
        OpenGL::GL
        OpenGL::EGL
        OpenAL::OpenAL
        ZLIB::ZLIB
        Threads::Threads
        ${CMAKE_DL_LIBS}
    )
    add_library(jolt_editor OBJECT
        ${jolt_sources}
        "${engine}/caver/physics/World3DSession.cpp"
    )
    set_target_properties(jolt_editor PROPERTIES
        AUTOMOC OFF AUTORCC OFF AUTOUIC OFF
        POSITION_INDEPENDENT_CODE ON
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )
    target_compile_definitions(jolt_editor PRIVATE
        CAVER_DESKTOP=1
        CAVER_DESKTOP_EXPERIMENTAL=1
        CAVER_EXPT=1
        CAVER_MOD_SUPPORT=1
        RUBY_CAVER=1
        CAVER_BUILD_IDENTITY=1
    )
    target_compile_options(jolt_editor PRIVATE
        -std=gnu++17
        -stdlib=libstdc++
        -Wno-deprecated-declarations
        -Wno-unused-parameter
        -Wno-unused-variable
    )
    target_include_directories(jolt_editor SYSTEM PRIVATE
        "${compat}"
        "${engine}"
        "${thirdparty}/boost"
        "${thirdparty}/jolt"
    )

    target_link_libraries(${studio_target} PRIVATE recaver_editor jolt_editor "$<LINK_ONLY:dobby_static>")
    if(EXISTS "${engine_root}/cmake/CaverNavigation.cmake")
        include("${engine_root}/cmake/CaverNavigation.cmake")
        caver_navigation_targets("${engine_root}" recaver_editor jolt_editor TRUE)
        target_link_libraries(${studio_target} PRIVATE caver_recast caver_detour)
    endif()

    if(EXISTS "${engine_root}/cmake/CaverBasis.cmake")
        set(CAVER_BUILD_BASIS_ENCODER ON)
        include("${engine_root}/cmake/CaverBasis.cmake")
        if(TARGET caver_basis_encoder)
            target_compile_definitions(recaver_editor PRIVATE CAVER_BASIS_TRANSCODER=1)
            target_compile_definitions(${studio_target} PRIVATE CAVER_BASIS_ENCODER=1)
            target_link_libraries(${studio_target} PRIVATE caver_basis_encoder)
        endif()
    endif()
    target_link_options(${studio_target} PRIVATE
        -stdlib=libstdc++
        -rdynamic
        LINKER:--allow-multiple-definition
    )
endfunction()
