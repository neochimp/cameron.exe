#ifndef ACTIONS_H
#define ACTIONS_H
#include <windows.h>
#define ACTION_TIMER_ID 2

//pointer to function that is called once action is completed
typedef void (*ActionCallback)(HWND hwnd);

void action_wait(HWND hwnd, int seconds, ActionCallback callback);
void action_handle_timer(HWND hwnd);

//callback compatible functions
void action_enter(HWND hwnd);
void action_exit(HWND hwnd);
void action_close_app(HWND hwnd);
void action_wait_complete(HWND hwnd);

#endif