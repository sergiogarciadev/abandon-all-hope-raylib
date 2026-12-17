#ifndef INPUT_H
#define INPUT_H

#include "raylib.h"
#include <stdbool.h>

typedef struct {
    bool active;
    Vector2 center;
    Vector2 knob;
    Vector2 value;
    float radius;
} VirtualStick;

void input_init(void);
void input_end_frame(void);

bool input_key_down(int key);
bool input_key_pressed(int key);
Vector2 input_mouse_pos(void);
bool input_mouse_down(int button);
bool input_mouse_pressed(int button);

bool input_is_touch_device(void);
void input_set_touch_gameplay(bool enabled);
VirtualStick input_left_stick(void);
VirtualStick input_right_stick(void);
Vector2 input_touch_move(void);
bool input_touch_aim(Vector2 *dirOut, bool *firingOut);

#endif // INPUT_H
