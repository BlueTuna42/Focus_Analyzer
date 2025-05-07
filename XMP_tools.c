#include "struct.h"

int writeXmpRating(const char *filename, int rating) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd),
        "exiftool -overwrite_original "
        "-XMP-xmp:Rating=%d \"%s\" > /dev/null 2>&1",
        rating, filename);
    return system(cmd);
}
