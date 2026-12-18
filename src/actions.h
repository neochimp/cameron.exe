#ifndef ACTIONS_H
#define ACTIONS_H
#include <windows.h>
#define ACTION_TIMER_ID 2
#define NO_CALLBACK_PARAMETER ((callback_parameter){ .type = EMPTY })

//union to pass one option of many to callback function
typedef union {
    int value_int;
    int value_bool;
    float value_float;
    char* value_path;
} data;

//used to identify what is stored in the callback parameter
typedef enum {
    EMPTY,
    INT_TYPE,
    BOOL_TYPE,
    FLOAT_TYPE,
    PATH_TYPE,
} datatype;

//wrapper for callback parameter with identifier
typedef struct {
    datatype type;
    data value;
} callback_parameter;

//pointer to function that is called once action is completed
typedef void (*ActionCallback)(HWND hwnd, callback_parameter data);

void action_wait(HWND hwnd, int seconds, ActionCallback callback, callback_parameter data);
void action_handle_timer(HWND hwnd);

//callback compatible functions
void action_enter(HWND hwnd, callback_parameter none);
void action_exit(HWND hwnd, callback_parameter none);
void action_goodbye(HWND hwnd, callback_parameter none);
void action_close_app(HWND hwnd, callback_parameter none);
void action_wait_complete(HWND hwnd, callback_parameter none);
void action_jiggle(HWND hwnd, callback_parameter none);
void action_change_sprite(HWND hwnd, callback_parameter sprite_path);

//unique events
void action_gift_box(HWND hwnd, callback_parameter none);

#endif