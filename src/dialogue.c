#include <windows.h>
#include "dialogue.h"
#include "renderer.h"
#include <stdlib.h>

#define TALK_DELAY_MIN 100
#define TALK_DELAY_MAX 300

#define BUBBLE_PADDING_X 14
#define BUBBLE_PADDING_Y 18
#define BUBBLE_MAX_TEXT_WIDTH 240

#define BUBBLE_CORNER_RADIUS 16

static HWND g_hwnd = NULL;

//current dialogue
static const char* g_text = NULL; 
static int g_visible = FALSE;

//dialogue sequence
static DialogueLine* g_lines = NULL;
static int g_lineCount = 0;
static int g_currentLine = 0;

//talking animation
static DialogueAnimation g_animation = {0};
static int g_animationActive = FALSE;
static int g_animationFrame = FALSE;
static DWORD g_talkStartTime = 0;
static int g_talkDuration = 0;

DialogueLine gift_open[] = {
    {"Merry Christmas!!", 2000},
    {"I digitized myself!", 1500},
    {"Now I can bother you even more while you work", 3000},
    {":3", 2000}
};

static int get_random_talk_delay(void) {
    return TALK_DELAY_MIN + rand() % (TALK_DELAY_MAX - TALK_DELAY_MIN + 1);
}

void dialogue_init(HWND hwnd) {
    g_hwnd = hwnd;
    srand((unsigned int)GetTickCount());
}

void dialogue_show(const char* text, int duration, int talkDuration) {
    if (!g_hwnd || !text) return;

    g_text = text;
    g_visible = TRUE;

    g_talkDuration = talkDuration;
    g_animationFrame = 0;

    if (g_animation.frame1 &&
        g_animation.frame2 &&
        talkDuration > 0) {

        g_animationActive = TRUE;
        g_talkStartTime = GetTickCount();

        SetTimer(
            g_hwnd,
            DIALOGUE_ANIMATION_TIMER_ID,
            get_random_talk_delay(),
            NULL
        );
    }
    else {
        g_animationActive = FALSE;
        KillTimer(g_hwnd, DIALOGUE_ANIMATION_TIMER_ID);
    }

    renderer_redraw();

    SetTimer(g_hwnd, DIALOGUE_TIMER_ID, duration, NULL);
}

void dialogue_start(DialogueLine* lines, int count) {
    if (!g_hwnd || !lines || count <= 0) return;

    KillTimer(g_hwnd, DIALOGUE_TIMER_ID);
    g_lines = lines;
    g_lineCount = count;
    g_currentLine = 0;

    dialogue_show(
        g_lines[g_currentLine].text,
        g_lines[g_currentLine].duration,
        g_lines[g_currentLine].talkDuration
    );
}

void dialogue_next(HWND hwnd) {
    KillTimer(hwnd, DIALOGUE_TIMER_ID);

    if (!g_lines || g_currentLine + 1 >= g_lineCount) {
        dialogue_hide(hwnd);
        return;
    }

    g_currentLine++;

    dialogue_show(
        g_lines[g_currentLine].text,
        g_lines[g_currentLine].duration,
        g_lines[g_currentLine].talkDuration
    );
}

void dialogue_hide(HWND hwnd) {
    KillTimer(hwnd, DIALOGUE_TIMER_ID);
    KillTimer(hwnd, DIALOGUE_ANIMATION_TIMER_ID);

    g_visible = FALSE;
    g_text = NULL; 
    g_lines = NULL;
    g_lineCount = 0;
    g_currentLine = 0;
    g_animationActive = FALSE;

    renderer_redraw();
}

void dialogue_set_animation(Sprite* frame1, Sprite* frame2, int frameDuration) {
    g_animation.frame1 = frame1;
    g_animation.frame2 = frame2;

    g_animationFrame = 0;

    //if dialogue is already visible, start the animation.
    if (g_visible && frame1 && frame2 && frameDuration > 0) {
        g_animationActive = TRUE;
        SetTimer(g_hwnd, DIALOGUE_ANIMATION_TIMER_ID, frameDuration, NULL);
    }
}

Sprite* dialogue_get_current_frame(void) {
    if (!g_animationActive) return NULL;

    if (g_animationFrame == 0) {
        return g_animation.frame1;
    }

    return g_animation.frame2;
}

void dialogue_handle_timer(HWND hwnd, UINT_PTR timerID) {
    if (timerID == DIALOGUE_TIMER_ID) {
        dialogue_next(hwnd);
    } else if (timerID == DIALOGUE_ANIMATION_TIMER_ID) {
        if (!g_animationActive) return;
        
        DWORD elapsed = GetTickCount() - g_talkStartTime;
        
        if (elapsed >= (DWORD)g_talkDuration) {
            g_animationActive = FALSE;
            KillTimer(hwnd, DIALOGUE_ANIMATION_TIMER_ID);

            renderer_redraw();
            return;
        }

        g_animationFrame = !g_animationFrame;

        renderer_redraw();

        SetTimer(hwnd, DIALOGUE_ANIMATION_TIMER_ID, get_random_talk_delay(), NULL);
    }
}

int dialogue_is_visible(void) {
    return g_visible;
}

void dialogue_get_size(HDC hdc, int* width, int* height) {
    if (!g_visible || !g_text) {
        *width = 0;
        *height = 0;
        return;
    }

    RECT textRect = {
        0,
        0,
        BUBBLE_MAX_TEXT_WIDTH,
        0
    };

    DrawTextA(
        hdc,
        g_text,
        -1,
        &textRect,
        DT_CALCRECT | DT_WORDBREAK
    );

    *width = (textRect.right - textRect.left) + BUBBLE_PADDING_X * 2;
    *height = (textRect.bottom - textRect.top) + BUBBLE_PADDING_Y * 2;
}

// Draw the bubble. Its alpha is handled by the renderer.
void dialogue_draw(HDC hdc, int x, int y) {
    if (!g_visible || !g_text) return;

    int width, height;
    dialogue_get_size(hdc, &width, &height);

    HBRUSH brush = CreateSolidBrush(RGB(255, 255, 255));
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(30, 30, 30));

    HGDIOBJ oldBrush = SelectObject(hdc, brush);
    HGDIOBJ oldPen = SelectObject(hdc, pen);

    RoundRect(
        hdc,
        x, y,
        x + width, y + height,
        BUBBLE_CORNER_RADIUS,
        BUBBLE_CORNER_RADIUS
    );

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(brush);
    DeleteObject(pen);

    RECT textRect = {
        x + BUBBLE_PADDING_X,
        y + BUBBLE_PADDING_Y,
        x + width - BUBBLE_PADDING_X,
        y + height - BUBBLE_PADDING_Y
    };

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(25, 25, 25));

    DrawTextA(
        hdc,
        g_text,
        -1,
        &textRect,
        DT_WORDBREAK | DT_LEFT | DT_TOP | DT_NOPREFIX
    );
}