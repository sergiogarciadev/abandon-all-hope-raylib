#include "input.h"
#include "math_util.h"
#include <math.h>
#include <string.h>

static void stick_defaults(VirtualStick *left, VirtualStick *right) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    float r = clampf(fminf((float)sw, (float)sh) * 0.11f, 44.0f, 76.0f);
    float mx = r + 36.0f;
    float my = r + 36.0f;

    float lx = mx + ((float)sw * 0.5f - mx) * 0.20f;
    float cy = ((float)sh - my) + ((float)sh * 0.5f - ((float)sh - my)) * 0.20f;

    left->radius = r;
    left->center = (Vector2){ lx, cy };
    if (!left->active) {
        left->knob = left->center;
        left->value = (Vector2){ 0.0f, 0.0f };
    }

    right->radius = r;
    right->center = (Vector2){ (float)sw - lx, cy };
    if (!right->active) {
        right->knob = right->center;
        right->value = (Vector2){ 0.0f, 0.0f };
    }
}

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#define MAX_WEB_KEYS 512
#define MAX_WEB_BTNS 8

static bool sKeyDown[MAX_WEB_KEYS];
static bool sKeyPressed[MAX_WEB_KEYS];
static bool sMouseDown[MAX_WEB_BTNS];
static bool sMousePressed[MAX_WEB_BTNS];
static Vector2 sMousePos = { 0.0f, 0.0f };
static bool sMouseSeen = false;

static bool sTouchDevice = false;
static bool sTouchGameplay = false;
static VirtualStick sLeftStick = {0};
static VirtualStick sRightStick = {0};
static long sLeftTouchId = -1;
static long sRightTouchId = -1;
static long sUiTouchId = -1;
static bool sTouchReloadPressed = false;
static bool sTouchPausePressed = false;

Rectangle input_reload_button_rect(void) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    return (Rectangle){ (float)sw - 118.0f, ((float)sh - 44.0f) * 0.5f, 100.0f, 44.0f };
}

Rectangle input_pause_button_rect(void) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    return (Rectangle){ ((float)sw - 96.0f) * 0.5f, (float)sh - 38.0f, 96.0f, 30.0f };
}

static int map_dom_code(const char *code) {
    if (!code) return 0;
    if (strcmp(code, "KeyW") == 0) return KEY_W;
    if (strcmp(code, "KeyA") == 0) return KEY_A;
    if (strcmp(code, "KeyS") == 0) return KEY_S;
    if (strcmp(code, "KeyD") == 0) return KEY_D;
    if (strcmp(code, "KeyR") == 0) return KEY_R;
    if (strcmp(code, "KeyM") == 0) return KEY_M;
    if (strcmp(code, "KeyP") == 0) return KEY_P;
    if (strcmp(code, "ArrowUp") == 0) return KEY_UP;
    if (strcmp(code, "ArrowDown") == 0) return KEY_DOWN;
    if (strcmp(code, "ArrowLeft") == 0) return KEY_LEFT;
    if (strcmp(code, "ArrowRight") == 0) return KEY_RIGHT;
    if (strcmp(code, "Escape") == 0) return KEY_ESCAPE;
    if (strcmp(code, "Enter") == 0 || strcmp(code, "NumpadEnter") == 0) return KEY_ENTER;
    if (strcmp(code, "Space") == 0) return KEY_SPACE;
    if (strcmp(code, "Digit1") == 0) return KEY_ONE;
    if (strcmp(code, "Digit2") == 0) return KEY_TWO;
    if (strcmp(code, "Digit3") == 0) return KEY_THREE;
    return 0;
}

static EM_BOOL on_web_key(int eventType, const EmscriptenKeyboardEvent *e, void *userData) {
    (void)userData;
    int key = map_dom_code(e->code);
    if (key > 0 && key < MAX_WEB_KEYS) {
        if (eventType == EMSCRIPTEN_EVENT_KEYDOWN) {
            if (!sKeyDown[key]) sKeyPressed[key] = true;
            sKeyDown[key] = true;
        } else if (eventType == EMSCRIPTEN_EVENT_KEYUP) {
            sKeyDown[key] = false;
        }
        return EM_TRUE;
    }
    return EM_FALSE;
}

static Vector2 scale_web_coords(double targetX, double targetY) {
    double cw = EM_ASM_DOUBLE({
        var c = document.getElementById('canvas');
        return c ? c.clientWidth : window.innerWidth;
    });
    double ch = EM_ASM_DOUBLE({
        var c = document.getElementById('canvas');
        return c ? c.clientHeight : window.innerHeight;
    });
    float sx = cw > 0.0 ? (float)GetScreenWidth() / (float)cw : 1.0f;
    float sy = ch > 0.0 ? (float)GetScreenHeight() / (float)ch : 1.0f;
    return (Vector2){ (float)targetX * sx, (float)targetY * sy };
}

static void update_web_mouse_pos(const EmscriptenMouseEvent *e) {
    sMousePos = scale_web_coords((double)e->targetX, (double)e->targetY);
    sMouseSeen = true;
}

