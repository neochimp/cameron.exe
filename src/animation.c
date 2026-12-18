#include <windows.h>
#include "animation.h"
#include "renderer.h"
#include "window.h"

#define ANIMATION_SPEED 2

static Sprite* activeSprite = NULL;
static AnimationCallback onAnimationComplete = NULL;
static callback_parameter onAnimationCompleteData = NO_CALLBACK_PARAMETER;

static int moving = FALSE;
static int targetY = 0;
static int currentX = 0;

void animation_init(Sprite* sprite) {
    activeSprite = sprite;
}

void animation_update(HWND hwnd) {
    if (!moving || !activeSprite) return;

    int distance = targetY - activeSprite->y;

    //if we are within the expected area of animation
    if (distance <= ANIMATION_SPEED && distance >= -ANIMATION_SPEED) {
        activeSprite->y = targetY;  
        moving = FALSE;
        KillTimer(hwnd, ANIMATION_TIMER_ID);

        //if there is an animation callback set trigger and clear it
        if (onAnimationComplete) {
            AnimationCallback callback = onAnimationComplete;
            callback_parameter callback_data = onAnimationCompleteData;
            onAnimationComplete = NULL;
            onAnimationCompleteData = NO_CALLBACK_PARAMETER;
            callback(hwnd, callback_data);
        }

    } else {
        if (distance < 0) {
            activeSprite->y -= ANIMATION_SPEED;
        } else {
            activeSprite->y += ANIMATION_SPEED;
        }
    }

    renderer_draw(hwnd, activeSprite, currentX, activeSprite->y);    
}

void animation_set_callback(AnimationCallback callback, callback_parameter data) {
    onAnimationComplete = callback;
    onAnimationCompleteData = data;
}

void sprite_enter(HWND hwnd) {
    if (!activeSprite) return;

    //get bottom right screen coords
    int x, y;
    window_get_position(&x, &y);
    
    RECT rect; 
    GetClientRect(hwnd, &rect);
    
    //start completely below screen
    activeSprite->y = y + activeSprite->height;

    //final position: bottom of the window
    targetY = y;

    //preserv horizontal position
    currentX = x;
    moving = TRUE;

    SetTimer(hwnd, ANIMATION_TIMER_ID, TIMER_INTERVAL, NULL);
}

void sprite_exit(HWND hwnd) {
    if (!activeSprite) return;

    //get bottom right screen coords
    int x, y;
    window_get_position(&x, &y);
    
    RECT rect; 
    GetClientRect(hwnd, &rect);

    //start above screen
    activeSprite->y = y;

    //final position: completely below screen
    targetY = y + activeSprite->height;

    //preserve horizontal position
    currentX = x;
    moving = TRUE;

    SetTimer(hwnd, ANIMATION_TIMER_ID, TIMER_INTERVAL, NULL);
}