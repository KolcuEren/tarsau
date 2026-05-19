#include "archive.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* argv[1] == "-b" oldugu bilinir; bu fonksiyon geri kalani ayristirir.
   Beklenen: tarsau -b dosya1 [dosya2 ...] [-o arsiv.sau] */
int run_archive(int argc, char *argv[]) {
    const char *files[MAX_FILES];
    int file_count = 0;
    const char *output = DEFAULT_ARCHIVE;

    /* --- Arguman ayristirma --- */
    int i;
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "-o seceneginden sonra arsiv adi belirtilmedi!\n");
                return 1;
            }
            output = argv[++i];
        } else {
            if (file_count >= MAX_FILES) {
                fprintf(stderr, "En fazla %d dosya arsivlenebilir!\n", MAX_FILES);
                return 1;
            }
            files[file_count++] = argv[i];
        }
    }

    if (file_count == 0) {
        fprintf(stderr, "Arsivlenecek dosya belirtilmedi!\n");
        return 1;
    }

    /* --- Dogrulama --- */
    long total_size = 0;
    for (i = 0; i < file_count; i++) {
        /* Dosya erisilebilir mi? */
        long sz = get_file_size(files[i]);
        if (sz < 0) {
            fprintf(stderr, "%s giriş dosyasının formatı uyumsuzdur!\n", files[i]);
            return 1;
        }

        /* ASCII kontrolu */
        if (!is_ascii_file(files[i])) {
            fprintf(stderr, "%s giriş dosyasının formatı uyumsuzdur!\n", files[i]);
            return 1;
        }

        total_size += sz;
        if (total_size > MAX_TOTAL_SIZE) {
            fprintf(stderr, "Toplam dosya boyutu 200 MB sinirini asiyor!\n");
            return 1;
        }
    }

    /* --- Organizasyon bolumunu string olarak olustur --- */
    /* Her kayit: |dosyaadi,izin,boyut|  Maksimum alan hesabi:
       Dosya adi: 255, izin: 4, boyut: 20, ayiraclar: 3  => ~285 bayt/kayit
       MAX_FILES * 285 + 1 (null) = yeterli */
    int org_bufsize = MAX_FILES * 300 + 1;
    char *org = (char *)malloc((size_t)org_bufsize);
    if (!org) {
        fprintf(stderr, "Bellek tahsis hatasi!\n");
        return 1;
    }
    org[0] = '\0';

    for (i = 0; i < file_count; i++) {
        char perm[8];
        long sz = get_file_size(files[i]);
        const char *base = get_basename(files[i]);
        get_permissions_str(files[i], perm);

        /* "|basename,izin,boyut" parcasini ekle */
        char entry[300];
        snprintf(entry, sizeof(entry), "|%s,%s,%ld", base, perm, sz);
        strncat(org, entry, (size_t)(org_bufsize - (int)strlen(org) - 1));
    }
    /* Son | kapama */
    strncat(org, "|", (size_t)(org_bufsize - (int)strlen(org) - 1));

    long org_len = (long)strlen(org);

    /* --- Arsiv dosyasini yaz --- */
    FILE *out_fp = fopen(output, "wb");
    if (!out_fp) {
        fprintf(stderr, "Arsiv dosyasi acilamadi: %s\n", output);
        free(org);
        return 1;
    }

    /* İlk 10 bayt: organizasyon bolumunun uzunlugu.
       Buffer 20 bayt tutulur; snprintf truncation uyarisini onlemek icin. */
    char header[20];
    snprintf(header, sizeof(header), "%010ld", org_len);
    if (fwrite(header, 1, HEADER_SIZE, out_fp) != HEADER_SIZE) {
        fprintf(stderr, "Baslik yazma hatasi!\n");
        fclose(out_fp);
        free(org);
        return 1;
    }

    /* Organizasyon bolumu */
    if (fwrite(org, 1, (size_t)org_len, out_fp) != (size_t)org_len) {
        fprintf(stderr, "Organizasyon bolumu yazma hatasi!\n");
        fclose(out_fp);
        free(org);
        return 1;
    }
    free(org);

    /* Veri bolumu: her dosyayi buffer ile kopyala */
    unsigned char buf[BUFFER_SIZE];
    for (i = 0; i < file_count; i++) {
        FILE *in_fp = fopen(files[i], "rb");
        if (!in_fp) {
            fprintf(stderr, "%s giriş dosyasının formatı uyumsuzdur!\n", files[i]);
            fclose(out_fp);
            return 1;
        }

        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), in_fp)) > 0) {
            if (fwrite(buf, 1, n, out_fp) != n) {
                fprintf(stderr, "Veri yazma hatasi!\n");
                fclose(in_fp);
                fclose(out_fp);
                return 1;
            }
        }
        fclose(in_fp);
    }

    fclose(out_fp);
    printf("Dosyalar birleştirildi.\n");
    return 0;
}
