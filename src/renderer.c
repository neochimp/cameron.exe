#include <windows.h>
#include "renderer.h"
#include "dialogue.h"

#define BUBBLE_GAP 12

static HDC g_memdc = NULL;
static HBITMAP g_bitmap = NULL;
static HGDIOBJ g_old_bitmap = NULL;
static unsigned char* g_bitmap_bits = NULL;

static HWND g_lastHwnd = NULL;
static const Sprite* g_lastSprite = NULL;
static int g_lastX = 0;
static int g_lastY = 0;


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

    const Sprite* renderSprite = dialogue_get_current_frame();
    if (!renderSprite) {
        renderSprite = sprite;
    }

    //calculate scaled dimensions
    float scaleX = sprite->scale_x;
    float scaleY = sprite->scale_y;
    
    if (scaleX <= 0.0f || scaleY <= 0.0f) {
        return 0;
    }

    int drawWidth = (int)(sprite->width * scaleX);
    int drawHeight = (int)(sprite->height * scaleY);

    if (drawWidth <= 0 || drawHeight <= 0) return 0;

    //measure bubble before creating surface
    int bubbleWidth = 0;
    int bubbleHeight = 0;
    
    dialogue_get_size(g_memdc, &bubbleWidth, &bubbleHeight);

    int gap = bubbleWidth > 0 ? BUBBLE_GAP : 0;

    //combined surface dimensions
    int surfaceWidth = drawWidth + bubbleWidth + gap;
    int surfaceHeight = drawHeight;

    if (bubbleHeight > surfaceHeight) {
        surfaceHeight = bubbleHeight;
    }

    //recreate the DIB if its dimensions changed.
    if (!g_bitmap || g_w != surfaceWidth || g_h != surfaceHeight) {
        if (!renderer_create_surface(surfaceWidth, surfaceHeight)) {
            return 0;
        }
    }

    //clear the entire surface including alpha channel
    ZeroMemory(g_bitmap_bits, g_w * g_h * 4);
    //position bubble at the top center.
    int bubbleX = 0;
    int bubbleY = (surfaceHeight - bubbleHeight) / 2 - 40;

    //draw bubble using GDi.
    if (dialogue_is_visible()) {
        dialogue_draw(g_memdc, bubbleX, bubbleY);

        //GDI doesn't reliably set alpha in a 32bit DIB.
        //create a region matching the rounded bubble.
        HRGN bubbleRegion = CreateRoundRectRgn(
            bubbleX,
            bubbleY,
            bubbleX + bubbleWidth + 1,
            bubbleY + bubbleHeight + 1,
            32,
            32
        );

        if (bubbleRegion) {
            for (int py = bubbleY; py < bubbleY + bubbleHeight; py++) {
                for (int px = bubbleX; px < bubbleX + bubbleWidth; px++) {
                    if (PtInRegion(bubbleRegion, px, py)) {
                        int index = (py * surfaceWidth + px) * 4;
                        g_bitmap_bits[index + 3] = 255;
                    }
                }
            }
            DeleteObject(bubbleRegion);
        }
    }

    //position sprite to the right of bubble
    int spriteX = bubbleWidth + gap;
    int spriteY = (surfaceHeight - drawHeight) / 2;

    int screenX = x - (drawWidth - renderSprite->width) / 2;
    int screenY = y + renderSprite->height - drawHeight;

    //scale source pixels into destination bitmap
    for (int dy = 0; dy < drawHeight; dy++) {
        int sy = dy * renderSprite->height / drawHeight;

        for (int dx = 0; dx < drawWidth; dx++) {
            int sx = dx * renderSprite->width / drawWidth;

            int srcIndex = (sy * renderSprite->width + sx) * 4;

            int dstX = spriteX + dx;
            int dstY = spriteY + dy;
            int dstIndex = (dstY * surfaceWidth + dstX) * 4;

            unsigned char r = renderSprite->pixels[srcIndex];
            unsigned char g = renderSprite->pixels[srcIndex + 1];
            unsigned char b = renderSprite->pixels[srcIndex + 2];
            unsigned char a = renderSprite->pixels[srcIndex + 3];

            // Premultiply source RGB.
            unsigned int srcB = b * a / 255;
            unsigned int srcG = g * a / 255;
            unsigned int srcR = r * a / 255;
            
            unsigned int inverseAlpha = 255 - a;

            //composite source over destination
            g_bitmap_bits[dstIndex] = 
                (unsigned char)(srcB + g_bitmap_bits[dstIndex] * inverseAlpha / 255);

            g_bitmap_bits[dstIndex + 1] = 
                (unsigned char)(srcG + g_bitmap_bits[dstIndex + 1] * inverseAlpha / 255);

            g_bitmap_bits[dstIndex + 2] = 
                (unsigned char)(srcR + g_bitmap_bits[dstIndex + 2] * inverseAlpha / 255);

            g_bitmap_bits[dstIndex + 3] = 
                (unsigned char)(a + g_bitmap_bits[dstIndex + 3] * inverseAlpha / 255);
        }
    }


    //anchor sprite at bottom-center
    POINT pos = {
        screenX - spriteX,
        screenY - spriteY
    };

    SIZE size = { surfaceWidth, surfaceHeight };
    POINT src_pos = { 0, 0 };

    BLENDFUNCTION blend = {
        AC_SRC_OVER, 0, 255, AC_SRC_ALPHA
    };

    g_lastHwnd = hwnd;
    g_lastSprite = sprite;
    g_lastX = x;
    g_lastY = y;

    return UpdateLayeredWindow(
        hwnd, NULL, &pos, &size,
        g_memdc, &src_pos, 0, &blend, ULW_ALPHA
    );

}

void renderer_redraw(void) {
    if (!g_lastHwnd || !g_lastSprite) return;
    renderer_draw(
        g_lastHwnd,
        g_lastSprite,
        g_lastX,
        g_lastY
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