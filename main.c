#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <fftw3.h>
#include <string.h>

#include "struct.h"
#include "FFT.h"
#include "bmp.h"
#include "scan.h"
#include "XMP_tools.h"
#include <time.h>

#define focusConst 1.33

/*int processFFT(const char *inputFilename, const char *fftDisplayFilename, const char *ifftFilename) {
    BMPImage *image = readImage(inputFilename);
    if (!image) {
        printf("Failed to read BMP image.\n");
        return 1;
    }
    printf("Image read: width=%d, height=%d\n", image->width, image->height);
    
    int width = image->width, height = image->height;
    int total = width * height;
    
    complexRGB *fft = RGBforwardFFT(image);
    complexRGB *fftShifted = RGBFFTshift(fft, width, height);
    double ER = RGBenergyRatio(fftShifted, width, height);
    
    RGBsaveFFTbmp(fftShifted, width, height, fftDisplayFilename);
    printf("Energy ratio %f\n", ER);
    
    fft = RGBFFTshift(fftShifted, width, height);
    complexRGB *ifft = RGBinverseFFT(fft, width, height);

    BMPImage *ifftImage = RGBiFFTimage(ifft, width, height);
    if (saveBMP(ifftFilename, ifftImage) != 0) {
        printf("Error saving inverse FFT image.\n");
    } else {
        printf("Inverse FFT image saved to %s\n", ifftFilename);
    }

    freeBMPImage(ifftImage);    
    freeBMPImage(image);
    RGBfree(fft);
    RGBfree(fftShifted);
    RGBfree(ifft);

    return 0;
} */

int checkFocus (const char *inputFilename) {
    clock_t start, end;

    start = clock();
    RGBImage *image = readImage(inputFilename);
    end = clock();
    printf("Image reading elapsed %f s\n", (double)(end - start) / CLOCKS_PER_SEC);

    int width = image->width;
    int height = image->height;
    int total = width * height;

    start = clock();
    complexRGB *fft = RGBforwardFFT(image);
    end = clock();
    printf("FFT elapsed %f s\n", (double)(end - start) / CLOCKS_PER_SEC);

    start = clock();
    complexRGB *fftShifted = RGBFFTshift(fft, width, height);
    end = clock();
    printf("FFT shift elapsed %f s\n", (double)(end - start) / CLOCKS_PER_SEC);

    start = clock();
    double ER = RGBenergyRatio(fftShifted, width, height);
    end = clock();
    printf("ER calculation elapsed %f s\n", (double)(end - start) / CLOCKS_PER_SEC);

 //   printf("ER: %f\n", ER);

    freeRGBImage(image);
    RGBfree(fft);
    RGBfree(fftShifted);

    if (ER < focusConst) {
        start = clock();
        writeXmpRating(inputFilename, 1);
        end = clock();
        printf("XMP writing elapsed %f s\n", (double)(end - start) / CLOCKS_PER_SEC);
        return 0;
    } else {
        start = clock();
        writeXmpRating(inputFilename, 5);
        end = clock();
        printf("XMP writing elapsed %f s\n", (double)(end - start) / CLOCKS_PER_SEC);
        return 1;
    }
}

char* concat(const char *s1, const char *s2) {
    char *result = malloc(strlen(s1) + strlen(s2) + 1); // +1 for the null-terminator
    // in real code you would check for errors in malloc here
    strcpy(result, s1);
    strcat(result, s2);
    return result;
}


int main() {
    clock_t start, end;

    char dirpath[PATH_MAX];
    printf("Enter directory path: ");
    if (!fgets(dirpath, sizeof(dirpath), stdin)) {
        fprintf(stderr, "Error reading input.\n");
        return 1;
    }

    dirpath[strcspn(dirpath, "\n")] = '\0';
    size_t nfiles = 0;

    start = clock();
    char **image_files = scan_bmp_files(dirpath, &nfiles);
    end = clock();
    printf("Directory scan elapsed %f s\n", (double)(end - start) / CLOCKS_PER_SEC);
    printf("Found %zu image file(s):\n", nfiles);

    FILE *outfile;
    outfile = fopen("BlurryList.txt", "w");
    for (size_t i = 0; i < nfiles; i++) {
        if (checkFocus(image_files[i])) {
            printf(concat(image_files[i], " is sharp\n"));
        } else {
            printf(concat(image_files[i], " is blurry\n"));
            fprintf(outfile, concat(image_files[i], "\n"));
        }
        free(image_files[i]);
    }
    free(image_files);
    fclose(outfile);

    cleanup_plans();

    return 0;
}

