/* POSIX.1-2008: strtok_r, chmod */
#define _POSIX_C_SOURCE 200809L

#include "extract.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* Dosya bilgisi: organizasyon bölümünden ayristirilan bir kayit */
typedef struct {
    char name[256];
    char perm_str[8];
    long size;
} FileEntry;

/* Organizasyon stringini ayristirarak entries dizisini doldurur.
   org: "|ad,izin,boyut|ad2,izin2,boyut2|..." seklinde olmali.
   Donus: ayristirilan kayit sayisi, hata: -1. */
static int parse_org(char *org, FileEntry *entries, int max_entries) {
    int count = 0;
    char *token;
    char *saveptr;

    /* Bas ve son | karakterlerini atla */
    if (org[0] == '|') org++;

    token = strtok_r(org, "|", &saveptr);
    while (token != NULL) {
        if (count >= max_entries) return -1;

        /* "ad,izin,boyut" parcala */
        char *comma1 = strchr(token, ',');
        if (!comma1) return -1;
        *comma1 = '\0';

        char *comma2 = strchr(comma1 + 1, ',');
        if (!comma2) return -1;
        *comma2 = '\0';

        strncpy(entries[count].name, token, sizeof(entries[count].name) - 1);
        entries[count].name[sizeof(entries[count].name) - 1] = '\0';

        strncpy(entries[count].perm_str, comma1 + 1, sizeof(entries[count].perm_str) - 1);
        entries[count].perm_str[sizeof(entries[count].perm_str) - 1] = '\0';

        entries[count].size = atol(comma2 + 1);

        count++;
        token = strtok_r(NULL, "|", &saveptr);
    }
    return count;
}

/* argv[1] == "-a" oldugu bilinir; bu fonksiyon geri kalani ayristirir.
   Beklenen: tarsau -a arsiv.sau [hedef_dizin] */
int run_extract(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    const char *archive_path = argv[2];
    const char *target_dir   = (argc >= 4) ? argv[3] : ".";

    /* --- Arsivi ac --- */
    FILE *fp = fopen(archive_path, "rb");
    if (!fp) {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    /* İlk 10 bayt: organizasyon uzunlugu */
    char header[HEADER_SIZE + 1];
    if (fread(header, 1, HEADER_SIZE, fp) != HEADER_SIZE) {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        fclose(fp);
        return 1;
    }
    header[HEADER_SIZE] = '\0';

    /* Sadece rakam olmali */
    int k;
    for (k = 0; k < HEADER_SIZE; k++) {
        if (header[k] < '0' || header[k] > '9') {
            fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
            fclose(fp);
            return 1;
        }
    }

    long org_len = atol(header);
    if (org_len <= 0) {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        fclose(fp);
        return 1;
    }

    /* Organizasyon bolumunu oku */
    char *org = (char *)malloc((size_t)(org_len + 1));
    if (!org) {
        fprintf(stderr, "Bellek tahsis hatasi!\n");
        fclose(fp);
        return 1;
    }

    if (fread(org, 1, (size_t)org_len, fp) != (size_t)org_len) {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        free(org);
        fclose(fp);
        return 1;
    }
    org[org_len] = '\0';

    /* Organizasyon bolumu | ile baslayip bitmeli */
    if (org[0] != '|' || org[org_len - 1] != '|') {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        free(org);
        fclose(fp);
        return 1;
    }

    /* --- Organizasyonu ayristir --- */
    FileEntry entries[MAX_FILES];
    int count = parse_org(org, entries, MAX_FILES);
    free(org);

    if (count <= 0) {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        fclose(fp);
        return 1;
    }

    /* --- Hedef dizini hazirla --- */
    if (ensure_directory(target_dir) != 0) {
        fprintf(stderr, "Hedef dizin olusturulamadi: %s\n", target_dir);
        fclose(fp);
        return 1;
    }

    /* --- Her dosyayi cikart --- */
    unsigned char buf[BUFFER_SIZE];
    int i;
    for (i = 0; i < count; i++) {
        /* Hedef yol: target_dir/dosyaadi.
           memcpy ile explicit uzunluk denetimi yapilir; snprintf'in
           format-truncation uyarisi bu sekilde onlenir. */
        char out_path[4096];
        size_t td_len = strlen(target_dir);
        size_t fn_len = strlen(entries[i].name);
        if (td_len + fn_len + 2 > sizeof(out_path) - 1) {
            fprintf(stderr, "Dosya yolu cok uzun!\n");
            fclose(fp);
            return 1;
        }
        memcpy(out_path, target_dir, td_len);
        out_path[td_len] = '/';
        memcpy(out_path + td_len + 1, entries[i].name, fn_len + 1);

        FILE *out_fp = fopen(out_path, "wb");
        if (!out_fp) {
            fprintf(stderr, "%s dosyasi yazilamadi!\n", out_path);
            fclose(fp);
            return 1;
        }

        /* Arsivden entries[i].size kadar bayt oku ve yaz */
        long remaining = entries[i].size;
        while (remaining > 0) {
            size_t to_read = (remaining > (long)sizeof(buf)) ? sizeof(buf) : (size_t)remaining;
            size_t n = fread(buf, 1, to_read, fp);
            if (n == 0) {
                fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
                fclose(out_fp);
                fclose(fp);
                return 1;
            }
            if (fwrite(buf, 1, n, out_fp) != n) {
                fprintf(stderr, "%s dosyasina yazma hatasi!\n", out_path);
                fclose(out_fp);
                fclose(fp);
                return 1;
            }
            remaining -= (long)n;
        }
        fclose(out_fp);

        /* İzinleri geri yukle */
        mode_t perm = parse_permissions(entries[i].perm_str);
        chmod(out_path, perm);
    }

    fclose(fp);

    /* --- Basari mesaji --- */
    /* "<dizin> dizininde t1, t2, t3 ve tN dosyaları açıldı."
       Kurallar: virgul tum elemanlari ayirir, son eleman "ve" ile gelir. */
    printf("%s dizininde ", target_dir);
    for (i = 0; i < count; i++) {
        printf("%s", entries[i].name);
        if (i < count - 2) {
            printf(", ");          /* araya virgul */
        } else if (i == count - 2) {
            printf(" ve ");        /* son ikisi arasinda "ve" */
        }
    }
    printf(" dosyaları açıldı.\n");

    return 0;
}
