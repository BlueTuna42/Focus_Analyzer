#include <dirent.h>
#include <string.h>

#include "struct.h"

char **scan_bmp_files(const char *path, size_t *out_count) {
    DIR *dir = opendir(path);
    if (!dir) {
        perror("opendir");
        return NULL;
    }

    size_t capacity = 16;
    size_t count = 0;
    char **names = malloc(capacity * sizeof(char*));
    if (!names) {
        perror("malloc");
        closedir(dir);
        return NULL;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.' &&
           (entry->d_name[1] == '\0' ||
            (entry->d_name[1] == '.' && entry->d_name[2] == '\0')))
            continue;

        char *ext = strrchr(entry->d_name, '.');
        if (ext && strcasecmp(ext, ".bmp") == 0) {
            if (count == capacity) {
                capacity *= 2;
                char **tmp = realloc(names, capacity * sizeof(char*));
                if (!tmp) {
                    perror("realloc");
                    break;
                }
                names = tmp;
            }

            names[count] = strdup(entry->d_name);
            if (!names[count]) {
                perror("strdup");
                break;
            }
            count++;
        }
    }

    closedir(dir);
    *out_count = count;
    return names;
}

