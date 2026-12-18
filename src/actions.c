#include "actions.h"
#include "animation.h"
#include "sprite.h"
#include <stdio.h>
#include "dialogue.h"

static ActionCallback onWaitComplete = NULL;
static callback_parameter onWaitCompleteData = NO_CALLBACK_PARAMETER;

static int squishCounter = 0;
static int giftOpened = FALSE;
static Sprite talking1 = {0};
static Sprite talking2 = {0};
static DialogueLine gift_open[] = {
    {"Merry Christmas!!", 4000, 3000},
    {"I digitized myself!", 3000, 2000},
    {"Now I can bother you even more while you work", 4000, 3000},
    {":3", 2000, 500},
    {"Left click to pet me!", 5000, 2000},
    {"Right click if you hate me and want to get rid of me", 5000, 3000}
};

//set a time in seconds that triggers ActionCallback when done
void action_wait(HWND hwnd, int seconds, ActionCallback callback, callback_parameter data) {
    onWaitComplete = callback;
    onWaitCompleteData = data;
    SetTimer(hwnd, ACTION_TIMER_ID, seconds * 1000, NULL);
}

void action_handle_timer(HWND hwnd) {
    KillTimer(hwnd, ACTION_TIMER_ID);
    if (onWaitComplete) {
        ActionCallback callback = onWaitComplete;
        callback_parameter callbackData = onWaitCompleteData;
        onWaitComplete = NULL;
        onWaitCompleteData = NO_CALLBACK_PARAMETER;
        callback(hwnd, callbackData);
    }
}

void action_enter(HWND hwnd, callback_parameter none) {
    //animation_set_callback(action_wait_complete, NO_CALLBACK_PARAMETER);
    sprite_enter(hwnd);
    squishCounter = 0;
}

void action_exit(HWND hwnd, callback_parameter none) {
    printf("\nAction Exit");
    sprite_exit(hwnd);
    squishCounter = 0;
}

void action_goodbye(HWND hwnd, callback_parameter none) {
    dialogue_show("Bye byeee", 10000, 1000);
    animation_change_sprite("assets/sprites/gift_wave.png");
    animation_set_callback(action_close_app, NO_CALLBACK_PARAMETER);
    sprite_exit(hwnd);
}

void action_close_app(HWND hwnd, callback_parameter none) {
    DestroyWindow(hwnd); 
}

void action_wait_complete(HWND hwnd, callback_parameter none) {
    action_wait(hwnd, 2, action_exit, NO_CALLBACK_PARAMETER);
}

void action_jiggle(HWND hwnd, callback_parameter none) {
    sprite_jiggle(hwnd);
    squishCounter++;
    printf("%d", squishCounter);
}
//  example usage:
//  animation_set_callback(action_change_sprite, (callback_parameter){.type = PATH_TYPE, .value.value_path = "assets/sprites/gift_surprise.png"});
void action_change_sprite(HWND hwnd, callback_parameter sprite_path) {
    if(sprite_path.type != PATH_TYPE) return;

    animation_change_sprite(sprite_path.value.value_path);
}

void action_gift_open_continue(HWND hwnd, callback_parameter none) {
    animation_change_sprite("assets/sprites/gift_talk1.png");
    if (!sprite_load(&talking1, "assets/sprites/gift_talk1.png")) {
        return;
    }
    if (!sprite_load(&talking2, "assets/sprites/gift_talk2.png")) {
        return;
    }
    animation_change_sprite("assets/sprites/gift_talk1.png");

    dialogue_set_animation(&talking1, &talking2, 200);
    dialogue_start(gift_open, 6);
}

void action_gift_open(HWND hwnd, callback_parameter none) {
    animation_change_sprite("assets/sprites/gift_surprise.png");
    action_enter(hwnd, NO_CALLBACK_PARAMETER);
    dialogue_show("SURPRISE!!!", 5000, 0);
    action_wait(hwnd, 5, action_gift_open_continue, NO_CALLBACK_PARAMETER);
}

void action_gift_box(HWND hwnd, callback_parameter none) {
    sprite_jiggle(hwnd);
    squishCounter++;
    printf("%d", squishCounter);

    if (squishCounter >= 3 && giftOpened == FALSE) {
        animation_change_sprite("assets/items/gift_open.png");
        giftOpened = TRUE;
        action_exit(hwnd, NO_CALLBACK_PARAMETER);
        animation_set_callback(action_gift_open, NO_CALLBACK_PARAMETER);
        action_exit(hwnd, NO_CALLBACK_PARAMETER);
    }
}