#include <glob.h>
#include <string.h>

#include "struct.h"

char** scan_bmp_files(const char* path, size_t* count) {
    glob_t g;
    char pattern[PATH_MAX];
    snprintf(pattern, sizeof(pattern), "%s/*.bmp", path);
    glob(pattern, 0, NULL, &g);
    snprintf(pattern, sizeof(pattern), "%s/*.jpg", path);
    glob(pattern, GLOB_APPEND, NULL, &g);
    snprintf(pattern, sizeof(pattern), "%s/*.png", path);
    glob(pattern, GLOB_APPEND, NULL, &g);
    snprintf(pattern, sizeof(pattern), "%s/*.psd", path);
    glob(pattern, GLOB_APPEND, NULL, &g);
    snprintf(pattern, sizeof(pattern), "%s/*.jpeg", path);
    glob(pattern, GLOB_APPEND, NULL, &g);
    snprintf(pattern, sizeof(pattern), "%s/*.ARW", path);
    glob(pattern, GLOB_APPEND, NULL, &g);
    snprintf(pattern, sizeof(pattern), "%s/*.RW2", path);
    glob(pattern, GLOB_APPEND, NULL, &g);
    snprintf(pattern, sizeof(pattern), "%s/*.CR2", path);
    glob(pattern, GLOB_APPEND, NULL, &g);
    
    *count = g.gl_pathc;
    char** names = calloc(g.gl_pathc, sizeof(char*));
    for ( int i = 0; i < g.gl_pathc; i++) names[i] = strdup(g.gl_pathv[i]);
   
    globfree(&g);
    return names;
    
 }

