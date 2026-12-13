#ifndef RENDERER_H
#define RENDERER_H

int renderer_init(void);
int renderer_draw(HWND hwnd, const Sprite* sprite, int x, int y);
void renderer_destroy(void);

#endif