#!/bin/bash
# tarsau uctan uca test betigi

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJ_DIR="$(dirname "$SCRIPT_DIR")"
TARSAU="$PROJ_DIR/tarsau"

# /tmp kullaniriz; NTFS mount (WSL /mnt/c) uzerinde chmod calismaz.
WORKSPACE="/tmp/tarsau_test_workspace"

RED='\033[0;31m'
GREEN='\033[0;32m'
NC='\033[0m'

PASS=0
FAIL=0

pass() { echo -e "${GREEN}[PASS]${NC} $1"; PASS=$((PASS+1)); }
fail() { echo -e "${RED}[FAIL]${NC} $1"; FAIL=$((FAIL+1)); }

# Calistirma oncesi kontrol
if [ ! -x "$TARSAU" ]; then
    echo "HATA: $TARSAU bulunamadi veya calistirilabilir degil. Once 'make' calistirin."
    exit 1
fi

# Workspace temizle ve hazirla
rm -rf "$WORKSPACE"
mkdir -p "$WORKSPACE"

echo "=== tarsau test paketi ==="
echo ""

# ---------- Test 1: Normal arsivleme ve acma ----------
echo "--- Test 1: Normal arsivleme ve acma ---"
cd "$WORKSPACE"
echo "Merhaba Dunya" > t1.txt
echo "Sistem Programlama" > t2.txt
chmod 644 t1.txt
chmod 755 t2.txt

OUTPUT=$("$TARSAU" -b t1.txt t2.txt -o test1.sau 2>&1)
# "birle" -> "birle*tirildi" icindeki ASCII alt dizisi (s ya da s-cedilla her ikisini tutar)
echo "$OUTPUT" | grep -q "birle" && pass "Arsivleme mesaji dogru" || fail "Arsivleme mesaji yanlis: $OUTPUT"

[ -f test1.sau ] && pass "test1.sau olusturuldu" || fail "test1.sau olusturulamadi"

# Ilk 10 bayt sayisal olmali
HEADER=$(head -c 10 test1.sau)
echo "$HEADER" | grep -qE '^[0-9]{10}$' && pass "Header 10 bayt ASCII sayi" || fail "Header hatali: '$HEADER'"

mkdir -p cikti1
OUTPUT=$("$TARSAU" -a test1.sau cikti1 2>&1)
# "dizininde" ASCII alt dizisi
echo "$OUTPUT" | grep -q "dizininde" && pass "Acma mesaji dogru" || fail "Acma mesaji yanlis: $OUTPUT"

diff t1.txt cikti1/t1.txt > /dev/null 2>&1 && pass "t1.txt icerigi dogru" || fail "t1.txt icerigi farkli"
diff t2.txt cikti1/t2.txt > /dev/null 2>&1 && pass "t2.txt icerigi dogru" || fail "t2.txt icerigi farkli"

# Izin kontrolu (stat -c %a Linux icin)
T1_PERM=$(stat -c %a cikti1/t1.txt 2>/dev/null)
T2_PERM=$(stat -c %a cikti1/t2.txt 2>/dev/null)
[ "$T1_PERM" = "644" ] && pass "t1.txt izni korundu (644)" || fail "t1.txt izni hatali: $T1_PERM"
[ "$T2_PERM" = "755" ] && pass "t2.txt izni korundu (755)" || fail "t2.txt izni hatali: $T2_PERM"

echo ""
# ---------- Test 2: Varsayilan arsiv adi (a.sau) ----------
echo "--- Test 2: Varsayilan arsiv adi (a.sau) ---"
cd "$WORKSPACE"
rm -f a.sau
"$TARSAU" -b t1.txt t2.txt > /dev/null 2>&1
[ -f a.sau ] && pass "a.sau varsayilan olarak olusturuldu" || fail "a.sau olusturulamadi"

echo ""
# ---------- Test 3: ASCII olmayan dosya ----------
echo "--- Test 3: ASCII olmayan dosya tespiti ---"
cd "$WORKSPACE"
printf '\x80\x81\x82binary\n' > binary.bin
OUTPUT=$("$TARSAU" -b binary.bin -o hata.sau 2>&1)
echo "$OUTPUT" | grep -q "uyumsuzdur" && pass "ASCII olmayan dosya reddedildi" || fail "ASCII olmayan dosya kabul edildi: $OUTPUT"
[ ! -f hata.sau ] && pass "Hata durumunda arsiv olusturulmadi" || fail "Hata durumunda arsiv olusturuldu"

