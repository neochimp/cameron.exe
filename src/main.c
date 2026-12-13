#include <windows.h>
#define STB_IMAGE_IMPLEMENTATION
#include "../external/stb_image.h"

static HWND g_hwnd;
static HDC g_memdc;
static int g_w, g_h; 

static void load_sprite(const char* path) {
    int n;
    unsigned char* px = stbi_load(path, &g_w, &g_h, &n, 4); //rgba
    if(!px) {
        MessageBoxA(NULL, stbi_failure_reason(), "cameron.exe: load failed", MB_OK);
        ExitProcess(1);
    }
    BITMAPINFO bi = {0};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = g_w;
    bi.bmiHeader.biHeight = -g_h; //top down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    void* bits;
    HDC screen = GetDC(NULL);
    HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    g_memdc = CreateCompatibleDC(screen);
    SelectObject(g_memdc, bmp);
    ReleaseDC(NULL, screen);

    // rgba -> premultiplied bgra (required by UpdateLayeredWindow)
    unsigned char* dst = bits;
    for (int i = 0; i < g_w * g_h; i++) {
        unsigned char r = px[i*4], g = px[i*4+1], b = px[i*4+2], a = px[i*4+3];
        dst[i*4+0] = b * a / 255;
        dst[i*4+1] = g * a / 255;
        dst[i*4+2] = r * a / 255;
        dst[i*4+3] = a;
    }
    char msg[128];
    //wsprintfA(msg, "loaded: %d x %d, bits=%p", g_w, g_h, bits);
    //MessageBoxA(NULL, msg, "debug", MB_OK);
    stbi_image_free(px);
}

static void draw_at(int x, int y){
    POINT pos = { x, y };
    SIZE size = { g_w, g_h };
    POINT src = { 0, 0 };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    BOOL ok = UpdateLayeredWindow(g_hwnd, NULL, &pos, &size, g_memdc, &src, 0, &bf, ULW_ALPHA);
    if (!ok) {
        char m[64];
        wsprintfA(m, "UpdateLayeredWindow failed: %lu", GetLastError());
        MessageBoxA(NULL, m, "debug", MB_OK);
    }
}

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_LBUTTONDOWN: /*clicked the sprite: implement behavior here*/PostQuitMessage(0); return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cmd, int show) {
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "cameron.exe";
    RegisterClass(&wc);

    g_hwnd = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        "cameron.exe", "", WS_POPUP, 0, 0, 1, 1, NULL, NULL, hi, NULL);

    load_sprite("assets/camtest.png");

    RECT wa; SystemParametersInfo(SPI_GETWORKAREA, 0, &wa, 0); //excludes taskbar
    draw_at(wa.right - g_w, wa.bottom - g_h);
    //draw_at(200, 200);
    ShowWindow(g_hwnd, SW_SHOWNA);
    //MessageBoxA(NULL, "cameron.exe started", "debug", MB_OK);
    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}