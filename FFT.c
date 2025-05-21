#include "struct.h"
#include "bmp.h"

#define SQthreshold 10
#define LNthreshold 100

typedef struct PlanNode{
    int width;
    int height;
    fftwf_plan plan;
    struct PlanNode *next;
} PlanNode;

static PlanNode *plan_cache = NULL;

static fftwf_plan get_plan(int width, int height, fftwf_complex *in, fftwf_complex *out) {
    for (PlanNode *node = plan_cache; node; node = node->next) {;
        if (node->width == width && node->height == height) {
//            printf("Found paln\n");
            return node->plan;                              
        }
    }

    fftwf_plan plan = fftwf_plan_dft_2d(height, width, in, out, FFTW_FORWARD, FFTW_MEASURE);
//    printf("Created new paln\n");

    PlanNode *new_node = malloc(sizeof(*new_node));
    new_node->width  = width;
    new_node->height = height;
    new_node->plan   = plan;
    new_node->next   = plan_cache;
    plan_cache       = new_node;
    return plan;
}

void cleanup_plans() {
    PlanNode *node = plan_cache;
//    fftwf_export_wisdom_to_filename("wisdom.fftwf");
    while (node) {
        fftwf_destroy_plan(node->plan);                    
        PlanNode *next = node->next;
        free(node);
        node = next;
    }
}

static double energyRatio (fftwf_complex *in, int width, int height) {
	int total = width * height;
	double mag_low = 0;
	double mag_high = 0;
        int nHigh = 0;
        int nLow = 0;
        for (int i = 0; i < height; i++) {
    		for (int j = 0; j < width; j++) {
    			int x = j - width/2;  
    			int y = i - height/2;
    			int k = i * width + j;
    			if ((abs(x) < width/(2*SQthreshold) && abs(y) < height/(2*SQthreshold)) || (abs(x) < width/(LNthreshold) || abs(y) < height/(LNthreshold))) {
    				mag_low += log(1 + cabsf(in[k]));
    				nLow++;
                    in[k] = 0;
    			} else {
    				mag_high += log(1 + cabsf(in[k]));
    				nHigh++;
    			}
    		}
    	}
    	return (mag_high / nHigh) / (mag_low / nLow);
}

static void swap_complex(fftwf_complex *a, fftwf_complex *b) {
    fftwf_complex tmp = *a;
    *a = *b;
    *b = tmp;
}

static void fftShift(fftwf_complex *data, int width, int height) {
    int half_rows = height / 2;
    int half_cols = width / 2;

    for (int i = 0; i < height; i++) {
        int ii = (i + half_rows) % height;
        for (int j = 0; j < width; j++) {
            int jj = (j + half_cols) % width;
            if (i < ii || (i == ii && j < jj)) {
                swap_complex(&data[i * width + j], &data[ii * width + jj]);
            }
        }
    }
}

static fftwf_complex* computeInverseFFTChannel(fftwf_complex *fftData, int width, int height) {
    int total = width * height;
    fftwf_complex *in = fftwf_malloc(sizeof(fftwf_complex) * total);
    fftwf_complex *out = fftwf_malloc(sizeof(fftwf_complex) * total);
    for (int i = 0; i < total; i++) {
        in[i] = fftData[i];
    }
    fftwf_plan plan = fftwf_plan_dft_2d(height, width, in, out, FFTW_BACKWARD, FFTW_ESTIMATE);
    fftwf_execute(plan);
    fftwf_destroy_plan(plan);
    fftwf_free(in);
    for (int i = 0; i < total; i++) {
        out[i] /= total;
    }
    return out;
}

complexRGB* RGBforwardFFT(RGBImage *img) {
    const int total = img->height * img->width;

    complexRGB *fft = fftwf_malloc(sizeof(complexRGB));

    fft->red = fftwf_malloc(sizeof(fftwf_complex) * total);
    fft->green = fftwf_malloc(sizeof(fftwf_complex) * total);
    fft->blue = fftwf_malloc(sizeof(fftwf_complex) * total);

    fftwf_execute_dft(get_plan(img->width, img->height, img->red, fft->red), img->red, fft->red);
    fftwf_execute_dft(get_plan(img->width, img->height, img->green, fft->green), img->green, fft->green);
    fftwf_execute_dft(get_plan(img->width, img->height, img->blue, fft->blue), img->blue, fft->blue);

    return fft;
}

void RGBFFTshift(complexRGB *data, int width, int height) {
    fftShift(data->red, width, height);
    fftShift(data->green, width, height);
    fftShift(data->blue, width, height); 
}

complexRGB* RGBinverseFFT (complexRGB *fft, int width, int height) {
    const int total = width * height;

    complexRGB *out = malloc(sizeof(complexRGB));;
    out->red = fftwf_malloc(sizeof(fftwf_complex) * total);
    out->green = fftwf_malloc(sizeof(fftwf_complex) * total);
    out->blue = fftwf_malloc(sizeof(fftwf_complex) * total);

    out->red = computeInverseFFTChannel(fft->red, width, height);
    out->green = computeInverseFFTChannel(fft->green, width, height);
    out->blue = computeInverseFFTChannel(fft->blue, width, height);

    return out;
}

double RGBenergyRatio (complexRGB *fftShifted, int width, int height) {
    return sqrt(pow(energyRatio(fftShifted->red, width, height), 2) + pow(energyRatio(fftShifted->green, width, height), 2) + pow(energyRatio(fftShifted->blue, width, height), 2));
}

void RGBfree (complexRGB *data) {
    fftwf_free(data->red);
    fftwf_free(data->green);
    fftwf_free(data->blue);
}