echo ""
# ---------- Test 4: Bozuk arsiv ----------
echo "--- Test 4: Bozuk arsiv tespiti ---"
cd "$WORKSPACE"
echo "bozuk" > bozuk.sau
OUTPUT=$("$TARSAU" -a bozuk.sau 2>&1)
echo "$OUTPUT" | grep -q "bozuk" && pass "Bozuk arsiv reddedildi" || fail "Bozuk arsiv kabul edildi: $OUTPUT"

echo ""
# ---------- Test 5: Var olmayan dosya ----------
echo "--- Test 5: Var olmayan dosya ---"
cd "$WORKSPACE"
"$TARSAU" -b olmayan_dosya.txt -o hata2.sau > /dev/null 2>&1
[ $? -ne 0 ] && pass "Var olmayan dosya reddedildi" || fail "Var olmayan dosya kabul edildi"

echo ""
# ---------- Test 6: Dizin belirtilmeden mevcut dizine acma ----------
echo "--- Test 6: Dizin belirtilmeden mevcut dizine acma ---"
mkdir -p "$WORKSPACE/cikti6"
cd "$WORKSPACE/cikti6"
"$TARSAU" -a "$WORKSPACE/test1.sau" > /dev/null 2>&1
[ -f t1.txt ] && pass "Mevcut dizine acildi" || fail "Mevcut dizine acilamadi"
cd "$WORKSPACE"

echo ""
# ---------- Test 7: 32 dosya siniri ----------
echo "--- Test 7: 32 dosya siniri (33 dosya reddedilmeli) ---"
cd "$WORKSPACE"
mkdir -p limit_test
for i in $(seq 1 33); do echo "test$i" > "limit_test/f$i.txt"; done
FILES=""
for i in $(seq 1 33); do FILES="$FILES limit_test/f$i.txt"; done
"$TARSAU" -b $FILES -o limit.sau > /dev/null 2>&1
[ $? -ne 0 ] && pass "33 dosya reddedildi" || fail "33 dosya kabul edildi"

echo ""
# ---------- Test 8: Bos dosya destegi ----------
echo "--- Test 8: Bos dosya destegi ---"
cd "$WORKSPACE"
touch bos.txt
chmod 600 bos.txt
"$TARSAU" -b bos.txt -o bos.sau > /dev/null 2>&1
mkdir -p cikti8
"$TARSAU" -a bos.sau cikti8 > /dev/null 2>&1
[ -f cikti8/bos.txt ] && pass "Bos dosya acildi" || fail "Bos dosya acilamadi"
BOS_PERM=$(stat -c %a cikti8/bos.txt 2>/dev/null)
[ "$BOS_PERM" = "600" ] && pass "Bos dosya izni korundu (600)" || fail "Bos dosya izni hatali: $BOS_PERM"

echo ""
# ---------- Test 9: Coklu dosya acma mesaj formati ----------
echo "--- Test 9: Coklu dosya acma mesaj formati ---"
cd "$WORKSPACE"
echo "uc" > u1.txt && echo "dort" > u2.txt && echo "bes" > u3.txt
chmod 644 u1.txt u2.txt u3.txt
"$TARSAU" -b u1.txt u2.txt u3.txt -o coklu.sau > /dev/null 2>&1
OUTPUT=$("$TARSAU" -a coklu.sau cikti9 2>&1)
# "u1.txt, u2.txt ve u3.txt" - virgul ve "ve" kontrolu
echo "$OUTPUT" | grep -q "u1.txt" && echo "$OUTPUT" | grep -q "u2.txt" && echo "$OUTPUT" | grep -q "u3.txt" \
    && pass "Coklu dosya isimleri mesajda var" || fail "Coklu dosya mesaji hatali: $OUTPUT"
# "ve" olmali ama "," olmayi gerektirmez (sadece 2 eleman olsaydi)
echo "$OUTPUT" | grep -q " ve " && pass "'ve' kelimesi mesajda var" || fail "'ve' mesajda yok: $OUTPUT"

echo ""
# Temizlik
rm -rf "$WORKSPACE"

echo "=========================================="
echo -e "Sonuc: ${GREEN}$PASS gecti${NC}, ${RED}$FAIL basarisiz${NC}"
echo "=========================================="
[ $FAIL -eq 0 ] && exit 0 || exit 1
