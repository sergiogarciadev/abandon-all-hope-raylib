#include "scene.h"
#include "math_util.h"
#include "raymath.h"
#include <stddef.h>
#include <stdio.h>

GameScene gScene = {0};

#if defined(PLATFORM_WEB)
static const char *LIT_VS =
    "#version 100\n"
    "attribute vec3 vertexPosition;\n"
    "attribute vec2 vertexTexCoord;\n"
    "attribute vec3 vertexNormal;\n"
    "attribute vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "uniform mat4 matNormal;\n"
    "varying vec3 fragPosition;\n"
    "varying vec2 fragTexCoord;\n"
    "varying vec3 fragNormal;\n"
    "varying vec4 fragColor;\n"
    "void main() {\n"
    "    vec4 worldPos = matModel * vec4(vertexPosition, 1.0);\n"
    "    fragPosition = worldPos.xyz;\n"
    "    fragTexCoord = vertexTexCoord;\n"
    "    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));\n"
    "    fragColor = vertexColor;\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *LIT_FS =
    "#version 100\n"
    "precision mediump float;\n"
    "varying vec3 fragPosition;\n"
    "varying vec2 fragTexCoord;\n"
    "varying vec3 fragNormal;\n"
    "varying vec4 fragColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform int useTex;\n"
    "uniform vec3 viewPos;\n"
    "uniform vec3 moonDir;\n"
    "uniform vec3 moonColor;\n"
    "uniform vec3 ambientColor;\n"
    "uniform vec3 fogColor;\n"
    "uniform float fogNear;\n"
    "uniform float fogFar;\n"
    "uniform vec3 emissive;\n"
    "uniform vec3 lightPos[2];\n"
    "uniform vec3 lightColor[2];\n"
    "uniform float lightIntensity[2];\n"
    "uniform float lightRange[2];\n"
    "void main() {\n"
    "    vec4 base = fragColor * colDiffuse;\n"
    "    if (useTex == 1) base *= texture2D(texture0, fragTexCoord);\n"
    "    vec3 N = normalize(fragNormal);\n"
    "    vec3 L = normalize(moonDir);\n"
    "    float diff = max(dot(N, L), 0.0);\n"
    "    vec3 lit = base.rgb * (ambientColor + moonColor * diff);\n"
    "    for (int i = 0; i < 2; i++) {\n"
    "        if (lightIntensity[i] > 0.001) {\n"
    "            vec3 toL = lightPos[i] - fragPosition;\n"
    "            float d = length(toL);\n"
    "            if (d < lightRange[i]) {\n"
    "                vec3 ld = toL / max(d, 0.001);\n"
    "                float ndl = max(dot(N, ld), 0.0);\n"
    "                float att = 1.0 - smoothstep(0.0, lightRange[i], d);\n"
    "                att = att * att;\n"
    "                lit += base.rgb * lightColor[i] * (ndl * att * lightIntensity[i]);\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    lit += emissive;\n"
    "    float dist = length(viewPos - fragPosition);\n"
    "    float fog = clamp((dist - fogNear) / max(fogFar - fogNear, 0.001), 0.0, 1.0);\n"
    "    vec3 col = mix(lit, fogColor, fog);\n"
    "    gl_FragColor = vec4(col, base.a);\n"
    "}\n";
#endif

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

#if defined(PLATFORM_WEB)
    gScene.litShader = LoadShaderFromMemory(LIT_VS, LIT_FS);
    gScene.litShader.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(gScene.litShader, "matModel");
    gScene.litShader.locs[SHADER_LOC_MATRIX_NORMAL] = GetShaderLocation(gScene.litShader, "matNormal");
    gScene.litShader.locs[SHADER_LOC_VECTOR_VIEW] = GetShaderLocation(gScene.litShader, "viewPos");

    gScene.locViewPos = GetShaderLocation(gScene.litShader, "viewPos");
    gScene.locMoonDir = GetShaderLocation(gScene.litShader, "moonDir");
    gScene.locMoonColor = GetShaderLocation(gScene.litShader, "moonColor");
    gScene.locAmbientColor = GetShaderLocation(gScene.litShader, "ambientColor");
    gScene.locFogColor = GetShaderLocation(gScene.litShader, "fogColor");
    gScene.locFogNear = GetShaderLocation(gScene.litShader, "fogNear");
    gScene.locFogFar = GetShaderLocation(gScene.litShader, "fogFar");
    gScene.locEmissive = GetShaderLocation(gScene.litShader, "emissive");
    gScene.locUseTex = GetShaderLocation(gScene.litShader, "useTex");

    for (int i = 0; i < 2; i++) {
        char buf[32];
        snprintf(buf, sizeof(buf), "lightPos[%d]", i);
        gScene.locLightPos[i] = GetShaderLocation(gScene.litShader, buf);
        snprintf(buf, sizeof(buf), "lightColor[%d]", i);
        gScene.locLightColor[i] = GetShaderLocation(gScene.litShader, buf);
        snprintf(buf, sizeof(buf), "lightIntensity[%d]", i);
        gScene.locLightIntensity[i] = GetShaderLocation(gScene.litShader, buf);
        snprintf(buf, sizeof(buf), "lightRange[%d]", i);
        gScene.locLightRange[i] = GetShaderLocation(gScene.litShader, buf);
    }

    Vector3 moonDir = Vector3Normalize((Vector3){ -18.0f, 34.0f, -10.0f });
    SetShaderValue(gScene.litShader, gScene.locMoonDir, &moonDir, SHADER_UNIFORM_VEC3);
    Vector3 zero = { 0.0f, 0.0f, 0.0f };
    SetShaderValue(gScene.litShader, gScene.locEmissive, &zero, SHADER_UNIFORM_VEC3);
    int useTex = 0;
    SetShaderValue(gScene.litShader, gScene.locUseTex, &useTex, SHADER_UNIFORM_INT);
