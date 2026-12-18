#include <windows.h>
#include <stdio.h>
#include "window.h"
#include "renderer.h"
#include "animation.h"
#include "actions.h"
#include "dialogue.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR cmd, int show) {
    //allowing printf for debugging
    // AllocConsole();

    // FILE* console;
    // freopen_s(&console, "CONOUT$", "w", stdout);
    // freopen_s(&console, "CONOUT$", "w", stderr);

    Sprite cameron = {0};
    if (!sprite_load(&cameron, "assets/items/gift_closed.png")) {
        MessageBoxA(NULL, "camerontest.png not found", "debug", MB_OK);
        return 1;
    }

    if (!window_init(instance, cameron.width, cameron.height)) {
        sprite_free(&cameron);
        return 1;
    }

    if (!renderer_init()) {
        window_destroy();
        sprite_free(&cameron);
        return 1;
    }

    HWND hwnd = window_get_handle();

    window_show();
    animation_init(&cameron);
    action_enter(hwnd, NO_CALLBACK_PARAMETER);

    dialogue_init(hwnd);
    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    renderer_destroy();
    window_destroy();
    sprite_free(&cameron);

    return 0;
}