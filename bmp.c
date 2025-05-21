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

static RGBImage* readCompresed(const char *filename) {
        int width, height, channels;
        unsigned char *data = stbi_load(filename, &width, &height, &channels, 3);
        if (!data) {
            fprintf(stderr, "Failed to load image %s: %s\n", filename, stbi_failure_reason());
            return NULL;
        }
        RGBImage *bmp = fftwf_malloc(sizeof(RGBImage));
        bmp->width  = width;
        bmp->height = height;
        int total = width * height;
        bmp->red = fftwf_malloc(total * sizeof(*bmp->red));
        bmp->green = fftwf_malloc(total * sizeof(*bmp->green));
        bmp->blue = fftwf_malloc(total * sizeof(*bmp->blue));
        for (int y = 0; y < height; y++) {
            unsigned char *row = data + y * width * 3;
            for (int x = 0; x < width; x++) {
                int rgbIdx = y * width + x;
                bmp->red[rgbIdx]    = (float)row[x + 0] + 0*I;
                bmp->green[rgbIdx]  = (float)row[x + 1] + 0*I;
                bmp->blue[rgbIdx]   = (float)row[x + 2] + 0*I;
            }
        }
        stbi_image_free(data);
        return bmp;
}

static RGBImage* readRaw(const char *filename) {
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

    RGBImage *bmp = malloc(sizeof(RGBImage));
    bmp->width  = img->width;
    bmp->height = img->height;
    int total = img->width * img->height;
    bmp->red = fftwf_malloc(total * sizeof(*bmp->red));
    bmp->green = fftwf_malloc(total * sizeof(*bmp->green));
    bmp->blue = fftwf_malloc(total * sizeof(*bmp->blue));

    int colors = img->colors;
    unsigned char *data = img->data;
    for (int y = 0; y < bmp->height; y++) {
        for (int x = 0; x < bmp->width; x++) {
            int rgbIdx = y * bmp->width + x;
            int idx = rgbIdx * colors;
            bmp->red[rgbIdx]     = (float)data[idx + 0] + 0*I;
            bmp->green[rgbIdx]   = (float)data[idx + 1] + 0*I;
            bmp->blue[rgbIdx]    = (float)data[idx + 2] + 0*I;
        }
    }

    libraw_dcraw_clear_mem(img);
    libraw_close(lr);
    return bmp;
}

RGBImage* readImage(const char *filename) {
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

void freeRGBImage(RGBImage *img) {
    fftwf_free(img->red);
    fftwf_free(img->green);
    fftwf_free(img->blue);
    free(img);
}