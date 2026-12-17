#include "actions.h"
#include "animation.h"

static ActionCallback onWaitComplete = NULL;

//set a time in seconds that triggers ActionCallback when done
void action_wait(HWND hwnd, int seconds, ActionCallback callback) {
    onWaitComplete = callback;
    SetTimer(hwnd, ACTION_TIMER_ID, seconds * 1000, NULL);
}

void action_handle_timer(HWND hwnd) {
    KillTimer(hwnd, ACTION_TIMER_ID);
    if (onWaitComplete) {
        ActionCallback callback = onWaitComplete;
        onWaitComplete = NULL;
        callback(hwnd);
    }
}

void action_enter(HWND hwnd) {
    animation_set_callback(action_wait_complete);
    sprite_enter(hwnd);
}

void action_exit(HWND hwnd) {
    animation_set_callback(action_close_app);
    sprite_exit(hwnd);
}

void action_close_app(HWND hwnd) {
    DestroyWindow(hwnd);
}

void action_wait_complete(HWND hwnd) {
    action_wait(hwnd, 5, action_exit);
}