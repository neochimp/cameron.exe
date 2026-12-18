#ifndef ANIMATION_H
#define ANIMATION_H
#include "sprite.h"
#include "actions.h"
#include <windows.h>

#define ANIMATION_TIMER_ID 1
#define TIMER_INTERVAL 8

typedef enum {
    ANIM_NONE,
    ANIM_ENTER,
    ANIM_EXIT,
    ANIM_JIGGLE
} AnimationType;

void animation_init(Sprite* sprite);
void animation_update(HWND hwnd);

//pointer to a function that is called once animation finishes
typedef void (*AnimationCallback)(HWND hwnd, callback_parameter data);
//set the function that will occur after animation finishes
void animation_set_callback(AnimationCallback callback, callback_parameter data);
int animation_change_sprite(const char* path);

void sprite_enter(HWND hwnd);
void sprite_exit(HWND hwnd);
void sprite_jiggle(HWND hwnd);

#endif