# tarsau — Basit Arşivleme Aracı

> Bilgisayar Mühendisliği — Sistem Programlama 2025-2026 Bahar Dönemi Projesi

Linux/Unix üzerinde C dili ile yazılmış, `tar`/`zip` benzeri ancak **sıkıştırma yapmayan** bir arşivleme aracıdır. Birden fazla metin (ASCII) dosyasını tek bir `.sau` arşivinde toplar ve geri çıkarır.

---

## 👥 Geliştiriciler

| Ad Soyad | Öğrenci No |
|----------|-----------|
| [Adınız] | [Numara] |
| [Partner — varsa] | [Numara] |

---

## 🔧 Kurulum

```bash
git clone https://github.com/<kullanici>/tarsau.git
cd tarsau
make
```

Derleme başarılı olunca kök dizinde `tarsau` çalıştırılabilir dosyası oluşur.

---

## 🚀 Kullanım

### Arşivleme (`-b` modu)
```bash
./tarsau -b dosya1 dosya2 dosya3 -o arsiv.sau
```
- `-o` ile arşiv adı verilir. Verilmezse varsayılan **`a.sau`** kullanılır.
- En fazla **32 dosya** ve toplam **200 MB**'a kadar.
- Yalnızca **ASCII metin dosyaları** kabul edilir.

### Açma (`-a` modu)
```bash
./tarsau -a arsiv.sau hedef_dizin
```
- 2. parametre verilmezse mevcut dizine açılır.
- Dizin yoksa otomatik oluşturulur.
- Dosyaların orijinal izinleri (rwx) korunur.

---

## 📦 `.sau` Dosya Formatı

```
┌──────────────────────────────────────────────┐
│ 10 bayt: organizasyon bölümünün ASCII boyutu │
├──────────────────────────────────────────────┤
│ |ad1,izin1,boyut1|ad2,izin2,boyut2|...|      │
├──────────────────────────────────────────────┤
│ <dosya1 içeriği><dosya2 içeriği>...          │
└──────────────────────────────────────────────┘
```

---

## 🧪 Test

```bash
cd test
./test.sh
```

Test betiği şu senaryoları kapsar:
- Normal arşivleme ve geri açma (içerik + izin doğrulaması).
- Varsayılan arşiv adı (`a.sau`).
- ASCII olmayan dosya tespiti.
- Bozuk arşiv tespiti.
- 32 dosya sınırı.

---

## 📁 Proje Yapısı

```
tarsau/
├── src/
│   ├── tarsau.c         # main, argüman parse
│   ├── archive.c/.h     # -b modu
│   ├── extract.c/.h     # -a modu
│   └── utils.c/.h       # yardımcı fonksiyonlar
├── test/
│   ├── test.sh          # uçtan uca testler
│   └── data/            # örnek metin dosyaları
├── Makefile
├── README.md
└── rapor.pdf            # proje raporu
```

---

## 🛡️ Varsayımlar ve Sınırlamalar

- Dosya adlarında virgül (`,`) veya pipe (`|`) karakteri **yoktur** (format ayırıcıları çakışmasın).
- Sadece düzenli dosya (regular file) kabul edilir; symbolic link, FIFO, device dosyası reddedilir.
- İzinler sadece sahip/grup/diğer (rwxrwxrwx) — setuid/setgid/sticky bit korunmaz.

---

## 🧹 Temizlik

```bash
make clean
```

---

## 📜 Lisans

Akademik amaçlı geliştirilmiştir. MIT License.
