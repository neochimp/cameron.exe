#include <windows.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

static HWND g_hwnd;
static HDC g_memdc;
static int g_w, g_h; 

