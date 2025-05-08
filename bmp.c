#include "struct.h"
#define STB_IMAGE_IMPLEMENTATION
#include "Lib/stb_image.h"
#include <libraw/libraw.h>


static int isRaw(const char *filename) {
    const char *ext = strrchr(filename, '.');
    if (!ext) return 0;
    return strcasecmp(ext, ".CR2") == 0
        || strcasecmp(ext, ".NEF") == 0
        || strcasecmp(ext, ".ARW") == 0
        || strcasecmp(ext, ".RW2") == 0
        || strcasecmp(ext, ".RAF") == 0
        || strcasecmp(ext, ".DNG") == 0;
}

static BMPImage* readCompresed(const char *filename) {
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

static BMPImage* readRaw(const char *filename) {
    libraw_data_t *lr = libraw_init(0);
    if (!lr) {
        fprintf(stderr, "libraw_init() failed\n");
        return NULL;
    }

    if (libraw_open_file(lr, filename) != LIBRAW_SUCCESS) {
        fprintf(stderr, "libraw_open_file(%s) failed\n", filename);
        libraw_close(lr);
        return NULL;
    }
    if (libraw_unpack(lr) != LIBRAW_SUCCESS) {
        fprintf(stderr, "libraw_unpack() failed\n");
        libraw_close(lr);
        return NULL;
    }
    if (libraw_dcraw_process(lr) != LIBRAW_SUCCESS) {
        fprintf(stderr, "libraw_dcraw_process() failed\n");
        libraw_close(lr);
        return NULL;
    }

    int errc = 0;
    libraw_processed_image_t *img = libraw_dcraw_make_mem_image(lr, &errc); 
    if (!img || errc != LIBRAW_SUCCESS) {
        fprintf(stderr, "libraw_dcraw_make_mem_image() error %d\n", errc);
        libraw_close(lr);
        return NULL;
    }

    BMPImage *bmp = malloc(sizeof(BMPImage));
    bmp->width  = img->width;
    bmp->height = img->height;
    bmp->pixels = malloc(bmp->height * sizeof(Pixel*));
    for (int y = 0; y < bmp->height; y++) {
        bmp->pixels[y] = malloc(bmp->width * sizeof(Pixel));
    }

    int colors = img->colors;
    unsigned char *data = img->data;
    for (int y = 0; y < bmp->height; y++) {
        for (int x = 0; x < bmp->width; x++) {
            int idx = (y * bmp->width + x) * colors;
            bmp->pixels[y][x].red   = data[idx + 0];
            bmp->pixels[y][x].green = data[idx + 1];
            bmp->pixels[y][x].blue  = data[idx + 2];
        }
    }

    libraw_dcraw_clear_mem(img);
    libraw_close(lr);
    return bmp;
}

BMPImage* readImage(const char *filename) {
    if (isRaw(filename)) {
        return readRaw(filename);
    } else {
        return readCompresed(filename);
    }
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
