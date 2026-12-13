#include <windows.h>
#include "sprite.h"
#include "renderer.h"

static HDC g_memdc = NULL;
static HBITMAP g_bitmap = NULL;
static HGDIOBJ g_old_bitmap = NULL;
static unsigned char* g_bitmap_bits = NULL;

static int g_w = 0;
static int g_h = 0;

//create or recreate the drawing surface
static int renderer_create_surface(int width, int height) {
    //remove previous bitmap if one exists
    if (g_bitmap) {
        SelectObject(g_memdc, g_old_bitmap);
        DeleteObject(g_bitmap);

        g_bitmap = NULL;
        g_old_bitmap = NULL;
        g_bitmap_bits = NULL;
    }

    BITMAPINFO bi = {0};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height; //top down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    HDC screen = GetDC(NULL);

    if (!screen) {
        return 0;
    }

    //create memory device context if needed
    if (!g_memdc) {
        g_memdc = CreateCompatibleDC(screen);
    }

    if(!g_memdc) {
        ReleaseDC(NULL, screen);
        return 0;
    }

    //create bitmap with directly accessible pixel memory
    g_bitmap = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, (void**)&g_bitmap_bits, NULL, 0);

    ReleaseDC(NULL, screen);

    if (!g_bitmap || !g_bitmap_bits) {
        return 0;
    }

    //attach bitmap to memory DC
    g_old_bitmap = SelectObject(g_memdc, g_bitmap);

    if (!g_old_bitmap || g_old_bitmap == HGDI_ERROR) {
        DeleteObject(g_bitmap);
        g_bitmap = NULL;
        g_old_bitmap = NULL;
        g_bitmap_bits = NULL;
        return 0;
    }

    g_w = width;
    g_h = height;
    
    return 1;
}

//initialize renderer
int renderer_init(void) {
    g_memdc = CreateCompatibleDC(NULL);
    return g_memdc != NULL;
}

//draw sprite at a given screen position
int renderer_draw(HWND hwnd, const Sprite* sprite, int x, int y) {
    if (!hwnd || !sprite || !sprite->pixels) {
        return 0;
    }
    if (sprite->width <= 0 || sprite->height <= 0) {
        return 0;
    }

    //create surface if dimensions changed
    if (!g_bitmap || g_w != sprite->width || g_h != sprite->height) {
        if (!renderer_create_surface(sprite->width, sprite->height)) {
            return 0;
        }
    }

    // rgba -> premultiplied bgra (required by UpdateLayeredWindow)
    unsigned char* src = sprite->pixels;
    unsigned char* dst = g_bitmap_bits;
    int pixel_count = g_w * g_h;
    for (int i = 0; i < pixel_count; i++) {
        unsigned char r = src[i*4], g = src[i*4+1], b = src[i*4+2], a = src[i*4+3];
        dst[i*4+0] = b * a / 255;
        dst[i*4+1] = g * a / 255;
        dst[i*4+2] = r * a / 255;
        dst[i*4+3] = a;
    }

    //position and dimensions
    POINT pos = { x, y };
    SIZE size = { g_w, g_h };
    POINT src_pos = { 0, 0 };

    //configure alpha blending
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    return UpdateLayeredWindow(hwnd, NULL, &pos, &size, g_memdc, &src_pos, 0, &blend, ULW_ALPHA);

}

//release renderer resources
void renderer_destroy(void) {
    if (g_bitmap) {
        SelectObject(g_memdc, g_old_bitmap);
        DeleteObject(g_bitmap);

        g_bitmap = NULL;
        g_old_bitmap = NULL;
        g_bitmap_bits = NULL;
    }

    if (g_memdc) {
        DeleteDC(g_memdc);
        g_memdc = NULL;
    }

    g_w = 0;
    g_h = 0;
}