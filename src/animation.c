#include <windows.h>
#include "animation.h"
#include "renderer.h"
#include "window.h"

#define ENTER_SPEED 2

static Sprite* activeSprite = NULL;

static int entering = FALSE;
static int targetY = 0;
static int currentX = 0;

void animation_init(Sprite* sprite) {
    activeSprite = sprite;
}

void animation_update(HWND hwnd) {
    if (!entering || !activeSprite) return;

    activeSprite->y -= ENTER_SPEED;

    if (activeSprite->y <= targetY) {
        activeSprite->y = targetY;
        entering = FALSE;

        KillTimer(hwnd, TIMER_ID);
    }
    renderer_draw(hwnd, activeSprite, currentX, activeSprite->y);    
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
    entering = TRUE;

    SetTimer(hwnd, TIMER_ID, TIMER_INTERVAL, NULL);
}
