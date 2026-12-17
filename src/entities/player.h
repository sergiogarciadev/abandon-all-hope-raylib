#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"
#if !defined(PLATFORM_WEB)
#include "r3d/r3d.h"
#endif
#include <stdbool.h>

typedef struct {
    Vector3 position;
    float rotY;
    bool visible;

    // Rig animation state
    float phase;
    float gait;
    float turnW;
    bool turning;
    float hipYaw;
    bool back;
    Vector3 stride;
    float leanF, leanS;
    float kick;
    float flash;
    float flashPeak;
    Color flashColor;
    float reload;
    bool magDropped;
    float t;

    // Computed world transforms for rendering
    Matrix mRoot;
    Matrix mLower;
    Matrix mPelvis;
    Matrix mUpper;
    Matrix mHead;
    Matrix mGun;
    Matrix mMag;
    Matrix mSpareMag;
    bool magVisible;
    bool spareMagVisible;

    Matrix mThigh[2];
    Matrix mShin[2];
    Matrix mBoot[2];
    Matrix mUpperArm[2];
    Matrix mForearm[2];
    Matrix mHand[2];

    Vector3 muzzleWorldPos;
    Vector3 muzzleLightPos;
    float muzzleLightInt;
    float flashRotZ;
    float flashScale;

    // Meshes / Models
    Texture2D plaidTex;
#if defined(PLATFORM_WEB)
    Model pelvisModel;
    Model thighModel;
    Model shinModel;
    Model bootModel;
    Model upperFlannelModel;
    Model upperGearModel;
    Model headModel;
    Model gunModel;
    Model magModel;
    Model upperArmModel;
    Model forearmModel;
    Model handModel;
#else
    R3D_Mesh pelvisMesh;
    R3D_Mesh thighMesh;
    R3D_Mesh shinMesh;
    R3D_Mesh bootMesh;
    R3D_Mesh upperFlannelMesh;
    R3D_Mesh upperGearMesh;
    R3D_Mesh headMesh;
    R3D_Mesh gunMesh;
    R3D_Mesh magMesh;
    R3D_Mesh upperArmMesh;
    R3D_Mesh forearmMesh;
    R3D_Mesh handMesh;
#endif
} PlayerRig;

extern PlayerRig gPlayer;

void player_init(void);
void player_animate(float dt, float mx, float mz);
void player_muzzle_flash(bool hot);
void player_draw(void);
void player_draw_muzzle_flash(void);
void player_cleanup(void);

#endif // PLAYER_H
