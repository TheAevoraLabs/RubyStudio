#ifndef RECAVER_API_H
#define RECAVER_API_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
  #ifdef RECAVER_BUILD_EXPORT
    #define RECAVER_API __declspec(dllexport)
  #else
    #define RECAVER_API __declspec(dllimport)
  #endif
#else
  #define RECAVER_API __attribute__((visibility("default")))
#endif

/* --- Core Initialization & Window Lifecycle --- */

typedef struct ReCaverWindowDesc {
    void* native_window_handle;  /* HWND (Win32), Window (X11), or wl_surface* (Wayland) */
    void* native_display_handle; /* NULL on Win32, Display* on X11, wl_display* on Wayland */
    uint32_t width;
    uint32_t height;
    float device_pixel_ratio;
    bool enable_vsync;
    bool headless;
} ReCaverWindowDesc;

typedef struct ReCaverContext* ReCaverContextHandle;

RECAVER_API ReCaverContextHandle ReCaver_CreateContext(const ReCaverWindowDesc* desc);
RECAVER_API void ReCaver_DestroyContext(ReCaverContextHandle ctx);
RECAVER_API void ReCaver_Resize(ReCaverContextHandle ctx, uint32_t width, uint32_t height, float dpr);
RECAVER_API void ReCaver_Tick(ReCaverContextHandle ctx, float delta_time);
RECAVER_API void ReCaver_Render(ReCaverContextHandle ctx);

/* --- Scene & Level Management --- */

RECAVER_API bool ReCaver_OpenScene(ReCaverContextHandle ctx, const char* scene_vld_path);
RECAVER_API bool ReCaver_SaveScene(ReCaverContextHandle ctx, const char* output_vld_path);
RECAVER_API void ReCaver_CloseScene(ReCaverContextHandle ctx);

/* --- Play-In-Editor (PIE) & Simulation State --- */

typedef enum ReCaverSimMode {
    RECAVER_SIM_PAUSED   = 0,
    RECAVER_SIM_STEPPING = 1,
    RECAVER_SIM_RUNNING  = 2
} ReCaverSimMode;

RECAVER_API void ReCaver_SetSimulationMode(ReCaverContextHandle ctx, ReCaverSimMode mode);
RECAVER_API ReCaverSimMode ReCaver_GetSimulationMode(ReCaverContextHandle ctx);
RECAVER_API void ReCaver_StepSimulation(ReCaverContextHandle ctx, float fixed_dt);

/* Snapshots for instantaneous PIE reset (zero disk I/O) */
RECAVER_API void* ReCaver_CaptureSceneSnapshot(ReCaverContextHandle ctx, size_t* out_bytes);
RECAVER_API bool  ReCaver_RestoreSceneSnapshot(ReCaverContextHandle ctx, const void* buffer, size_t bytes);
RECAVER_API void  ReCaver_FreeSceneSnapshot(void* buffer);

/* --- Entity Selection & Mutation --- */

typedef uint32_t ReCaverEntityId;
#define RECAVER_INVALID_ENTITY 0xFFFFFFFF

typedef struct ReCaverVec3 { float x, y, z; } ReCaverVec3;
typedef struct ReCaverQuat { float x, y, z, w; } ReCaverQuat;
typedef struct ReCaverTransform {
    ReCaverVec3 position;
    ReCaverQuat rotation;
    ReCaverVec3 scale;
} ReCaverTransform;

RECAVER_API ReCaverEntityId ReCaver_RaycastEntity(ReCaverContextHandle ctx, float screen_x, float screen_y);
RECAVER_API bool ReCaver_GetEntityTransform(ReCaverContextHandle ctx, ReCaverEntityId id, ReCaverTransform* out_xform);
RECAVER_API bool ReCaver_SetEntityTransform(ReCaverContextHandle ctx, ReCaverEntityId id, const ReCaverTransform* in_xform);

/* --- Live Shader & Script Hot-Reload --- */

RECAVER_API bool ReCaver_HotReloadShader(ReCaverContextHandle ctx, const char* shader_name, const char* source_code);
RECAVER_API bool ReCaver_HotReloadScript(ReCaverContextHandle ctx, const char* script_path);

#ifdef __cplusplus
}
#endif

#endif /* RECAVER_API_H */
