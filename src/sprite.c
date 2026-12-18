#include "sprite.h"

#define STB_IMAGE_IMPLEMENTATION
#include "../external/stb_image.h"

int sprite_load(Sprite* sprite, const char* path) {
    int channels; 
    sprite->pixels = stbi_load(path, &sprite->width, &sprite->height, &channels, 4);
    if(!sprite->pixels) {
        return 0;
    }
    sprite->scale_x = 1.0f;
    sprite->scale_y = 1.0f;
    return 1;
}

void sprite_free(Sprite* sprite) {
    if (sprite->pixels) {
        stbi_image_free(sprite->pixels);
        sprite->pixels = NULL;
    }

    sprite->width = 0;
    sprite->height = 0;
}

int sprite_change(Sprite* sprite, const char* path) {
    int width, height, channels;
    unsigned char* newPixels = stbi_load(path, &width, &height, &channels, 4);
    if(!newPixels) {
        return 0;
    }

    //only replace old image after new one loads successfully
    if (sprite->pixels) {
        stbi_image_free(sprite->pixels);
    }

    sprite->pixels = newPixels;
    sprite->width - width;
    sprite->height = height;

}


