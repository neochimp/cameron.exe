#include <windows.h>
#include "window.h"
#include "animation.h"
#include "actions.h"
#include "dialogue.h"

#define WINDOW_CLASS_NAME "cameron.exe"

//private window state
static HWND g_hwnd = NULL;
static HINSTANCE g_instance = NULL;
static int g_width = 0;
static int g_height = 0;
void window_get_position(int* x, int* y) {
    //get usable desktop area (exclude taskbar)
    RECT wa; 
    if (!SystemParametersInfo(SPI_GETWORKAREA, 0, &wa, 0)) {
        *x = 0;
        *y = 0;
        return;
    }

    *x = wa.right - g_width;
    *y = wa.bottom - g_height;
}

//called by Windows every time the window receives a message.
static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_LBUTTONDOWN: 
            // left mouse button pressed
            // implement click behavior here 
                action_gift_box(hwnd, NO_CALLBACK_PARAMETER);
            return 0;
        case WM_RBUTTONDOWN:
                action_close_app(hwnd, NO_CALLBACK_PARAMETER);
            return 0;
        case WM_TIMER:
            if (wParam == ANIMATION_TIMER_ID) {
                animation_update(hwnd);
            } else if (wParam == ACTION_TIMER_ID) {
                action_handle_timer(hwnd);
            } else if (wParam == DIALOGUE_TIMER_ID || wParam == DIALOGUE_ANIMATION_TIMER_ID) {
                dialogue_handle_timer(hwnd, wParam);
            }
            return 0;
        case WM_DESTROY: 
            KillTimer(hwnd, ANIMATION_TIMER_ID);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProc(hwnd, message, wParam, lParam);
    }   
}

int window_init(HINSTANCE instance, int width, int height) {
    g_instance = instance;

    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = WINDOW_CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    if (!RegisterClassEx(&wc)) {
        return 0;
    }
    
    g_width = width;
    g_height = height;

    int x, y;
    window_get_position(&x, &y);

    g_hwnd = CreateWindowEx(
        WS_EX_LAYERED |     //supports per-pixel transparency
        WS_EX_TOPMOST |     //stays above other windows
        WS_EX_TOOLWINDOW |  //hidden from taskbar
        WS_EX_NOACTIVATE,   //doesnt steal kb focus

        WINDOW_CLASS_NAME,
        "cameron.exe", 
        WS_POPUP,           //borderless window
        x, y,               //init position
        width, height,      //window dimensions
        NULL,               //no parent window
        NULL,               //no menu
        g_instance, 
        NULL
    );
    
    HWND taskbar = FindWindowA("Shell_TrayWnd", NULL);
    if (taskbar) {
        SetWindowPos(
            g_hwnd,
            taskbar,
            0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE
        );
    }

    return g_hwnd != NULL;
}

//return the window handle to other modules
HWND window_get_handle(void) {
    return g_hwnd;
}

//display the window without activating it.
void window_show(void) {
    if (g_hwnd) {
        ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    }
}

//destroy the window
void window_destroy(void) {
    if (g_hwnd) {
        DestroyWindow(g_hwnd);
        g_hwnd = NULL;
    }

    UnregisterClass(WINDOW_CLASS_NAME, g_instance);
}