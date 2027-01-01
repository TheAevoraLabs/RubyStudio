cmake_minimum_required(VERSION 3.20)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Android" AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    set(recaver_default ON)
else()
    set(recaver_default OFF)
endif()
option(ENABLE_RECAVER "Build the native ReCaver scene editor" ${recaver_default})
if(ENABLE_RECAVER AND NOT CMAKE_SYSTEM_NAME STREQUAL "Android"
   AND NOT DEFINED CMAKE_CXX_COMPILER AND NOT DEFINED ENV{CXX}
   AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    find_program(RUBY_CLANGXX clang++)
    if(NOT RUBY_CLANGXX)
        message(FATAL_ERROR "Install Clang or configure using -DENABLE_RECAVER=OFF for the deprecated standalone editor.")
    endif()
    set(CMAKE_CXX_COMPILER "${RUBY_CLANGXX}" CACHE FILEPATH "C++ compiler")
endif()

project(RubyGX VERSION 2.0.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(CMAKE_SYSTEM_NAME STREQUAL "Android")
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Network Svg)
    find_package(ZLIB REQUIRED)
else()
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGLWidgets Network Concurrent)
    find_package(OpenGL REQUIRED)
    find_package(ZLIB REQUIRED)
    find_library(LIBGIT2_LIB NAMES git2 libgit2.so.1.9 REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(AUDIO_DEPS REQUIRED IMPORTED_TARGET sdl3 libmpg123 vorbisfile)
endif()

set(STUDIO_SOURCES
    src/main.cpp

    src/studio/studio_theme.h
    src/studio/studio_theme.cpp
    src/studio/project_manager.h
    src/studio/project_manager.cpp
    src/studio/project_structure_dialog.h
    src/studio/project_structure_dialog.cpp
    src/studio/search_everywhere_dialog.h
    src/studio/search_everywhere_dialog.cpp
    src/studio/new_project_wizard.h
    src/studio/new_project_wizard.cpp
    src/studio/delete_mod_dialog.h
    src/studio/delete_mod_dialog.cpp
    src/studio/studio_welcome_dialog.h
    src/studio/studio_welcome_dialog.cpp

    src/scmap/scmap_codec.h
    src/scmap/scmap_codec.cpp
    src/scmap/scmap_layout.h
    src/scmap/scmap_layout.cpp
    src/scmap/scmap_editor_view.h
    src/scmap/scmap_editor_view.cpp
    src/scmap/scmap_inspector.h
    src/scmap/scmap_inspector.cpp
    src/scmap/map_icons.qrc

    src/gamedata/gamedata_codec.h
    src/gamedata/gamedata_codec.cpp
    src/gamedata/gamedata_editor_widget.h
    src/gamedata/gamedata_editor_widget.cpp

    src/editor/code_editor.h
    src/editor/code_editor.cpp
)

set(RUBY_SOURCES
    src/ruby/core/project_context.h
    src/ruby/core/project_context.cpp

    src/ruby/database/engine_catalog.h
    src/ruby/database/engine_catalog.cpp
    src/ruby/database/swordigo_engine_db.h
    src/ruby/database/swordigo_engine_db.cpp
    src/ruby/database/filerift_ls.h
    src/ruby/database/filerift_ls.cpp

    src/ruby/viewport/viewport_lighting.h
    src/ruby/viewport/ruby_gizmo.h
    src/ruby/viewport/ruby_gizmo.cpp
    src/ruby/viewport/ruby_picking.h
    src/ruby/viewport/ruby_picking.cpp
    src/ruby/viewport/camera_bounds_gizmo.h
    src/ruby/viewport/camera_bounds_gizmo.cpp
    src/ruby/viewport/scene_loading_overlay.h
    src/ruby/viewport/scene_loading_overlay.cpp
    # Legacy Qt renderer for asset previews and the deprecated standalone editor.
    src/ruby/viewport/viewport_3d_widget.h
    src/ruby/viewport/viewport_3d_widget.cpp

    src/ruby/render/viewport_shader.h
    src/ruby/render/viewport_shader.cpp
    src/ruby/render/material_params.h
    src/ruby/render/quality_presets.h
    src/ruby/render/shader_library.h
    src/ruby/render/water_renderer.h
    src/ruby/render/water_renderer.cpp
    src/ruby/render/portal_renderer.h
    src/ruby/render/portal_renderer.cpp
    src/ruby/render/particle_engine.h
    src/ruby/render/particle_engine.cpp
    src/ruby/render/light_rig.h
    src/ruby/render/light_rig.cpp
    src/ruby/render/fbo_chain.h
    src/ruby/render/fbo_chain.cpp
    src/ruby/render/ssao_pass.h
    src/ruby/render/ssao_pass.cpp
    src/ruby/render/post_pass.h
    src/ruby/render/post_pass.cpp
    src/ruby/render/glb_model.h
    src/ruby/render/glb_model.cpp

    src/ruby/panels/inspector_panel.h
    src/ruby/panels/inspector_panel.cpp
    src/ruby/panels/template_palette_panel.h
    src/ruby/panels/template_palette_panel.cpp
    src/ruby/panels/template_inspector_panel.h
    src/ruby/panels/template_inspector_panel.cpp
    src/ruby/panels/scene_hierarchy_panel.h
    src/ruby/panels/scene_hierarchy_panel.cpp
    src/ruby/panels/texture_viewer_panel.h
    src/ruby/panels/texture_viewer_panel.cpp
    src/ruby/panels/lighting_panel.h
    src/ruby/panels/lighting_panel.cpp
    src/ruby/panels/animation_control_bar.h
    src/ruby/panels/animation_control_bar.cpp
    src/ruby/panels/object_scripts_dialog.h
    src/ruby/panels/object_scripts_dialog.cpp
    src/ruby/panels/ground_mesh_color_dialog.h
    src/ruby/panels/ground_mesh_color_dialog.cpp
    src/ruby/panels/scene_imports_dialog.h
    src/ruby/panels/scene_imports_dialog.cpp
    src/ruby/panels/quick_properties_dialog.h
    src/ruby/panels/quick_properties_dialog.cpp
    src/ruby/panels/new_object_dialog.h
    src/ruby/panels/new_object_dialog.cpp

    src/ruby/tools/ground_mesh_studio.h
    src/ruby/tools/ground_mesh_studio.cpp
    src/ruby/tools/ruby_tools_workspace.h
    src/ruby/tools/ruby_tools_workspace.cpp
    src/ruby/tools/zypher_look.h

    src/ruby/graph/graphy.h
    src/ruby/graph/graphy.cpp
    src/ruby/graph/graphy_canvas.h
    src/ruby/graph/graphy_canvas.cpp
    src/ruby/graph/graphy_layout.h
    src/ruby/graph/graphy_layout.cpp
    src/ruby/graph/graphy_scene_builder.h
    src/ruby/graph/graphy_scene_builder.cpp

    src/ruby/editor/filerift_schema.h
    src/ruby/editor/filerift_schema.cpp
    src/ruby/editor/completion_model.h
    src/ruby/editor/completion_model.cpp
    src/ruby/editor/filerift_analyzer.h
    src/ruby/editor/filerift_analyzer.cpp
    src/ruby/editor/filerift_highlighter.h
    src/ruby/editor/filerift_highlighter.cpp
    src/ruby/editor/virtual_text_buffer.h
    src/ruby/editor/virtual_text_buffer.cpp
    src/ruby/editor/new_file_dialog.h
    src/ruby/editor/new_file_dialog.cpp
    src/ruby/editor/doc_viewer_dialog.h
    src/ruby/editor/doc_viewer_dialog.cpp
    src/ruby/editor/options_dialog.cpp
    src/ruby/editor/model_convert_dialog.h
    src/ruby/editor/model_convert_dialog.cpp
    src/ruby/editor/desktop_integration_dialog.h
    src/ruby/editor/desktop_integration_dialog.cpp
    src/ruby/editor/ruby_title_bar.h
    src/ruby/editor/ruby_title_bar.cpp
    src/ruby/editor/script_ide_widget.h
    src/ruby/editor/script_ide_widget.cpp
    src/ruby/editor/studio_idle_widget.h
    src/ruby/editor/studio_idle_widget.cpp
    src/ruby/editor/apk_session_panel.h
    src/ruby/editor/apk_session_panel.cpp
    src/ruby/editor/scene_resources.cpp
    src/ruby/editor/ruby_main_window.h
    src/ruby/editor/ruby_main_window.cpp
    src/ruby/editor/workspace_navigation.cpp

    src/ruby/panels/asset_browser_panel.h
    src/ruby/panels/asset_browser_panel.cpp
    src/ruby/panels/audio_viewer_panel.h
    src/ruby/panels/audio_viewer_panel.cpp
    src/ruby/panels/console_panel.h
    src/ruby/panels/console_panel.cpp
    src/ruby/panels/local_history_panel.h
    src/ruby/panels/local_history_panel.cpp

    src/ruby/git/ruby_git.h
    src/ruby/git/ruby_git.cpp
    src/ruby/git/ruby_git_diff.h
    src/ruby/git/ruby_git_diff.cpp

    src/ruby/android/mobile_code_editor.h
    src/ruby/android/mobile_code_editor.cpp
)

set(BACKEND_TOOLS_SOURCES
    src/tools/pod_loader.h
    src/tools/pod_loader.cpp
    src/tools/pod_writer.h
    src/tools/pod_writer.cpp
    src/tools/pod_convert.h
    src/tools/pod_convert.cpp
    src/tools/pod_stamp.h
    src/tools/pod_stamp.cpp
    src/tools/render_model.h
    src/tools/render_model.cpp
    src/tools/av_renderer.h
    src/tools/av_renderer.cpp

    src/tools/scene_loader.h
    src/tools/scene_loader.cpp
    src/tools/scene_schemas.h
    src/tools/scene_schemas.cpp
    src/tools/scene_workspace.h
    src/tools/scene_workspace.cpp
    src/tools/scene_asset_resolver.h
    src/tools/scene_asset_resolver.cpp
    src/tools/scene_entity.h
    src/tools/scene_entity.cpp
    src/tools/scene_physics.h
    src/tools/scene_physics.cpp
    src/tools/scene_collision.h
    src/tools/scene_collision.cpp
    src/tools/scene_terrain.h
    src/tools/scene_terrain.cpp
    src/tools/scene_game.h
    src/tools/scene_game.cpp
    src/tools/scene_lua.h
    src/tools/scene_lua.cpp
    src/tools/scene_player.h
    src/tools/scene_player.cpp
    src/tools/scene_creator.h
    src/tools/scene_creator.cpp
    src/tools/scene_generator.h
    src/tools/scene_generator.cpp
    src/tools/scene_generator_v2.h
    src/tools/scene_generator_v2.cpp
    src/tools/scene_generator_v2_3d.h
    src/tools/scene_generator_v2_3d.cpp
    src/tools/scene_generator_v3.h
    src/tools/scene_generator_v3.cpp
    src/tools/scene_v3_db.h
    src/tools/scene_v3_db.cpp
    src/tools/scene_program.cpp
    src/tools/template_sources.h
    src/tools/template_sources.cpp
    src/tools/rbsrc.h
    src/tools/rbsrc.cpp

    src/tools/filerift.h
    src/tools/filerift.cpp
    src/tools/boulder.h
    src/tools/boulder.cpp
    src/tools/boulderx.h
    src/tools/boulderx.cpp
    src/tools/roller.h
    src/tools/roller.cpp
    src/tools/rubymesh.h
    src/tools/rubymesh.cpp
    src/tools/obj_loader.h
    src/tools/obj_loader.cpp
    src/tools/ani_loader.h
    src/tools/ani_loader.cpp
    src/tools/scn_loader.h
    src/tools/scn_loader.cpp
    src/tools/map_loader.h
    src/tools/map_loader.cpp
    src/tools/gltf_export.cpp
    src/tools/gltf_import.cpp
    src/tools/gltf_bridge.h
    src/tools/gltf_bridge.cpp
    src/tools/fbx_import.h
    src/tools/fbx_import.cpp
    src/tools/intellij.h
    src/tools/intellij.cpp
    src/tools/batch_converter.h
    src/tools/batch_converter.cpp
    src/tools/apk_session.h
    src/tools/apk_session.cpp
    src/tools/image_decode.h
    src/tools/image_decode.cpp

    src/tools/ufbx/ufbx.c
    src/tools/tiny_gltf_v3.c

    src/platform/pvr_loader.h
    src/platform/pvr_loader.cpp
    src/platform/pvrtc_decoder.h
    src/platform/pvrtc_decoder.cpp
    src/platform/astc_decoder.h
    src/platform/astc_decoder.cpp
    src/platform/zip_archive.h
    src/platform/zip_archive.cpp
    src/platform/desktop_integration.h
    src/platform/desktop_integration.cpp
    src/platform/os_external.h
    src/platform/os_external.cpp

    src/stb/stb_image_write_impl.c
    src/stb/stb_image_impl.c
)

set(LUA_SOURCES
    src/lua/lapi.c
    src/lua/lauxlib.c
    src/lua/lbaselib.c
    src/lua/lcode.c
    src/lua/ldblib.c
    src/lua/ldebug.c
    src/lua/ldo.c
    src/lua/ldump.c
    src/lua/lfunc.c
    src/lua/lgc.c
    src/lua/linit.c
    src/lua/liolib.c
    src/lua/llex.c
    src/lua/lmathlib.c
    src/lua/lmem.c
    src/lua/loadlib.c
    src/lua/lobject.c
    src/lua/lopcodes.c
    src/lua/loslib.c
    src/lua/lparser.c
    src/lua/lstate.c
    src/lua/lstring.c
    src/lua/lstrlib.c
    src/lua/ltable.c
    src/lua/ltablib.c
    src/lua/ltm.c
    src/lua/lundump.c
    src/lua/lvm.c
    src/lua/lzio.c
)

if(CMAKE_SYSTEM_NAME STREQUAL "Android")
    # qt6-host rcc may have QT_FEATURE_zstd=1 while Qt 6.8.2 Android QtCore has
    # QT_FEATURE_zstd=-1 (qt_resourceFeatureZstd=0), causing qrc:/ I/O errors.
    set(CMAKE_AUTORCC_OPTIONS "--no-zstd")
    option(RUBY_FOSS_COMPLIANT "Build FOSS-compliant APK without proprietary GlossHook" OFF)

    set(MOBILE_SOURCES
        src/mobile/main_mobile.cpp
        src/mobile/ruby_log_recorder.cpp
        src/mobile/qt_zstd_feature_fix.cpp
        src/mobile/stb_image_impl.c
        src/mobile/av_math_stubs.cpp
        src/mobile/ruby_file_model.cpp
        src/mobile/file_operations.cpp
        src/mobile/ruby_audio_bridge.cpp
        src/mobile/ruby_texture_provider.cpp
        src/mobile/ruby_highlighter_bridge.cpp
        src/mobile/ruby_quick_viewport.cpp
        src/mobile/recaver_scene_bridge.cpp
        src/mobile/ruby_recaver_viewport.cpp
        src/mobile/gles_shaders.cpp
        src/mobile/ruby_tools_bridge.cpp
        src/mobile/ruby_settings_bridge.cpp
        src/mobile/scene_orientation.cpp
        src/mobile/android_jni/log.c
        src/mobile/qml.qrc
        src/platform/scl_parser.cpp
        src/platform/zip_stream.cpp

        src/ruby/editor/filerift_highlighter.cpp
        src/ruby/editor/filerift_analyzer.cpp
        src/ruby/editor/filerift_schema.cpp
        # Scene document tools shared with the desktop ReCaver viewport, so the
        # mobile studio can delete, duplicate and hide objects in the document
        # instead of only in its list model.
        src/ruby/editor/native_scene_tools.cpp
        src/ruby/viewport/ruby_picking.cpp
        src/ruby/database/swordigo_engine_db.cpp
        src/ruby/core/project_context.cpp
        src/ruby/core/project/ruby_project.cpp
        src/ruby/core/project/rbp_format.cpp
        src/ruby/core/project/toml_sync.cpp
        src/ruby/core/diff/diff_hash.cpp
        src/ruby/core/diff/vanilla_manifest.cpp
        src/ruby/core/diff/diff_cache.cpp
        src/ruby/core/diff/diff_scanner_worker.cpp
    )

    if(EXISTS "${CMAKE_SOURCE_DIR}/src/ruby/docs/docs.qrc")
        list(APPEND MOBILE_SOURCES
            src/ruby/docs/docs.qrc
            src/ruby/database/generated/catalog.qrc)
    endif()
    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/src/mobile/svg" AND EXISTS "${CMAKE_SOURCE_DIR}/android/svg")
        file(CREATE_LINK "${CMAKE_SOURCE_DIR}/android/svg" "${CMAKE_SOURCE_DIR}/src/mobile/svg" SYMBOLIC)
    endif()

    if(DEFINED ENV{CAVER_ENGINE_PATH})
        set(recaver_source_default "$ENV{CAVER_ENGINE_PATH}")
    else()
        set(recaver_source_default "${CMAKE_CURRENT_SOURCE_DIR}/../CaverEngine")
    endif()
    set(CAVER_ENGINE_PATH "${recaver_source_default}" CACHE PATH "Path to the ReCaver source checkout")
    get_filename_component(recaver_source "${CAVER_ENGINE_PATH}" ABSOLUTE)

    set(caver_engine "${recaver_source}/engine")
    set(caver_thirdparty "${recaver_source}/thirdparty")
    set(caver_protobuf "${caver_thirdparty}/protobuf/src")
    set(caver_lua "${caver_thirdparty}/lua/src")
    set(caver_pvr "${caver_thirdparty}/pvrtools")

    set(CAVER_ANDROID_INCLUDES
        ${caver_engine}
        ${caver_engine}/caver/editor
        ${caver_thirdparty}
        ${caver_protobuf}
        ${recaver_source}/android/app/src/main/cpp/proto_inc
        ${caver_thirdparty}/boost
        ${caver_pvr}
        ${caver_pvr}/OGLES
        ${caver_lua}
    )

    option(RUBY_ANDROID_VULKAN "Enable the shared Caver Vulkan renderer for Ruby Touch" ON)

    set(CAVER_ANDROID_FLAGS
        -O2
        -fstack-protector-strong
        -fPIC
        -ffunction-sections
        -fdata-sections
        -DNDEBUG
        -DCAVER_MOBILE_EDITOR=1
        -DRUBY_CAVER=1
        -DCAVER_MOD_SUPPORT=1
        -Wno-deprecated-declarations
        -Wno-invalid-offsetof
        -Wno-macro-redefined
        -U_FORTIFY_SOURCE
        -D_FORTIFY_SOURCE=0
    )

    file(GLOB caver_proto_cc CONFIGURE_DEPENDS "${caver_engine}/caver/proto/*.pb.cc")
    file(GLOB_RECURSE caver_engine_sources CONFIGURE_DEPENDS
        "${caver_engine}/caver/*.cpp"
        "${caver_engine}/platform/*.cpp"
    )
    list(FILTER caver_engine_sources EXCLUDE REGEX "/render/vulkan/")
    # Ruby's editor VM links Lua 5.1 directly. The release-game ABI
    # trampolines are for the LuaJIT facade and must not enter libruby.
    list(FILTER caver_engine_sources EXCLUDE REGEX "/mod/Lua51MangledCompat\\.cpp$")
    list(FILTER caver_engine_sources EXCLUDE REGEX "/physics/World3DSession\\.cpp$")
    list(FILTER caver_engine_sources EXCLUDE REGEX "/render/video/(Linux|Windows)VideoDecoder\\.cpp$")
    list(FILTER caver_engine_sources EXCLUDE REGEX "/editor/(EditorOverlay|EditorViewport|ModelViewport)\\.cpp$")

    file(GLOB caver_meshopt_sources CONFIGURE_DEPENDS "${caver_thirdparty}/meshoptimizer/src/*.cpp")
    add_library(caver_android_objs OBJECT
        "${caver_thirdparty}/pugixml/pugixml.cpp"
        ${caver_meshopt_sources}
        ${caver_proto_cc}
        ${caver_engine_sources}
    )
    set_target_properties(caver_android_objs PROPERTIES
        AUTOMOC OFF AUTORCC OFF AUTOUIC OFF
        POSITION_INDEPENDENT_CODE ON
        CXX_STANDARD 14
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS ON
    )
    target_include_directories(caver_android_objs PRIVATE ${CAVER_ANDROID_INCLUDES})
    target_compile_options(caver_android_objs PRIVATE ${CAVER_ANDROID_FLAGS})

    file(GLOB_RECURSE caver_jolt_sources CONFIGURE_DEPENDS "${caver_thirdparty}/jolt/Jolt/*.cpp")
    add_library(caver_jolt_objs OBJECT
        ${caver_jolt_sources}
        "${caver_engine}/caver/physics/World3DSession.cpp"
    )
    set_target_properties(caver_jolt_objs PROPERTIES
        AUTOMOC OFF AUTORCC OFF AUTOUIC OFF
        POSITION_INDEPENDENT_CODE ON
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS ON
    )
    target_include_directories(caver_jolt_objs PRIVATE
        ${CAVER_ANDROID_INCLUDES}
        ${caver_thirdparty}/jolt
    )
    target_compile_options(caver_jolt_objs PRIVATE ${CAVER_ANDROID_FLAGS})

    file(GLOB caver_lua_sources CONFIGURE_DEPENDS "${caver_lua}/*.c")
    list(FILTER caver_lua_sources EXCLUDE REGEX "/(lua|luac|print)\\.c$")
    set_source_files_properties(${caver_lua_sources} PROPERTIES LANGUAGE CXX)

    file(GLOB caver_protobuf_sources CONFIGURE_DEPENDS
        "${caver_protobuf}/google/protobuf/*.cc"
        "${caver_protobuf}/google/protobuf/io/*.cc"
        "${caver_protobuf}/google/protobuf/stubs/*.cc"
    )
    list(FILTER caver_protobuf_sources EXCLUDE REGEX "(test|unittest)")
    set_source_files_properties("${caver_protobuf}/google/protobuf/message.cc" PROPERTIES
        COMPILE_OPTIONS "-include;istream;-include;ostream"
    )

    set(caver_pvr_sources
        "${caver_pvr}/PVRTModelPOD.cpp"
        "${caver_pvr}/PVRTString.cpp"
        "${caver_pvr}/PVRTResourceFile.cpp"
        "${caver_pvr}/PVRTBoneBatch.cpp"
        "${caver_pvr}/PVRTDecompress.cpp"
        "${caver_pvr}/PVRTError.cpp"
        "${caver_pvr}/PVRTMisc.cpp"
        "${caver_pvr}/PVRTGeometry.cpp"
        "${caver_pvr}/PVRTTriStrip.cpp"
        "${caver_pvr}/PVRTVertex.cpp"
        "${caver_pvr}/PVRTMatrixF.cpp"
        "${caver_pvr}/PVRTQuaternionF.cpp"
        "${caver_pvr}/PVRTTrans.cpp"
        "${caver_pvr}/PVRTTexture.cpp"
        "${caver_pvr}/PVRTTextureBuffer.cpp"
        "${caver_pvr}/OGLES/PVRTglesExt.cpp"
        "${caver_pvr}/OGLES/PVRTTextureAPI.cpp"
    )

    if(NOT RUBY_ANDROID_VULKAN)
        list(APPEND caver_pvr_sources "${caver_thirdparty}/etc1/etc1.cpp")
    endif()
    add_library(caver_vendor_objs OBJECT
        ${caver_lua_sources}
        ${caver_protobuf_sources}
        ${caver_pvr_sources}
    )
    set_target_properties(caver_vendor_objs PROPERTIES
        AUTOMOC OFF AUTORCC OFF AUTOUIC OFF
        POSITION_INDEPENDENT_CODE ON
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS ON
    )
    target_include_directories(caver_vendor_objs PRIVATE ${CAVER_ANDROID_INCLUDES})
    target_compile_options(caver_vendor_objs PRIVATE ${CAVER_ANDROID_FLAGS} -DHAVE_PTHREAD)

    file(GLOB caver_asm_sources CONFIGURE_DEPENDS "${caver_engine}/asm/*.s")
    add_library(caver_asm_objs OBJECT ${caver_asm_sources})
    target_compile_options(caver_asm_objs PRIVATE -Wno-unused-command-line-argument)

    set(MOBILE_BACKEND_TOOLS_SOURCES ${BACKEND_TOOLS_SOURCES})
    list(REMOVE_ITEM MOBILE_BACKEND_TOOLS_SOURCES
        src/tools/av_renderer.cpp
        src/tools/scene_player.cpp
        src/tools/scene_lua.cpp
        src/stb/stb_image_impl.c
    )

    add_library(ruby SHARED
        ${MOBILE_SOURCES}
        ${MOBILE_BACKEND_TOOLS_SOURCES}
        ${LUA_SOURCES}
        $<TARGET_OBJECTS:caver_android_objs>
        $<TARGET_OBJECTS:caver_jolt_objs>
        $<TARGET_OBJECTS:caver_vendor_objs>
        $<TARGET_OBJECTS:caver_asm_objs>
    )

    if(RUBY_ANDROID_VULKAN)
        include("${recaver_source}/android/cmake/CaverAndroidVulkan.cmake")
        caver_add_android_vulkan(caver_android_objs ruby "${recaver_source}")
        target_compile_definitions(ruby PRIVATE CAVER_VULKAN=1 CAVER_VULKAN_MOBILE=1)
        target_include_directories(ruby PRIVATE "${caver_thirdparty}/vulkan-headers/include")
    endif()

    set_property(TARGET ruby PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/android")

    target_include_directories(ruby PRIVATE
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/src/mobile
        ${CMAKE_SOURCE_DIR}/src/mobile/android_jni
        ${CMAKE_SOURCE_DIR}/src/ruby
        ${CMAKE_SOURCE_DIR}/src/tools
        ${CMAKE_SOURCE_DIR}/src/tools/ufbx
        ${CMAKE_SOURCE_DIR}/src/platform
        ${CMAKE_SOURCE_DIR}/src/stb
        ${CMAKE_SOURCE_DIR}/src/lua
        ${caver_engine}
        ${caver_thirdparty}/boost
        ${caver_protobuf}
    )

    set(RUBY_TOUCH_VIEWPORT_BACKEND "legacy" CACHE STRING "Ruby Touch viewport backend (legacy or recaver)")
    set_property(CACHE RUBY_TOUCH_VIEWPORT_BACKEND PROPERTY STRINGS legacy recaver)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    set(rubytouchshell_generated_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/rubytouchshell_identity.py")
        execute_process(
            COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/rubytouchshell_identity.py"
                "${rubytouchshell_generated_dir}/RubyTouchShellBuildIdentity.h"
                "${recaver_source}"
                "${RUBY_TOUCH_VIEWPORT_BACKEND}"
            RESULT_VARIABLE rubytouchshell_identity_rc
        )
        if(NOT rubytouchshell_identity_rc EQUAL 0)
            message(WARNING "rubytouchshell_identity.py failed with code ${rubytouchshell_identity_rc}")
        endif()
    endif()
    target_include_directories(ruby PRIVATE "${rubytouchshell_generated_dir}")

    target_compile_definitions(ruby PRIVATE
        SWORDIGO_NO_IMGUI
        BATCH_CONVERTER_NO_UI
        CAVER_MOBILE_EDITOR=1
        RUBY_CAVER=1
        CAVER_MOD_SUPPORT=1
        RUBY_TOUCH_VIEWPORT_BACKEND="${RUBY_TOUCH_VIEWPORT_BACKEND}"
        RUBY_STUDIO_VERSION="${PROJECT_VERSION}"
    )

    target_compile_options(ruby PRIVATE
        -ffunction-sections
        -fdata-sections
        -U_FORTIFY_SOURCE
        -D_FORTIFY_SOURCE=0
        -Wno-deprecated-declarations
    )

    target_link_options(ruby PRIVATE
        -Wl,--gc-sections
        -Wl,--allow-multiple-definition
    )

    set(RUBY_OPENAL_SO "${CMAKE_SOURCE_DIR}/android/libs/${ANDROID_ABI}/libopenal-soft.so")
    if(NOT EXISTS "${RUBY_OPENAL_SO}")
        set(RUBY_OPENAL_SO "${recaver_source}/android/app/src/main/jniLibs/${ANDROID_ABI}/libopenal-soft.so")
    endif()

    set(CAVER_ROOT "${recaver_source}")
    include("${recaver_source}/android/cmake/CaverAndroidDobby.cmake")

    target_link_libraries(ruby PRIVATE
        "$<LINK_ONLY:dobby_caver>"
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Network
        Qt6::Svg
        ZLIB::ZLIB
        ${RUBY_OPENAL_SO}
        GLESv2
        GLESv1_CM
        EGL
        OpenSLES
        mediandk
        android
        log
        m
    )

    add_library(ruby_runner SHARED
        android/runner/runner_jni.c
        android/runner/runner_crasher.c
    )
    target_include_directories(ruby_runner PRIVATE ${CMAKE_SOURCE_DIR}/android/runner)
    target_link_libraries(ruby_runner PRIVATE log dl)
else()

add_executable(ruby_studio
    ${STUDIO_SOURCES}
    ${RUBY_SOURCES}
    ${BACKEND_TOOLS_SOURCES}
    ${LUA_SOURCES}
    src/ruby/database/generated/catalog.qrc
    src/ruby/docs/docs.qrc
    src/studio/blender_bridge.cpp
)

qt_add_resources(ruby_studio ruby_blender
    PREFIX "/ruby/blender"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/tools/blender"
    FILES tools/blender/bootstrap.py tools/blender/rubyforge/__init__.py
          tools/blender/rubyforge/pod_patch.py tools/blender/rubyforge/gltf_tracks.py
)

qt_add_resources(ruby_studio ruby_branding
    PREFIX "/ruby"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/src/assets"
    FILES src/assets/icon_app.png
)

target_include_directories(ruby_studio PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/ruby
    ${CMAKE_SOURCE_DIR}/src/ruby/git/include
    ${CMAKE_SOURCE_DIR}/src/tools
    ${CMAKE_SOURCE_DIR}/src/tools/ufbx
    ${CMAKE_SOURCE_DIR}/src/platform
    ${CMAKE_SOURCE_DIR}/src/stb
    ${CMAKE_SOURCE_DIR}/src/lua
)

target_compile_definitions(ruby_studio PRIVATE
    SWORDIGO_NO_IMGUI
    BATCH_CONVERTER_NO_UI
    RUBY_STUDIO_VERSION="${PROJECT_VERSION}"
    ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets"
)

target_link_libraries(ruby_studio PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGLWidgets
    Qt6::Network
    Qt6::Concurrent
    OpenGL::GL
    ZLIB::ZLIB
    ${LIBGIT2_LIB}
    PkgConfig::AUDIO_DEPS
    dl
    pthread
    rt
    m
)

if(ENABLE_RECAVER)
    find_package(Qt6 REQUIRED COMPONENTS QuickWidgets)
    target_link_libraries(ruby_studio PRIVATE Qt6::QuickWidgets)
    qt_add_resources(ruby_studio ruby_desktop_picker
        PREFIX "/ruby/authoring"
        BASE "src/ruby/editor/qml"
        FILES "src/ruby/editor/qml/PlaceObjectDialog.qml"
    )
    if(DEFINED ENV{CAVER_ENGINE_PATH})
        set(recaver_source_default "$ENV{CAVER_ENGINE_PATH}")
    else()
        set(recaver_source_default "${CMAKE_CURRENT_SOURCE_DIR}/../CaverEngine")
    endif()
    set(CAVER_ENGINE_PATH "${recaver_source_default}" CACHE PATH "Path to the ReCaver source checkout")
    get_filename_component(recaver_source "${CAVER_ENGINE_PATH}" ABSOLUTE)
    include(cmake/ReCaverEditor.cmake)
    ruby_add_recaver_editor(ruby_studio "${recaver_source}")
    target_sources(ruby_studio PRIVATE
        src/studio/recaver_viewport.cpp
        src/ruby/editor/lua_hook_editor_dialog.cpp
        src/studio/recaver_viewport.h
        src/studio/recaver_model_viewport.cpp
        src/studio/model_sketch_panel.cpp
        src/studio/recaver_model_viewport.h
        src/studio/world_mesh_viewport_tool.cpp
        src/studio/world_mesh_viewport_tool.h
        src/ruby/editor/recaver_inspector.cpp
        src/ruby/editor/recaver_runtime_panel.cpp
        src/ruby/editor/recaver_components_panel.cpp
        src/ruby/editor/world_mesh_panel.cpp
        src/ruby/editor/world_mesh_panel.h
        src/ruby/editor/native_scene_tools.cpp
        src/ruby/editor/native_scene_clipboard.cpp
        src/ruby/editor/native_template_palette.cpp
    )
    target_compile_definitions(ruby_studio PRIVATE
        AEVORA_HAS_RECAVER=1
        RUBY_CAVER_ENGINE_PATH="${recaver_source}"
        RUBY_RECAVER_SDK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../ReCaver-SDK"
    )
    find_package(Python3 COMPONENTS Interpreter QUIET)
    set(rubyshell_generated_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/rubyshell_identity.py")
        execute_process(
            COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/rubyshell_identity.py"
                "${rubyshell_generated_dir}/RubyShellBuildIdentity.h"
        )
    endif()
    target_include_directories(ruby_studio PRIVATE "${rubyshell_generated_dir}")
    if(Python3_Interpreter_FOUND AND EXISTS "${recaver_source}/engine/caver/editor/FileRiftDescriptors.h")
        add_custom_command(
            OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/src/ruby/database/generated/ruby_engine_catalog.json"
            COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_engine_catalog.py"
                --caver "${recaver_source}"
                --sdk "${CMAKE_CURRENT_SOURCE_DIR}/../ReCaver-SDK"
                --ruby "${CMAKE_CURRENT_SOURCE_DIR}"
            DEPENDS
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_engine_catalog.py"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/ruby/database/catalog_overlay.json"
                "${recaver_source}/engine/caver/editor/FileRiftDescriptors.h"
                "${recaver_source}/engine/caver/component/ComponentFactory.cpp"
                "${recaver_source}/engine/caver/scripting/ProgramState.cpp"
            COMMENT "Regenerating RubyGX engine intelligence catalog"
        )
        add_custom_target(ruby_generate_catalog DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/src/ruby/database/generated/ruby_engine_catalog.json")
        add_dependencies(ruby_studio ruby_generate_catalog)
    endif()
else()
    target_compile_definitions(ruby_studio PRIVATE AEVORA_HAS_RECAVER=0)
    set_target_properties(ruby_studio PROPERTIES OUTPUT_NAME ruby_legacy_studio)
    message(STATUS "Building the deprecated RubyGX standalone editor with the legacy Qt viewport.")
endif()

# Tests
if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_scmap_roundtrip.cpp)
add_executable(test_scmap_roundtrip
    tests/test_scmap_roundtrip.cpp
    src/scmap/scmap_codec.cpp
    src/scmap/scmap_layout.cpp
)
target_include_directories(test_scmap_roundtrip PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)
target_link_libraries(test_scmap_roundtrip PRIVATE
    Qt6::Core
)
endif()

if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_load_scene.cpp)
add_executable(test_load_scene
    tests/test_load_scene.cpp
    ${BACKEND_TOOLS_SOURCES}
    ${LUA_SOURCES}
)
target_include_directories(test_load_scene PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/ruby
    ${CMAKE_SOURCE_DIR}/src/tools
    ${CMAKE_SOURCE_DIR}/src/tools/ufbx
    ${CMAKE_SOURCE_DIR}/src/platform
    ${CMAKE_SOURCE_DIR}/src/stb
    ${CMAKE_SOURCE_DIR}/src/lua
)
target_compile_definitions(test_load_scene PRIVATE
    SWORDIGO_NO_IMGUI
    BATCH_CONVERTER_NO_UI
)
target_link_libraries(test_load_scene PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    ZLIB::ZLIB
    dl
    pthread
    rt
    m
)
endif()

endif() # NOT CMAKE_SYSTEM_NAME STREQUAL "Android"
