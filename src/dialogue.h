#ifndef DIALOGUE_H
#define DIALOGUE_H

#include "sprite.h"
#include <windows.h>

#define DIALOGUE_TIMER_ID 3
#define DIALOGUE_ANIMATION_TIMER_ID 4


typedef struct {
    const char* text;
    int duration; //how long this line stays visible in ms
    int talkDuration;

} DialogueLine;

typedef struct {
    Sprite* frame1;
    Sprite* frame2;
    int currentFrame;
    int active;         //boolean
} DialogueAnimation;

//initialize dialogue system
void dialogue_init(HWND hwnd);

//display one line
void dialogue_show(const char* text, int duration, int talkDuration);

//start sequence of dialogue lines
void dialogue_start(DialogueLine* lines, int count);

//advance to the next line
void dialogue_next(HWND hwnd);

//hide current dialogue
void dialogue_hide(HWND hwnd);

//handle timer messages
void dialogue_handle_timer(HWND hwnd, UINT_PTR timerID);

//talking animation
void dialogue_set_animation(Sprite* frame1, Sprite* frame2, int frameDuration);

//speech bubble stuff
void dialogue_draw(HDC hdc, int x, int y);
void dialogue_get_size(HDC hdc, int* width, int* height);
Sprite* dialogue_get_current_frame(void);
int dialogue_is_visible(void);

#endif