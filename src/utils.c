#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>

int is_ascii_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;

    unsigned char buf[BUFFER_SIZE];
    size_t n;

    /* Her tampon dolumlugunda tum baytlari kontrol et */
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        size_t i;
        for (i = 0; i < n; i++) {
            if (buf[i] > 127) {
                fclose(fp);
                return 0;
            }
        }
    }

    fclose(fp);
    return 1;
}

long get_file_size(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return -1L;
    return (long)st.st_size;
}

void get_permissions_str(const char *path, char *out) {
    struct stat st;
    if (stat(path, &st) != 0) {
        /* stat basarisiz olursa guvenli varsayilan */
        strcpy(out, "644");
        return;
    }
    /* st_mode & 0777: sahip/grup/diger rwx bitleri */
    sprintf(out, "%o", (unsigned int)(st.st_mode & 0777));
}

mode_t parse_permissions(const char *str) {
    return (mode_t)strtol(str, NULL, 8);
}

int ensure_directory(const char *path) {
    char tmp[4096];
    size_t len = strlen(path);
    if (len == 0 || len >= sizeof(tmp)) return -1;
    memcpy(tmp, path, len + 1);

    /* Son '/' varsa kaldir */
    if (tmp[len - 1] == '/') tmp[--len] = '\0';

    /* Her seviyeyi sirayla olustur: "a" -> "a/b" -> "a/b/c" */
    size_t i;
    for (i = 1; i <= len; i++) {
        if (tmp[i] == '/' || tmp[i] == '\0') {
            char saved = tmp[i];
            tmp[i] = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
            if (saved == '\0') break;
            tmp[i] = saved;
        }
    }

    /* Sonucu dogrula: var ve dizin olmali */
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) ? 0 : -1;
}

const char *get_basename(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}
