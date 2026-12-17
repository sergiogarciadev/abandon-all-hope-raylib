#ifndef R3D_RAYLIB62_COMPAT_H
#define R3D_RAYLIB62_COMPAT_H

#include <stddef.h>
#include <string.h>
#include "raylib.h"

/* Raylib 6.2 replaced ImageDraw(dst, src, srcRec, dstRec, tint) with ImageDrawImagePro */
#define ImageDraw(dst, src, srcRec, dstRec, tint) \
    ImageDrawImagePro((dst), (src), (srcRec), (dstRec), (Vector2){ 0.0f, 0.0f }, 0.0f, (tint))

#endif