static EM_BOOL on_web_mouse(int eventType, const EmscriptenMouseEvent *e, void *userData) {
    (void)userData;
    if (sTouchDevice && sTouchGameplay) return EM_FALSE;
    update_web_mouse_pos(e);
    int btn = e->button;
    if (btn >= 0 && btn < MAX_WEB_BTNS) {
        if (eventType == EMSCRIPTEN_EVENT_MOUSEDOWN) {
            if (!sMouseDown[btn]) sMousePressed[btn] = true;
            sMouseDown[btn] = true;
        } else if (eventType == EMSCRIPTEN_EVENT_MOUSEUP) {
            sMouseDown[btn] = false;
        }
    }
    return EM_FALSE;
}

static void update_stick_knob(VirtualStick *s, Vector2 pt) {
    float dx = pt.x - s->center.x;
    float dy = pt.y - s->center.y;
    float dist = hypotf(dx, dy);
    float r = s->radius > 1.0f ? s->radius : 56.0f;
    if (dist > r) {
        dx = (dx / dist) * r;
        dy = (dy / dist) * r;
    }
    s->knob = (Vector2){ s->center.x + dx, s->center.y + dy };
    float normX = dx / r;
    float normY = dy / r;
    float mag = hypotf(normX, normY);
    if (mag < 0.12f) {
        s->value = (Vector2){ 0.0f, 0.0f };
    } else {
        s->value = (Vector2){ normX, normY };
    }
}

static void reset_sticks(void) {
    sLeftTouchId = -1;
    sRightTouchId = -1;
    sLeftStick.active = false;
    sRightStick.active = false;
    stick_defaults(&sLeftStick, &sRightStick);
}

static EM_BOOL on_web_touch(int eventType, const EmscriptenTouchEvent *e, void *userData) {
    (void)userData;
    sTouchDevice = true;
    stick_defaults(&sLeftStick, &sRightStick);
    int sw = GetScreenWidth();

    for (int i = 0; i < e->numTouches; i++) {
        const EmscriptenTouchPoint *tp = &e->touches[i];
        if (!tp->isChanged) continue;
        Vector2 pt = scale_web_coords((double)tp->targetX, (double)tp->targetY);

        if (eventType == EMSCRIPTEN_EVENT_TOUCHSTART) {
            if (sTouchGameplay) {
                if (CheckCollisionPointRec(pt, input_reload_button_rect())) {
                    sTouchReloadPressed = true;
                } else if (CheckCollisionPointRec(pt, input_pause_button_rect())) {
                    sTouchPausePressed = true;
                } else if (pt.x < (float)sw * 0.5f && sLeftTouchId < 0) {
                    sLeftTouchId = tp->identifier;
                    sLeftStick.active = true;
                    float d = hypotf(pt.x - sLeftStick.center.x, pt.y - sLeftStick.center.y);
                    if (d > sLeftStick.radius * 1.5f) {
                        sLeftStick.center = pt;
                    }
                    update_stick_knob(&sLeftStick, pt);
                } else if (pt.x >= (float)sw * 0.5f && sRightTouchId < 0) {
                    sRightTouchId = tp->identifier;
                    sRightStick.active = true;
                    float d = hypotf(pt.x - sRightStick.center.x, pt.y - sRightStick.center.y);
                    if (d > sRightStick.radius * 1.5f) {
                        sRightStick.center = pt;
                    }
                    update_stick_knob(&sRightStick, pt);
                }
            } else {
                sUiTouchId = tp->identifier;
                sMousePos = pt;
                sMouseSeen = true;
                if (!sMouseDown[0]) sMousePressed[0] = true;
                sMouseDown[0] = true;
            }
        } else if (eventType == EMSCRIPTEN_EVENT_TOUCHMOVE) {
            if (sTouchGameplay) {
                if (tp->identifier == sLeftTouchId) {
                    update_stick_knob(&sLeftStick, pt);
                } else if (tp->identifier == sRightTouchId) {
                    update_stick_knob(&sRightStick, pt);
                }
            } else if (tp->identifier == sUiTouchId) {
                sMousePos = pt;
                sMouseSeen = true;
            }
        } else if (eventType == EMSCRIPTEN_EVENT_TOUCHEND || eventType == EMSCRIPTEN_EVENT_TOUCHCANCEL) {
            if (tp->identifier == sLeftTouchId) {
                sLeftTouchId = -1;
                sLeftStick.active = false;
                stick_defaults(&sLeftStick, &sRightStick);
            }
            if (tp->identifier == sRightTouchId) {
                sRightTouchId = -1;
                sRightStick.active = false;
                stick_defaults(&sLeftStick, &sRightStick);
            }
            if (tp->identifier == sUiTouchId) {
                sUiTouchId = -1;
                sMousePos = pt;
                sMouseDown[0] = false;
            }
        }
    }
    return EM_TRUE;
}

