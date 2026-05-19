#ifndef UTILS_H
#define UTILS_H

#include <sys/types.h>

/* Proje geneli sabitler */
#define MAX_FILES       32
#define MAX_TOTAL_SIZE  (200L * 1024 * 1024)   /* 200 MB */
#define HEADER_SIZE     10
#define BUFFER_SIZE     65536                   /* 64 KB I/O tamponu */
#define DEFAULT_ARCHIVE "a.sau"

/* Dosyanin tamamen ASCII (0-127) oldugunu kontrol eder.
   Donus: 1 = ASCII, 0 = degil veya acilamadi. */
int is_ascii_file(const char *path);

/* Dosya boyutunu bayt cinsinden doner. Hata durumunda -1. */
long get_file_size(const char *path);

/* Dosya izinlerini 3 haneli octal string olarak yazar (ornek: "644", "755").
   out en az 4 bayt olmali. */
void get_permissions_str(const char *path, char *out);

/* "644" gibi octal izin stringini mode_t degerine cevirir. */
mode_t parse_permissions(const char *str);

/* Dizin yoksa 0755 izniyle olusturur; zaten mevcutsa hata vermez.
   Donus: 0 = basari, -1 = hata. */
int ensure_directory(const char *path);

/* Yoldaki son '/' sonrasini doner. Slash yoksa pathın kendisini doner.
   Tahsis yapmaz; dizge sahipligi kallerda kalir. */
const char *get_basename(const char *path);

#endif /* UTILS_H */
