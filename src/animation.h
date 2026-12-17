#ifndef ANIMATION_H
#define ANIMATION_H
#include "sprite.h"

#define TIMER_ID 1
#define TIMER_INTERVAL 8

void animation_init(Sprite* sprite);
void sprite_enter(HWND hwnd);
void animation_update(HWND hwnd);


#endif