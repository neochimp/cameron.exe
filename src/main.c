#include <windows.h>
#include "window.h"
#include "sprite.h"
#include "renderer.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR cmd, int show) {
    Sprite cameron = {0};
    if (!sprite_load(&cameron, "assets/camtest.png")) {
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
    
    //get bottom right screen coords
    int x, y;
    window_get_position(&x, &y);

    //draw sprite
    renderer_draw(hwnd, &cameron, x, y);

    window_show();
 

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