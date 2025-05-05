#include "struct.h"
#define STB_IMAGE_IMPLEMENTATION
#include "Lib/stb_image.h"

BMPImage* readImage(const char *filename) {
        int width, height, channels;
        unsigned char *data = stbi_load(filename, &width, &height, &channels, 3);
        if (!data) {
            fprintf(stderr, "Failed to load image %s: %s\n", filename, stbi_failure_reason());
            return NULL;
        }
        BMPImage *img = malloc(sizeof(BMPImage));
        img->width = width;
        img->height = height;
        img->fileHeader = (BITMAPFILEHEADER){0x4D42, 0, 0, 0, 54};;
        img->infoHeader = (BITMAPINFOHEADER){40, width, height, 1, 24, 0, 0, 0, 0, 0, 0};;
        img->pixels = malloc(height * sizeof(Pixel*));
        for (int i = 0; i < height; i++)
            img->pixels[i] = malloc(width * sizeof(Pixel));
        for (int y = 0; y < height; y++) {
            unsigned char *row = data + y * width * 3;
            for (int x = 0; x < width; x++) {
                img->pixels[y][x].red   = row[x*3 + 0];
                img->pixels[y][x].green = row[x*3 + 1];
                img->pixels[y][x].blue  = row[x*3 + 2];
            }
        }
        stbi_image_free(data);
        return img;
}

int saveBMP(const char *filename, BMPImage *img) {
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        printf("Error opening output file %s\n", filename);
        return 1;
    }
    int rowSize = (img->width * 3 + 3) & ~3;
    int padding = rowSize - (img->width * 3);
    img->infoHeader.biSizeImage = rowSize * img->height;
    img->fileHeader.bfSize = img->fileHeader.bfOffBits + img->infoHeader.biSizeImage;
    if (fwrite(&img->fileHeader, sizeof(BITMAPFILEHEADER), 1, fp) != 1 ||
        fwrite(&img->infoHeader, sizeof(BITMAPINFOHEADER), 1, fp) != 1) {
        printf("Error writing headers.\n");
        fclose(fp);
        return 1;
    }
    unsigned char pad[3] = {0, 0, 0};
    for (int i = 0; i < img->height; i++) {
        int row = (img->infoHeader.biHeight > 0) ? (img->height - 1 - i) : i;
        for (int j = 0; j < img->width; j++) {
            if (fwrite(&img->pixels[row][j], sizeof(Pixel), 1, fp) != 1) {
                printf("Error writing pixel data.\n");
                fclose(fp);
                return 1;
            }
        }
        if (fwrite(pad, 1, padding, fp) != (size_t)padding) {
            printf("Error writing padding.\n");
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

void freeBMPImage(BMPImage *img) {
    if (!img) return;
    for (int i = 0; i < img->height; i++) {
        free(img->pixels[i]);
    }
    free(img->pixels);
    free(img);
}
