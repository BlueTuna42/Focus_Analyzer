#ifndef BMP_H 
#define BMP_H

#include "struct.h"

RGBImage* readImage(const char *filename);

int writeJpg(const complexRGB *img, int width, int height, const char *filename, int quality);

int saveBMP(const char *filename, BMPImage *img);

void freeBMPImage(BMPImage *img);

void freeRGBImage(RGBImage *img);

#endif