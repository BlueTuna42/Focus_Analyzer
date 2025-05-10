#ifndef FFT_H 
#define FFT_H

#include "struct.h"
#include "bmp.h"

void cleanup_plans();

void fftw_init(int nthreads);

complexRGB* RGBforwardFFT(RGBImage *img);

complexRGB* RGBFFTshift(complexRGB *data, int width, int height);

complexRGB* RGBinverseFFT (complexRGB *fft, int width, int height);

int RGBsaveFFTbmp(complexRGB *fft, int width, int height, const char* fftDisplayName);

BMPImage* RGBiFFTimage (complexRGB *ifft, int width, int height);

double RGBenergyRatio (complexRGB *fftShifted, int width, int height);

void RGBfree (complexRGB *data);

#endif