// ============================================================================
// light_rig.cpp — LightRig implementation, tuned for Swordigo worlds.
//
//   Swordigo visual style (from asset research):
//     - Warm, high-contrast, saturated fantasy palette (forest, dungeon, village)
//     - Original GLES1.1: simple fixed-function warm-key + cool-fill + ambient
//     - V7.1 desktop port: Reinhard + sat boost, "warm sun / cool sky" three-point
//     - Terrain: diffuse-only (no specular maps); models: diffuse + material tint
//
//   Three-point rig:
//     [0] Key   — warm amber-gold sun from yaw/pitch (hero light of the scene)
//     [1] Fill  — cool blue-violet from opposite direction (sky bounce)
//     [2] Bounce— soft warm earth bounce from below the horizon (rim from ground)
//
//   Hemisphere ambient:
//     sky    — desaturated sky blue (what Godot calls "sky ambient")
//     ground — warm ochre/earth (what bounces from grass / soil / stone)
// ============================================================================

#include "light_rig.h"
#include "viewport_shader.h"
#include "../viewport/viewport_lighting.h"

#include <cmath>
#include <cstring>
#include <algorithm>

namespace ruby::render {

// ── LightRig::build_from_viewport_lighting ────────────────────────────────────
void LightRig::build_from_viewport_lighting(const ruby::viewport::ViewportLighting& vl) {
    const float pi = 3.14159265358979323846f;
    const float ky = vl.key_yaw   * pi / 180.0f;
    const float kp = vl.key_pitch * pi / 180.0f;

    const float ki  = std::clamp(vl.key_intensity,    0.0f, 4.0f);
    const float fi  = std::clamp(vl.fill_intensity,   0.0f, 2.0f);
    const float bi  = std::clamp(vl.bounce_intensity, 0.0f, 1.0f);
    const float amb = std::clamp(vl.ambient,          0.0f, 2.0f);

    // ── [0] Key light — warm amber-gold sun ───────────────────────────────────
    // Swordigo has a warm, "adventurous daylight" look. The key light leans
    // amber-gold rather than neutral white to give terrain and characters a
    // sun-lit, warm cast. Slightly oversaturated vs real daylight — intentional
    // for the game's vibrant palette.
    const float kp_cos = std::cos(kp);
    dir_lights[0].dir[0]    = kp_cos * std::cos(ky);
    dir_lights[0].dir[1]    = std::sin(kp);
    dir_lights[0].dir[2]    = kp_cos * std::sin(ky);
    // Warm amber-gold: red >> green >> blue
    dir_lights[0].color[0]  = ki * 1.05f;   // red:   full + small boost
    dir_lights[0].color[1]  = ki * 0.88f;   // green: moderate warm
    dir_lights[0].color[2]  = ki * 0.65f;   // blue:  pulled down for warmth
    dir_lights[0].intensity = 1.0f;
    dir_lights[0].enabled   = true;

    // ── [1] Fill light — cool sky blue from opposite direction ────────────────
    // Lifts shadow sides so dark geometry is still readable (important for
    // Swordigo's cave/dungeon environments). Cool blue balances the warm key.
    // Placed at low elevation — it's the sky fill, not a secondary sun.
    const float fy     = ky + pi;
    const float fp     = -kp * 0.30f;    // slightly below horizon
    const float fp_cos = std::cos(fp);
    dir_lights[1].dir[0]    = fp_cos * std::cos(fy);
    dir_lights[1].dir[1]    = std::sin(fp);
    dir_lights[1].dir[2]    = fp_cos * std::sin(fy);
    // Cool blue-violet: low red, moderate green, high blue
    dir_lights[1].color[0]  = fi * 0.40f;  // red:   pulled down
    dir_lights[1].color[1]  = fi * 0.52f;  // green: moderate
    dir_lights[1].color[2]  = fi * 0.80f;  // blue:  dominant — cool sky
    dir_lights[1].intensity = 1.0f;
    dir_lights[1].enabled   = true;

    // ── [2] Bounce light — warm earth/grass bounce from below ─────────────────
    // Simulates light bouncing off the terrain (green grass, brown soil, stone).
    // Comes from slightly above to be visible. Low intensity — it's a fill, not
    // a primary source. Warm tint matches Swordigo's earthy terrain palette.
    dir_lights[2].dir[0]    =  0.15f;   // slight offset for more interesting shading
    dir_lights[2].dir[1]    =  0.95f;   // mostly upward: overhead sky bounce
    dir_lights[2].dir[2]    = -0.28f;
    // Normalize
    {
        float len = std::sqrt(dir_lights[2].dir[0]*dir_lights[2].dir[0]
                            + dir_lights[2].dir[1]*dir_lights[2].dir[1]
                            + dir_lights[2].dir[2]*dir_lights[2].dir[2]);
        dir_lights[2].dir[0] /= len;
        dir_lights[2].dir[1] /= len;
        dir_lights[2].dir[2] /= len;
    }
    // Warm ochre: reddish-green, no blue — earth bounce
    dir_lights[2].color[0]  = bi * 0.55f;  // red:   moderate warm
    dir_lights[2].color[1]  = bi * 0.60f;  // green: matches earthy terrain
    dir_lights[2].color[2]  = bi * 0.28f;  // blue:  very low — warm earth tone
    dir_lights[2].intensity = 1.0f;
    dir_lights[2].enabled   = true;

    dir_light_count = 3;

    // ── Hemisphere ambient ────────────────────────────────────────────────────
    // Authentic Swordigo vibrant ambient: GLES1.1 fixed-function lighting keeps
    // shadows luminous and rich in color rather than gloomy/dark.
    sky.sky_color[0]    = amb * 0.65f;   // bright, clear sky ambient
    sky.sky_color[1]    = amb * 0.70f;
    sky.sky_color[2]    = amb * 0.78f;
    sky.ground_color[0] = amb * 0.58f;   // warm earth/grass bounce
    sky.ground_color[1] = amb * 0.54f;
    sky.ground_color[2] = amb * 0.48f;
    sky.intensity = 1.0f;

    // ── Fog ───────────────────────────────────────────────────────────────────
    fog.enabled  = vl.fog_enabled;
    fog.density  = std::clamp(vl.fog_density, 0.0f, 0.05f);
    // Swordigo fog is a dark warm haze — not pure grey
    fog.color[0] = 0.10f;  // dark warm
    fog.color[1] = 0.08f;
    fog.color[2] = 0.07f;

    // Exposure: 1.15 base (tuned in shader init), LightRig just passes it through
    exposure = 1.0f;
}

// ── LightRig::build_from_scene_lights ─────────────────────────────────────────
// Authentic game lighting matching CaverEngine (Scene.cpp:856-905) and web editor.
void LightRig::build_from_scene_lights(const std::vector<av::SceneData::SceneLight>& scene_lights,
                                      const ruby::viewport::ViewportLighting& fallback) {
    bool has_ambient = false;
    bool has_directional = false;
    for (const auto& l : scene_lights) {
        if (l.type == 1 && l.intensity > 0.0f) has_ambient = true;
        if (l.type == 2 && l.intensity > 0.0f) has_directional = true;
    }

    if (!has_ambient && !has_directional) {
        build_from_viewport_lighting(fallback);
        return;
    }

    // Start with fallback baseline for fog and secondary bounce
    build_from_viewport_lighting(fallback);

    // Apply authentic scene ambient light (type 1)
    if (has_ambient) {
        for (const auto& l : scene_lights) {
            if (l.type == 1 && l.intensity > 0.0f) {
                // Exact ambient matching Swordigo CaverEngine (Scene::SetAmbientLight)
                sky.sky_color[0] = l.color[0] * l.intensity;
                sky.sky_color[1] = l.color[1] * l.intensity;
                sky.sky_color[2] = l.color[2] * l.intensity;
                // Omnidirectional ambient
                sky.ground_color[0] = sky.sky_color[0];
                sky.ground_color[1] = sky.sky_color[1];
                sky.ground_color[2] = sky.sky_color[2];
                sky.intensity = 1.0f;
                break;
            }
        }
    }

    // Apply authentic scene directional lights (type 2)
    if (has_directional) {
        int dir_idx = 0;
        for (const auto& l : scene_lights) {
            if (l.type == 2 && l.intensity > 0.0f && dir_idx < k_max_dir_lights) {
                float len = std::sqrt(l.pos[0]*l.pos[0] + l.pos[1]*l.pos[1] + l.pos[2]*l.pos[2]);
                if (len > 1e-4f) {
                    dir_lights[dir_idx].dir[0] = l.pos[0] / len;
                    dir_lights[dir_idx].dir[1] = l.pos[1] / len;
                    dir_lights[dir_idx].dir[2] = l.pos[2] / len;
                } else {
                    dir_lights[dir_idx].dir[0] = 0.0f;
                    dir_lights[dir_idx].dir[1] = 1.0f;
                    dir_lights[dir_idx].dir[2] = 0.0f;
                }
                // Unscaled 1:1 radiance matching Swordigo & Three.js LightEngine
                dir_lights[dir_idx].color[0] = l.color[0] * l.intensity;
                dir_lights[dir_idx].color[1] = l.color[1] * l.intensity;
                dir_lights[dir_idx].color[2] = l.color[2] * l.intensity;
                dir_lights[dir_idx].intensity = 1.0f;
                dir_lights[dir_idx].enabled = true;
                ++dir_idx;
            }
        }
        for (int i = dir_idx; i < k_max_dir_lights; ++i) {
            dir_lights[i].enabled = false;
        }
        dir_light_count = dir_idx;
    }
}

// ── LightRig::upload_to_shader ────────────────────────────────────────────────
void LightRig::upload_to_shader(ViewportShader& shader, const float view[16]) const {
    // Transform world-space light dirs to view space.
    // view is column-major: view[col*4 + row]
    auto to_view = [&](const float d[3], float out[3]) {
        out[0] = view[0]*d[0] + view[4]*d[1] + view[8]*d[2];
        out[1] = view[1]*d[0] + view[5]*d[1] + view[9]*d[2];
        out[2] = view[2]*d[0] + view[6]*d[1] + view[10]*d[2];
    };

    ViewportShader::DirLightData view_lights[k_max_dir_lights];
    int active = 0;
    for (int i = 0; i < dir_light_count && i < k_max_dir_lights; ++i) {
        if (!dir_lights[i].enabled) continue;
        to_view(dir_lights[i].dir, view_lights[active].dir);
        view_lights[active].color[0] = dir_lights[i].color[0] * dir_lights[i].intensity;
        view_lights[active].color[1] = dir_lights[i].color[1] * dir_lights[i].intensity;
        view_lights[active].color[2] = dir_lights[i].color[2] * dir_lights[i].intensity;
        ++active;
    }
    shader.setDirLights(view_lights, active);

    // Hemisphere ambient
    float s_sky[3]    = { sky.sky_color[0]    * sky.intensity,
                          sky.sky_color[1]    * sky.intensity,
                          sky.sky_color[2]    * sky.intensity };
    float s_ground[3] = { sky.ground_color[0] * sky.intensity,
                          sky.ground_color[1] * sky.intensity,
                          sky.ground_color[2] * sky.intensity };
    shader.setAmbient(s_sky, s_ground);

    // World-up (0,1,0) in view space: column 1 of view matrix (col-major indices [4],[5],[6])
    shader.setWorldUpView(view[4], view[5], view[6]);

    // Fog
    shader.setFog(fog.enabled, fog.color, fog.density);

    // Exposure (base 1.0 from rig — shader init defaults to 1.15)
    shader.setExposure(exposure);
}

} // namespace ruby::render
