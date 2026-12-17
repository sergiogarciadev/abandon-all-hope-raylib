#include "scene.h"
#include "math_util.h"
#include "raymath.h"
#include <stddef.h>

GameScene gScene = {0};

void scene_init(void) {
    gScene.camera.position = (Vector3){ CAM_OFFSET_X, CAM_OFFSET_Y, CAM_OFFSET_Z };
    gScene.camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };
    gScene.camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    gScene.camera.fovy = 55.0f;
    gScene.camera.projection = CAMERA_PERSPECTIVE;

    gScene.fogColor = (Color){ 5, 6, 10, 255 };
    gScene.fogNear = 32.0f;
    gScene.fogFar = 62.0f;
    gScene.moonIntensity = 1.0f;
    gScene.ambientIntensity = 1.0f;

    R3D_SetHint(R3D_HINT_SHADOW_DIR_SIZE, 1024);
    R3D_Init(GetScreenWidth(), GetScreenHeight());
    R3D_SetColorSpace(R3D_COLORSPACE_SRGB);
    R3D_SetAntiAliasingMode(R3D_ANTI_ALIASING_MODE_FXAA);
    R3D_SetAntiAliasingPreset(R3D_ANTI_ALIASING_PRESET_MEDIUM);

    R3D_Environment *env = R3D_GetEnvironment();
    env->background.color = gScene.fogColor;
    env->ambient.color = (Color){ 74, 92, 128, 255 };
    env->ambient.energy = 0.35f;

    env->fog.mode = R3D_FOG_LINEAR;
    env->fog.color = gScene.fogColor;
    env->fog.start = gScene.fogNear;
    env->fog.end = gScene.fogFar;

    env->ssao.enabled = false;

    env->bloom.mode = R3D_BLOOM_ADDITIVE;
    env->bloom.threshold = 0.95f;
    env->bloom.softThreshold = 0.4f;
    env->bloom.intensity = 0.08f;
    env->bloom.levels = 0.55f;

    env->tonemap.mode = R3D_TONEMAP_ACES;
    env->tonemap.exposure = 1.1f;

    // Directional moonlight (casts shadows)
    gScene.moonLight = R3D_CreateLight(R3D_LIGHT_DIR);
    R3D_SetLightDirection(gScene.moonLight, (Vector3){ 18.0f, -34.0f, 10.0f });
    R3D_SetLightColor(gScene.moonLight, (Color){ 196, 212, 242, 255 });
    R3D_SetLightEnergy(gScene.moonLight, 0.95f);
    R3D_EnableShadow(gScene.moonLight);
    R3D_SetShadowSoftness(gScene.moonLight, 2.0f);
    R3D_SetShadowOpacity(gScene.moonLight, 0.85f);
    R3D_SetShadowDepthBias(gScene.moonLight, 0.002f);
    R3D_SetShadowSlopeBias(gScene.moonLight, 0.005f);
    R3D_EnableLight(gScene.moonLight);

    // Porch lantern omni light (no 6-face shadow pass for high FPS on integrated GPUs)
    gScene.lanternLight = R3D_CreateLight(R3D_LIGHT_OMNI);
    R3D_SetLightColor(gScene.lanternLight, (Color){ 255, 166, 74, 255 });
    R3D_SetLightRange(gScene.lanternLight, 10.5f);
    R3D_SetLightFalloff(gScene.lanternLight, 1.5f);
    R3D_EnableLight(gScene.lanternLight);

    // Muzzle flash omni light
    gScene.muzzleLight = R3D_CreateLight(R3D_LIGHT_OMNI);
    R3D_SetLightColor(gScene.muzzleLight, (Color){ 255, 166, 77, 255 });
    R3D_SetLightRange(gScene.muzzleLight, 14.0f);
    R3D_SetLightFalloff(gScene.muzzleLight, 1.3f);
    R3D_DisableLight(gScene.muzzleLight);
}

void scene_update_lighting(Vector3 lanternPos, float lanternInt,
                           Vector3 muzzlePos, float muzzleInt, Color muzzleCol) {
    R3D_Environment *env = R3D_GetEnvironment();
    env->background.color = gScene.fogColor;
    env->fog.color = gScene.fogColor;
    env->fog.start = gScene.fogNear;
    env->fog.end = gScene.fogFar;
    env->ambient.energy = 0.35f * gScene.ambientIntensity;

    R3D_SetLightEnergy(gScene.moonLight, 0.95f * gScene.moonIntensity);

    R3D_SetLightPosition(gScene.lanternLight, lanternPos);
    R3D_SetLightEnergy(gScene.lanternLight, lanternInt * 2.2f);

    if (muzzleInt > 0.001f) {
        R3D_EnableLight(gScene.muzzleLight);
        R3D_SetLightPosition(gScene.muzzleLight, muzzlePos);
        R3D_SetLightColor(gScene.muzzleLight, muzzleCol);
        R3D_SetLightEnergy(gScene.muzzleLight, muzzleInt * 3.5f);
    } else {
        R3D_DisableLight(gScene.muzzleLight);
    }
}

void scene_cleanup(void) {
    R3D_DestroyLight(gScene.moonLight);
    R3D_DestroyLight(gScene.lanternLight);
    R3D_DestroyLight(gScene.muzzleLight);
    R3D_Close();
}
