#include <windows.h>
#include "animation.h"
#include "renderer.h"
#include "window.h"
#include <math.h>
#include <stdio.h>

#define ANIMATION_SPEED 2
#define JIGGLE_DURATION 400

static Sprite* activeSprite = NULL;
static AnimationType currentAnimation = ANIM_NONE;
static DWORD animationStartTime = 0;
static AnimationCallback onAnimationComplete = NULL;
static callback_parameter onAnimationCompleteData = NO_CALLBACK_PARAMETER;

static int targetY = 0;
static int currentX = 0;

void animation_init(Sprite* sprite) {
    activeSprite = sprite;
}

typedef struct {
    float time;
    float scale_x;
    float scale_y;
} JiggleKeyframe;

static const JiggleKeyframe jiggleFrames[] = {
    {0.00f, 1.00f, 1.00f},  // Normal
    {0.15f, 1.12f, 0.82f},  // Squash
    {0.40f, 0.92f, 1.12f},  // Stretch
    {0.65f, 1.05f, 0.96f},  // Overshoot
    {1.00f, 1.00f, 1.00f}   // Settle
};

#define JIGGLE_FRAME_COUNT \
    (sizeof(jiggleFrames) / sizeof(jiggleFrames[0]))

static void animation_jiggle_update(void) {
    float t = (float)(GetTickCount() - animationStartTime)
              / JIGGLE_DURATION;

    if (t >= 1.0f) {
        activeSprite->scale_x = 1.0f;
        activeSprite->scale_y = 1.0f;
        currentAnimation = ANIM_NONE;
        return;
    }

    for (int i = 0; i < JIGGLE_FRAME_COUNT - 1; i++) {
        JiggleKeyframe a = jiggleFrames[i];
        JiggleKeyframe b = jiggleFrames[i + 1];

        if (t >= a.time && t <= b.time) {
            float progress = (t - a.time) / (b.time - a.time);

            // Smooth interpolation
            progress = progress * progress * (3.0f - 2.0f * progress);

            activeSprite->scale_x =
                a.scale_x + (b.scale_x - a.scale_x) * progress;

            activeSprite->scale_y =
                a.scale_y + (b.scale_y - a.scale_y) * progress;

            break;
        }
    }
}

void animation_update(HWND hwnd) {

    if (!activeSprite || currentAnimation == ANIM_NONE) return;
    switch (currentAnimation) {
        case ANIM_ENTER:
        case ANIM_EXIT: {
            int distance = targetY - activeSprite->y;

            //if we are within the expected area of animation
            if (distance <= ANIMATION_SPEED && distance >= -ANIMATION_SPEED) {
                activeSprite->y = targetY;  
                currentAnimation = ANIM_NONE;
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
            break;
        }
        case ANIM_JIGGLE: {
            animation_jiggle_update();

            if (currentAnimation == ANIM_NONE) {
                KillTimer(hwnd, ANIMATION_TIMER_ID);
            }

            break;
        }
        default:
            return;
    }

    renderer_draw(hwnd, activeSprite, currentX, activeSprite->y);    
}

void animation_set_callback(AnimationCallback callback, callback_parameter data) {
    onAnimationComplete = callback;
    onAnimationCompleteData = data;
}

int animation_change_sprite(const char* path) {
    if (!activeSprite) return 0;
    return sprite_change(activeSprite, path);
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
    currentAnimation = ANIM_ENTER;

    activeSprite->scale_x = 1.0f;
    activeSprite->scale_y = 1.0f;

    SetTimer(hwnd, ANIMATION_TIMER_ID, TIMER_INTERVAL, NULL);
}

void sprite_exit(HWND hwnd) {
    printf("SPRITE_EXIT CALLED\n");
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
    currentAnimation = ANIM_EXIT;

    activeSprite->scale_x = 1.0f;
    activeSprite->scale_y = 1.0f;

    SetTimer(hwnd, ANIMATION_TIMER_ID, TIMER_INTERVAL, NULL);

    HWND taskbar = FindWindowA("Shell_TrayWnd", NULL);
    if (taskbar) {
        SetWindowPos(
            hwnd,
            taskbar,
            0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE
        );
    }

}

void sprite_jiggle(HWND hwnd) {
    if (!activeSprite) return;

    //get bottom right screen coords
    int x, y;
    window_get_position(&x, &y);
    
    currentX = x;
    animationStartTime = GetTickCount();

    activeSprite->scale_x = 1.0f;
    activeSprite->scale_y = 1.0f;

    currentAnimation = ANIM_JIGGLE;

    SetTimer(hwnd, ANIMATION_TIMER_ID, TIMER_INTERVAL, NULL);
}