#else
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

    gScene.lanternLight = R3D_CreateLight(R3D_LIGHT_OMNI);
    R3D_SetLightColor(gScene.lanternLight, (Color){ 255, 166, 74, 255 });
    R3D_SetLightRange(gScene.lanternLight, 10.5f);
    R3D_SetLightFalloff(gScene.lanternLight, 1.5f);
    R3D_EnableLight(gScene.lanternLight);

    gScene.muzzleLight = R3D_CreateLight(R3D_LIGHT_OMNI);
    R3D_SetLightColor(gScene.muzzleLight, (Color){ 255, 166, 77, 255 });
    R3D_SetLightRange(gScene.muzzleLight, 14.0f);
    R3D_SetLightFalloff(gScene.muzzleLight, 1.3f);
    R3D_DisableLight(gScene.muzzleLight);
#endif
}

void scene_update_lighting(Vector3 lanternPos, float lanternInt,
                           Vector3 muzzlePos, float muzzleInt, Color muzzleCol) {
#if defined(PLATFORM_WEB)
    float viewPos[3] = { gScene.camera.position.x, gScene.camera.position.y, gScene.camera.position.z };
    SetShaderValue(gScene.litShader, gScene.locViewPos, viewPos, SHADER_UNIFORM_VEC3);

    float mi = gScene.moonIntensity;
    float moonCol[3] = { 0.77f * 0.72f * mi, 0.83f * 0.72f * mi, 0.95f * 0.72f * mi };
    SetShaderValue(gScene.litShader, gScene.locMoonColor, moonCol, SHADER_UNIFORM_VEC3);

    float ai = gScene.ambientIntensity;
    float ambCol[3] = { 0.29f * 0.65f * ai, 0.36f * 0.65f * ai, 0.50f * 0.65f * ai };
    SetShaderValue(gScene.litShader, gScene.locAmbientColor, ambCol, SHADER_UNIFORM_VEC3);

    float fogCol[3] = {
        (float)gScene.fogColor.r / 255.0f,
        (float)gScene.fogColor.g / 255.0f,
        (float)gScene.fogColor.b / 255.0f
    };
    SetShaderValue(gScene.litShader, gScene.locFogColor, fogCol, SHADER_UNIFORM_VEC3);
    SetShaderValue(gScene.litShader, gScene.locFogNear, &gScene.fogNear, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gScene.litShader, gScene.locFogFar, &gScene.fogFar, SHADER_UNIFORM_FLOAT);

    float l0Pos[3] = { lanternPos.x, lanternPos.y, lanternPos.z };
    float l0Col[3] = { 1.0f, 0.65f, 0.29f };
    float l0Range = 9.5f;
    SetShaderValue(gScene.litShader, gScene.locLightPos[0], l0Pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(gScene.litShader, gScene.locLightColor[0], l0Col, SHADER_UNIFORM_VEC3);
    SetShaderValue(gScene.litShader, gScene.locLightIntensity[0], &lanternInt, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gScene.litShader, gScene.locLightRange[0], &l0Range, SHADER_UNIFORM_FLOAT);

    float l1Pos[3] = { muzzlePos.x, muzzlePos.y, muzzlePos.z };
    float l1Col[3] = { (float)muzzleCol.r / 255.0f, (float)muzzleCol.g / 255.0f, (float)muzzleCol.b / 255.0f };
    float l1Range = 14.0f;
    SetShaderValue(gScene.litShader, gScene.locLightPos[1], l1Pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(gScene.litShader, gScene.locLightColor[1], l1Col, SHADER_UNIFORM_VEC3);
    SetShaderValue(gScene.litShader, gScene.locLightIntensity[1], &muzzleInt, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gScene.litShader, gScene.locLightRange[1], &l1Range, SHADER_UNIFORM_FLOAT);
#else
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
#endif
}

void scene_cleanup(void) {
#if defined(PLATFORM_WEB)
    UnloadShader(gScene.litShader);
#else
    R3D_DestroyLight(gScene.moonLight);
    R3D_DestroyLight(gScene.lanternLight);
    R3D_DestroyLight(gScene.muzzleLight);
    R3D_Close();
#endif
}
