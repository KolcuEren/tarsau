#!/bin/bash
# tarsau — Uçtan Uca Test Betiği
# Kullanım: ./test/test.sh (proje kökünde derleme yapılmış olmalı)

set -u  # tanımsız değişken hatası

TARSAU="../tarsau"
PASS=0
FAIL=0
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# --- Yardımcı fonksiyonlar ---
check() {
    local desc="$1"
    local cond="$2"
    if eval "$cond"; then
        echo -e "${GREEN}[GEÇTİ]${NC} $desc"
        PASS=$((PASS+1))
    else
        echo -e "${RED}[KALDI]${NC} $desc"
        FAIL=$((FAIL+1))
    fi
}

setup() {
    rm -rf workspace
    mkdir -p workspace
    cd workspace
}

cleanup() {
    cd ..
    rm -rf workspace
}

# --- Ön kontrol ---
if [ ! -x "$TARSAU" ]; then
    echo -e "${RED}HATA:${NC} $TARSAU bulunamadı. Önce 'make' çalıştır."
    exit 1
fi

cd "$(dirname "$0")"
echo -e "${YELLOW}=== tarsau Test Süiti ===${NC}\n"

# ============================================================
# TEST 1: Normal arşivle + aç + içerik karşılaştır
# ============================================================
echo -e "${YELLOW}[Test 1] Normal birleştirme ve açma${NC}"
setup
echo "Merhaba Dunya" > t1.txt
echo "Sistem Programlama Projesi" > t2.txt
printf "satir1\nsatir2\nsatir3\n" > t3.dat
chmod 644 t1.txt
chmod 755 t2.txt
chmod 600 t3.dat

OUT=$(../$TARSAU -b t1.txt t2.txt t3.dat -o test1.sau)
check "Başarı mesajı yazıldı" '[ "$OUT" = "Dosyalar birleştirildi." ]'
check "Arşiv dosyası oluştu" '[ -f test1.sau ]'

../$TARSAU -a test1.sau cikti > /dev/null
check "cikti/ dizini oluştu" '[ -d cikti ]'
check "t1.txt içerik aynı" 'diff -q t1.txt cikti/t1.txt > /dev/null'
check "t2.txt içerik aynı" 'diff -q t2.txt cikti/t2.txt > /dev/null'
check "t3.dat içerik aynı" 'diff -q t3.dat cikti/t3.dat > /dev/null'

# İzin kontrolü
PERM1=$(stat -c "%a" cikti/t1.txt)
PERM2=$(stat -c "%a" cikti/t2.txt)
PERM3=$(stat -c "%a" cikti/t3.dat)
check "t1.txt izni 644" '[ "$PERM1" = "644" ]'
check "t2.txt izni 755" '[ "$PERM2" = "755" ]'
check "t3.dat izni 600" '[ "$PERM3" = "600" ]'
cleanup

# ============================================================
# TEST 2: Varsayılan arşiv adı (a.sau)
# ============================================================
echo -e "\n${YELLOW}[Test 2] Varsayılan arşiv adı${NC}"
setup
echo "deneme" > a.txt
../$TARSAU -b a.txt > /dev/null
check "a.sau oluştu (varsayılan)" '[ -f a.sau ]'
cleanup

# ============================================================
# TEST 3: ASCII olmayan dosya reddi
# ============================================================
echo -e "\n${YELLOW}[Test 3] Binary dosya reddi${NC}"
setup
echo "metin" > metin.txt
# 0xFF baytı yaz — ASCII değil
printf '\xff\xfe\x00binary' > binary.bin
OUT=$(../$TARSAU -b metin.txt binary.bin -o x.sau 2>&1)
check "Hata mesajı içeriyor" 'echo "$OUT" | grep -q "uyumsuzdur"'
check "Arşiv oluşturulmadı" '[ ! -f x.sau ]'
cleanup

# ============================================================
# TEST 4: Bozuk arşiv reddi
# ============================================================
echo -e "\n${YELLOW}[Test 4] Bozuk arşiv reddi${NC}"
setup
echo "bozuk veri" > bozuk.sau
OUT=$(../$TARSAU -a bozuk.sau cikti 2>&1)
check "Hata mesajı içeriyor" 'echo "$OUT" | grep -q "uygunsuz veya bozuk"'
cleanup

# ============================================================
# TEST 5: Mevcut dizine açma (dizin parametresi yok)
# ============================================================
echo -e "\n${YELLOW}[Test 5] Mevcut dizine açma${NC}"
setup
echo "test" > tek.txt
../$TARSAU -b tek.txt -o t.sau > /dev/null
mkdir hedef
cd hedef
../../$TARSAU -a ../t.sau > /dev/null
check "Mevcut dizine açıldı" '[ -f tek.txt ]'
cd ..
cleanup

# ============================================================
# TEST 6: Boş dosya
# ============================================================
echo -e "\n${YELLOW}[Test 6] Boş dosya arşivleme${NC}"
setup
touch empty.txt
echo "icerik" > dolu.txt
../$TARSAU -b empty.txt dolu.txt -o e.sau > /dev/null
../$TARSAU -a e.sau cikti > /dev/null
check "Boş dosya 0 bayt açıldı" '[ -f cikti/empty.txt ] && [ ! -s cikti/empty.txt ]'
check "Dolu dosya doğru açıldı" 'diff -q dolu.txt cikti/dolu.txt > /dev/null'
cleanup

# ============================================================
# SONUÇ
# ============================================================
TOTAL=$((PASS+FAIL))
echo -e "\n${YELLOW}=== Sonuç ===${NC}"
echo -e "${GREEN}Geçen: $PASS${NC} / Toplam: $TOTAL"
[ $FAIL -gt 0 ] && echo -e "${RED}Kalan: $FAIL${NC}"

[ $FAIL -eq 0 ] && exit 0 || exit 1
