#ifndef SCENE_H
#define SCENE_H

#include "raylib.h"
#include "r3d/r3d.h"

#define CAM_OFFSET_X 0.0f
#define CAM_OFFSET_Y 30.0f
#define CAM_OFFSET_Z 13.0f

typedef struct {
    Camera3D camera;

    R3D_Light moonLight;
    R3D_Light lanternLight;
    R3D_Light muzzleLight;

    Color fogColor;
    float fogNear;
    float fogFar;
    float moonIntensity;
    float ambientIntensity;
} GameScene;

extern GameScene gScene;

void scene_init(void);
void scene_cleanup(void);
void scene_update_lighting(Vector3 lanternPos, float lanternInt,
                           Vector3 muzzlePos, float muzzleInt, Color muzzleCol);

#endif // SCENE_H
