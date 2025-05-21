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

#define focusConst 0.12

int checkFocus (const char *inputFilename) {
    RGBImage *image = readImage(inputFilename);

    int width = image->width;
    int height = image->height;
    int total = width * height;

    complexRGB *fft = RGBforwardFFT(image);
    RGBFFTshift(fft, width, height);
   

    double ER = RGBenergyRatio(fft, width, height);
//    writeJpg(fft, width, height, "fft.jpg", 50);
//    printf("ER: %f\n", ER);

    freeRGBImage(image);
    RGBfree(fft);

    if (ER < focusConst) {
        writeXmpRating(inputFilename, 1);
        return 0;
    } else {
        writeXmpRating(inputFilename, 5);
        return 1;
    }
}

char* concat(const char *s1, const char *s2) {
    char *result = malloc(strlen(s1) + strlen(s2) + 1);
    strcpy(result, s1);
    strcat(result, s2);
    return result;
}


int main(int argc, char* argv[]) {
    char dirpath[PATH_MAX];
    if ( argc > 1) {
		strcpy(dirpath, argv[1]);
	} else {
		printf("Enter directory path: ");
		if (!fgets(dirpath, sizeof(dirpath), stdin)) {
			fprintf(stderr, "Error reading input.\n");
			return 1;
		}

    	dirpath[strcspn(dirpath, "\n")] = '\0';
	}


    dirpath[strcspn(dirpath, "\n")] = '\0';
    size_t nfiles = 0;

    char **image_files = scan_bmp_files(dirpath, &nfiles);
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

