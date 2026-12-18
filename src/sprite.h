#ifndef SPRITE_H
#define SPRITE_H

typedef struct {
    unsigned char* pixels;
    int width;
    int height;
    int x;
    int y;
    float scale_x;
    float scale_y;
} Sprite;

int sprite_load(Sprite* sprite, const char* path);
void sprite_free(Sprite* sprite);
int sprite_change(Sprite* sprite, const char* path);

#endif