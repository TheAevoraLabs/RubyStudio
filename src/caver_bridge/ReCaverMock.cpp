#include "caver_bridge/ReCaverAPI.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct ReCaverContext {
    ReCaverWindowDesc desc;
    ReCaverSimMode sim_mode;
    bool scene_open;
};

RECAVER_API ReCaverContextHandle ReCaver_CreateContext(const ReCaverWindowDesc* desc) {
    auto* ctx = new ReCaverContext();
    if (desc) {
        ctx->desc = *desc;
    }
    ctx->sim_mode = RECAVER_SIM_PAUSED;
    ctx->scene_open = false;
    std::fprintf(stderr, "[ReCaver Mock] Context created (%ux%u)\n", ctx->desc.width, ctx->desc.height);
    return ctx;
}

RECAVER_API void ReCaver_DestroyContext(ReCaverContextHandle ctx) {
    if (ctx) {
        std::fprintf(stderr, "[ReCaver Mock] Context destroyed\n");
        delete ctx;
    }
}

RECAVER_API void ReCaver_Resize(ReCaverContextHandle ctx, uint32_t width, uint32_t height, float dpr) {
    if (ctx) {
        ctx->desc.width = width;
        ctx->desc.height = height;
        ctx->desc.device_pixel_ratio = dpr;
    }
}

RECAVER_API void ReCaver_Tick(ReCaverContextHandle ctx, float delta_time) {
    (void)ctx;
    (void)delta_time;
}

RECAVER_API void ReCaver_Render(ReCaverContextHandle ctx) {
    (void)ctx;
}

RECAVER_API bool ReCaver_OpenScene(ReCaverContextHandle ctx, const char* scene_vld_path) {
    if (!ctx) return false;
    ctx->scene_open = true;
    std::fprintf(stderr, "[ReCaver Mock] Opened scene: %s\n", scene_vld_path ? scene_vld_path : "(null)");
    return true;
}

RECAVER_API bool ReCaver_SaveScene(ReCaverContextHandle ctx, const char* output_vld_path) {
    if (!ctx) return false;
    std::fprintf(stderr, "[ReCaver Mock] Saved scene: %s\n", output_vld_path ? output_vld_path : "(null)");
    return true;
}

RECAVER_API void ReCaver_CloseScene(ReCaverContextHandle ctx) {
    if (ctx) {
        ctx->scene_open = false;
        std::fprintf(stderr, "[ReCaver Mock] Closed scene\n");
    }
}

RECAVER_API void ReCaver_SetSimulationMode(ReCaverContextHandle ctx, ReCaverSimMode mode) {
    if (ctx) {
        ctx->sim_mode = mode;
        std::fprintf(stderr, "[ReCaver Mock] Simulation mode set to %d\n", (int)mode);
    }
}

RECAVER_API ReCaverSimMode ReCaver_GetSimulationMode(ReCaverContextHandle ctx) {
    return ctx ? ctx->sim_mode : RECAVER_SIM_PAUSED;
}

RECAVER_API void ReCaver_StepSimulation(ReCaverContextHandle ctx, float fixed_dt) {
    (void)ctx;
    (void)fixed_dt;
}

RECAVER_API void* ReCaver_CaptureSceneSnapshot(ReCaverContextHandle ctx, size_t* out_bytes) {
    if (!ctx || !out_bytes) return nullptr;
    const char dummy[] = "MOCK_SNAPSHOT_DATA";
    *out_bytes = sizeof(dummy);
    void* buf = std::malloc(sizeof(dummy));
    std::memcpy(buf, dummy, sizeof(dummy));
    return buf;
}

RECAVER_API bool ReCaver_RestoreSceneSnapshot(ReCaverContextHandle ctx, const void* buffer, size_t bytes) {
    (void)ctx;
    (void)buffer;
    (void)bytes;
    return true;
}

RECAVER_API void ReCaver_FreeSceneSnapshot(void* buffer) {
    std::free(buffer);
}

RECAVER_API ReCaverEntityId ReCaver_RaycastEntity(ReCaverContextHandle ctx, float screen_x, float screen_y) {
    (void)ctx;
    (void)screen_x;
    (void)screen_y;
    return RECAVER_INVALID_ENTITY;
}

RECAVER_API bool ReCaver_GetEntityTransform(ReCaverContextHandle ctx, ReCaverEntityId id, ReCaverTransform* out_xform) {
    (void)ctx;
    (void)id;
    if (!out_xform) return false;
    out_xform->position = {0.0f, 0.0f, 0.0f};
    out_xform->rotation = {0.0f, 0.0f, 0.0f, 1.0f};
    out_xform->scale = {1.0f, 1.0f, 1.0f};
    return true;
}

RECAVER_API bool ReCaver_SetEntityTransform(ReCaverContextHandle ctx, ReCaverEntityId id, const ReCaverTransform* in_xform) {
    (void)ctx;
    (void)id;
    (void)in_xform;
    return true;
}

RECAVER_API bool ReCaver_HotReloadShader(ReCaverContextHandle ctx, const char* shader_name, const char* source_code) {
    (void)ctx;
    std::fprintf(stderr, "[ReCaver Mock] Hot-reloaded shader: %s\n", shader_name ? shader_name : "(null)");
    (void)source_code;
    return true;
}

RECAVER_API bool ReCaver_HotReloadScript(ReCaverContextHandle ctx, const char* script_path) {
    (void)ctx;
    std::fprintf(stderr, "[ReCaver Mock] Hot-reloaded script: %s\n", script_path ? script_path : "(null)");
    return true;
}
