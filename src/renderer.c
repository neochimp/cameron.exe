#include <windows.h>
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

    //calculate scaled dimensions
    float scaleX = sprite->scale_x;
    float scaleY = sprite->scale_y;
    
    if (scaleX <= 0.0f || scaleY <= 0.0f) {
        return 0;
    }

    int drawWidth = (int)(sprite->width * scaleX);
    int drawHeight = (int)(sprite->height * scaleY);


    //create surface if dimensions changed
    if (!g_bitmap || g_w != drawWidth || g_h != drawHeight) {
        if (!renderer_create_surface(drawWidth, drawHeight)) {
            return 0;
        }
    }

    //scale source pixels into destination bitmap
    for (int dy = 0; dy < drawHeight; dy++) {
        int sy = dy * sprite->height / drawHeight;

        for (int dx = 0; dx < drawWidth; dx++) {
            int sx = dx * sprite->width / drawWidth;

            int srcIndex = (sy * sprite->width + sx) * 4;
            int dstIndex = (dy * drawWidth + dx) * 4;

            unsigned char r = sprite->pixels[srcIndex];
            unsigned char g = sprite->pixels[srcIndex + 1];
            unsigned char b = sprite->pixels[srcIndex + 2];
            unsigned char a = sprite->pixels[srcIndex + 3];

            // Premultiplied BGRA
            g_bitmap_bits[dstIndex]     = b * a / 255;
            g_bitmap_bits[dstIndex + 1] = g * a / 255;
            g_bitmap_bits[dstIndex + 2] = r * a / 255;
            g_bitmap_bits[dstIndex + 3] = a;
        }
    }


    //anchor sprite at bottom-center
    POINT pos = {
        x - (drawWidth - sprite->width) / 2,
        y + sprite->height - drawHeight
    };

    SIZE size = { drawWidth, drawHeight };
    POINT src_pos = { 0, 0 };

    BLENDFUNCTION blend = {
        AC_SRC_OVER, 0, 255, AC_SRC_ALPHA
    };

    return UpdateLayeredWindow(
        hwnd, NULL, &pos, &size,
        g_memdc, &src_pos, 0, &blend, ULW_ALPHA
    );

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