void input_init(void) {
    memset(sKeyDown, 0, sizeof(sKeyDown));
    memset(sKeyPressed, 0, sizeof(sKeyPressed));
    memset(sMouseDown, 0, sizeof(sMouseDown));
    memset(sMousePressed, 0, sizeof(sMousePressed));
    sTouchDevice = EM_ASM_INT({
        var hasTouch = ('ontouchstart' in window) || (navigator.maxTouchPoints > 0);
        var coarse = window.matchMedia && window.matchMedia('(pointer: coarse)').matches;
        var mobileUa = /Android|iPhone|iPad|iPod|Mobile/i.test(navigator.userAgent);
        return (hasTouch && (coarse || mobileUa)) ? 1 : 0;
    }) != 0;
    reset_sticks();

    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, 1, on_web_key);
    emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, 1, on_web_key);
    emscripten_set_mousemove_callback("#canvas", NULL, 1, on_web_mouse);
    emscripten_set_mousedown_callback("#canvas", NULL, 1, on_web_mouse);
    emscripten_set_mouseup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, 1, on_web_mouse);

    emscripten_set_touchstart_callback("#canvas", NULL, 1, on_web_touch);
    emscripten_set_touchmove_callback("#canvas", NULL, 1, on_web_touch);
    emscripten_set_touchend_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, 1, on_web_touch);
    emscripten_set_touchcancel_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, 1, on_web_touch);
}

void input_end_frame(void) {
    memset(sKeyPressed, 0, sizeof(sKeyPressed));
    memset(sMousePressed, 0, sizeof(sMousePressed));
    sTouchReloadPressed = false;
    sTouchPausePressed = false;
}

bool input_key_down(int key) {
    return IsKeyDown(key) || (key >= 0 && key < MAX_WEB_KEYS && sKeyDown[key]);
}

bool input_key_pressed(int key) {
    return IsKeyPressed(key) || (key >= 0 && key < MAX_WEB_KEYS && sKeyPressed[key]);
}

Vector2 input_mouse_pos(void) {
    return sMouseSeen ? sMousePos : GetMousePosition();
}

bool input_mouse_down(int button) {
    return IsMouseButtonDown(button) || (button >= 0 && button < MAX_WEB_BTNS && sMouseDown[button]);
}

bool input_mouse_pressed(int button) {
    return IsMouseButtonPressed(button) || (button >= 0 && button < MAX_WEB_BTNS && sMousePressed[button]);
}

bool input_is_touch_device(void) {
    return sTouchDevice;
}

void input_set_touch_gameplay(bool enabled) {
    if (sTouchGameplay != enabled) {
        sTouchGameplay = enabled;
        if (!enabled) {
            reset_sticks();
        }
    }
    stick_defaults(&sLeftStick, &sRightStick);
}

VirtualStick input_left_stick(void) {
    stick_defaults(&sLeftStick, &sRightStick);
    return sLeftStick;
}

VirtualStick input_right_stick(void) {
    stick_defaults(&sLeftStick, &sRightStick);
    return sRightStick;
}

Vector2 input_touch_move(void) {
    return sLeftStick.active ? sLeftStick.value : (Vector2){ 0.0f, 0.0f };
}

bool input_touch_aim(Vector2 *dirOut, bool *firingOut) {
    if (!sRightStick.active) return false;
    float mag = hypotf(sRightStick.value.x, sRightStick.value.y);
    if (dirOut) *dirOut = sRightStick.value;
    if (firingOut) *firingOut = (mag > 0.22f);
    return true;
}

bool input_touch_reload_pressed(void) {
    return sTouchReloadPressed;
}

bool input_touch_pause_pressed(void) {
    return sTouchPausePressed;
}

#else

void input_init(void) {}
void input_end_frame(void) {}
bool input_key_down(int key) { return IsKeyDown(key); }
bool input_key_pressed(int key) { return IsKeyPressed(key); }
Vector2 input_mouse_pos(void) { return GetMousePosition(); }
bool input_mouse_down(int button) { return IsMouseButtonDown(button); }
bool input_mouse_pressed(int button) { return IsMouseButtonPressed(button); }

bool input_is_touch_device(void) { return false; }
void input_set_touch_gameplay(bool enabled) { (void)enabled; }
VirtualStick input_left_stick(void) {
    VirtualStick l = {0}, r = {0};
    stick_defaults(&l, &r);
    return l;
}
VirtualStick input_right_stick(void) {
    VirtualStick l = {0}, r = {0};
    stick_defaults(&l, &r);
    return r;
}
Vector2 input_touch_move(void) { return (Vector2){ 0.0f, 0.0f }; }
bool input_touch_aim(Vector2 *dirOut, bool *firingOut) {
    (void)dirOut;
    (void)firingOut;
    return false;
}
Rectangle input_reload_button_rect(void) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    return (Rectangle){ (float)sw - 118.0f, ((float)sh - 44.0f) * 0.5f, 100.0f, 44.0f };
}
Rectangle input_pause_button_rect(void) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    return (Rectangle){ ((float)sw - 96.0f) * 0.5f, (float)sh - 38.0f, 96.0f, 30.0f };
}
bool input_touch_reload_pressed(void) { return false; }
bool input_touch_pause_pressed(void) { return false; }

#endif
