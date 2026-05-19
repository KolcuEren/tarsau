#include <stdio.h>
#include <string.h>

#include "archive.h"
#include "extract.h"

static void print_usage(void) {
    fprintf(stderr, "Kullanim:\n");
    fprintf(stderr, "  tarsau -b dosya1 [dosya2 ...] [-o arsiv.sau]\n");
    fprintf(stderr, "  tarsau -a arsiv.sau [hedef_dizin]\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    if (strcmp(argv[1], "-b") == 0) {
        return run_archive(argc, argv);
    } else if (strcmp(argv[1], "-a") == 0) {
        return run_extract(argc, argv);
    } else {
        print_usage();
        return 1;
    }
}
