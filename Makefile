LIBS:= -lfftw3f -lm -lraw

fft_bmp: main.o FFT.o bmp.o scan.o XMP_tools.o
	gcc -o $@ $^ $(LIBS)

%.o:%.c
	gcc -c -o $@ $<