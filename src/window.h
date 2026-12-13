#ifndef WINDOW_H
#define WINDOW_H

int window_init(HINSTANCE instance, int width, int height);
HWND window_get_handle(void);
void window_get_position(int* x, int* y);
void window_show(void);
void window_destroy(void);

#endif