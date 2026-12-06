# Proje 2 Yol Haritası: Custom Mini-Shell & File System Analysis Tool

> [!WARNING]
> **Grup Sayısı Uyarısı (Çok Önemli):** Proje PDF'inde (`sisprog_2026_2027_fall_project2_v3.pdf`) *"groups of three / Student 1–3"* ifadesi yer alıyor. Hocanızdan **4 kişi devam etme onayı** alındıysa aşağıdaki plan, projeyi **4 modül + 4 Araştırma Sorusu (RQ1–RQ4) + 4 Deney (E1–E4)** olacak şekilde tam eşit bölmektedir. Teslim öncesi 4 kişilik grup durumunu hocayla netleştirmeniz önerilir.

---

## 1. Proje Özeti ve Kritik Teslim Kuralları

| Özellik | Gereksinim |
|---|---|
| **Ders / Proje** | Sakarya Üniversitesi YZM — 2026-2027 Sistem Programlama 2. Dönem Projesi |
| **GitHub Repo** | https://github.com/aysenurylmaz/SysProg_Project2 |
| **Teslim Tarihi** | **22.12.2026** |
| **Dil ve Ortam** | C (Linux / WSL / POSIX), `gcc` ve `make`. **Harici kütüphane yasak/gereksiz.** |
| **Derleme Şartı** | `make` veya `make all` → **`-Wall -Wextra -Wpedantic`** ile **sıfır açıklanmamış uyarı**, çıktı binary adı **`minishell`** |
| **Temizlik Şartı** | `make clean` → `.o` dosyalarını, `minishell` binary'sini ve geçici çıktıları siler |
| **SABİS Arşiv Adı** | `student_numbers_SysProg_Project2.zip` (veya `.rar`/`.tar`). **`Makefile` arşivin en üst (root) dizininde olmak zorunda!** |
| **Rapor Şartı** | `doc/Project_Report.pdf` — **En fazla 10 sayfa**, zorunlu 8 bölüm, numaralı tablo ve grafikler |
| **Canlı Demo** | Her üye **kendi modülünü**, **genel mimariyi** ve **kendi deney bulgularını** birebir açıklayabilmeli |
| **Kapsam Dışı** | Pipe (`|`), background (`&`), job control, değişken genişletme (`$VAR`), tam POSIX shell uyumluluğu zorunlu **değildir** (temel gereksinimlerin yerine geçmez). |

### Puanlama Dağılımı (100 Puan)

| Kriter | Puan | Beklenen Kanıt |
|---|---:|---|
| Mini-shell ve yönlendirme (redirection) doğruluğu | 20 | Komut ayrıştırma, `fork`/`execvp`/`waitpid`, `dup2()`, yönlendirme sırası senaryoları |
| Dizin gezinme ve inode analizi | 20 | `myls -F`, `mydu`, `stat()` vs `lstat()`, hard link çift sayımının önlenmesi |
| Dosya ve link işlemleri | 10 | `link`, `symlink`, `readlink`, `chmod`, `umask`, `unlink` + açık fd testi |
| Benchmark ve deneysel analiz | 20 | En az 3 tekrarlı ölçümler, tablolar, grafikler, veri doğruluğu, hipotez tartışması |
| Yazılım kalitesi ve kaynak yönetimi | 10 | Modülerlik, hata kontrolü, bellek/`fd`/`DIR*` temizliği, uyarısız derleme |
| Teknik rapor ve dokümantasyon | 15 | RQ'lar, metodoloji, sonuç yorumu, kısıtlamalar, `README.md` |
| Canlı demo ve bireysel hakimiyet | 5 | Her öğrencinin kendi modülünü ve deney sonuçlarını savunması |

---

## 2. Proje Dizin Yapısı (4 Eşit Modül)

```text
SysProg_Project2/
├── Makefile                    # Üye 4 (ortak entegrasyon)
├── README.md                   # Üye 4 iskelet + herkes kendi komut/test örneklerini ekler
├── .gitignore
├── .gitattributes              # Windows/WSL/Linux LF satır sonu koruması
├── doc/
│   └── Project_Report.pdf      # Ortak (maks. 10 sayfa, her üye kendi bölümü)
├── include/
│   ├── shell.h                 # Üye 1
│   ├── redirection.h           # Üye 1
│   ├── dir_manager.h           # Üye 2
│   ├── inode_tracker.h         # Üye 3
│   ├── file_ops.h              # Üye 3
│   └── benchmark.h             # Üye 4
├── src/
│   ├── main.c                  # Üye 1 (ana giriş)
│   ├── shell.c                 # Üye 1 (REPL, tokenizer, built-in dispatch, fork/execvp/waitpid)
│   ├── redirection.c           # Üye 1 (>, >>, <, 2>, 2>&1, N> uygulama)
│   ├── dir_manager.c           # Üye 2 (myls -F ve mydu traversal)
│   ├── inode_tracker.c         # Üye 3 ((st_dev, st_ino) hash/tablo takibi)
│   ├── file_ops.c              # Üye 3 (mylink, mysymlink, myreadlink, mychmod, myumask, myunlink)
│   └── benchmark.c             # Üye 4 (mycat_bench — 4 yöntem x 4 buffer)
└── tests/
    ├── test_suite.sh           # Üye 4 iskelet + her üye kendi senaryolarını ekler
    ├── fd_writer.c             # Üye 1 (3> / 9> redirection doğrulaması için yardımcı araç)
    ├── unlink_open_test.c      # Üye 3 (açık fd varken unlink() kanıt testi)
    ├── testdata/               # Otomatik üretilen test verileri (repo şişirilmez)
    └── expected/               # Beklenen çıktılar (gerekirse)
```

---

## 3. 4 Kişilik Eşit Görev Paylaşımı

Her üyede **1 ana kod modülü + 1 Araştırma Sorusu (RQ) + 1 Deney (E1–E4) + ilgili testler + rapor bölümü** bulunur.

```mermaid
flowchart LR
    U1["Üye 1 (Elif)<br/>Shell & Redirection<br/>RQ1 / H4 / E1"] --> MAIN["minishell"]
    U2["Üye 2 (Ayşenur)<br/>Dir Manager (myls/mydu)<br/>RQ2 / E2"] --> MAIN
    U3["Üye 3 (Rana)<br/>Inode Tracker & File/Link Ops<br/>RQ3 / H3 / E3"] --> MAIN
    U4["Üye 4 (Vildan)<br/>I/O Benchmark & Build/Test<br/>RQ4 / H1-H2 / E4"] --> MAIN
    U3 -. "(st_dev, st_ino) API" .-> U2
```

### Üye 1 — Elif Gül Arslan: Mini-Shell Çekirdeği & Yönlendirme (`feature/shell-redirection`)

- **Sahip Olduğu Dosyalar:** `src/main.c`, `include/shell.h`, `src/shell.c`, `include/redirection.h`, `src/redirection.c`, `tests/fd_writer.c`
- **Kod Gereksinimleri (PDF 4.1 & 4.2):**
  1. **İnteraktif Döngü (`main.c` / `shell.c`):**
     - Prompt gösterip satır okuma (`getline()` veya dinamik buffer — EOF/`Ctrl+D` ve `exit` komutuyla temiz çıkış).
     - **Boş satır** (veya sadece boşluk) girildiğinde hata vermeden sonraki komutu bekleme.
     - Non-interactive (stdin'den pipe/dosya ile komut besleme) desteğinin sorunsuz çalışması (`test_suite.sh` için kritik).
  2. **Komut Ayrıştırma (Tokenizer / Parser):**
     - Whitespace ile bölme + **tek tırnak (`'...'`) ve çift tırnak (`"..."`) içindeki metni tek argüman** olarak işleme.
     - Kapanmamış tırnak, hedef dosyası eksik redirection (`echo hi >`), geçersiz fd numarası gibi **hatalı/eksik sözdiziminde açıklayıcı hata verip shell'in çalışmaya devam etmesi**.
     - Redirection token'larını `argv` dizisinden tamamen ayırma; ayrılan belleklerin her senaryoda `free()` edilmesi.
  3. **Süreç Yönetimi ve Komut Çalıştırma:**
     - Built-in komutları (`myls`, `mydu`, `mylink`, `mysymlink`, `myreadlink`, `mychmod`, `myumask`, `myunlink`, `mycat_bench`, `exit`) ilgili modüllere yönlendirme.
     - Built-in komutlara redirection uygulandığında shell'in kendi fd'lerinin bozulmaması (`dup()` ile yedekle/geri yükle veya `myumask`/`exit` dışındakileri child'da çalıştır; `myumask` parent'ta çalışmalıdır).
     - Harici komutlarda `fork()` → child'da redirection uygulama → `execvp()` → parent'ta `waitpid()`.
     - `command not found`, `permission denied`, dosya açma hatası vb. durumlarda `perror()` veya açıklayıcı hata mesajı.
  4. **6 Zorunlu Redirection Operatörü (`redirection.c`):**
     - `>` : `stdout` → dosya (`O_WRONLY | O_CREAT | O_TRUNC`, `0644`)
     - `>>` : `stdout` → dosya sonuna ekleme (`O_WRONLY | O_CREAT | O_APPEND`, `0644`)
     - `<` : `stdin` ← dosya (`O_RDONLY`)
     - `2>` : `stderr` → dosya (`O_WRONLY | O_CREAT | O_TRUNC`, `0644`)
     - `2>&1` : `stderr` → o anda `stdout`'un bağlı olduğu hedef (`dup2(STDOUT_FILENO, STDERR_FILENO)`)
     - `N>` : Belirtilen `N` dosya tanımlayıcısı (ör. `3>`, `9>`) → dosya (`dup2(fd, N)`)
     - **Soldan sağa (left-to-right)** sıralı uygulama zorunlu!
     - `dup2(fd, target)` sonrası geçici `fd` mutlaka kapatılmalı (`if (fd != target) close(fd);`).
     - `open()` veya `dup2()` hatasında child süreç uygun exit koduyla (`_exit(1)`) sonlanmalı; **shell'in kendi standart fd'leri asla kalıcı bozulmamalı**.
  5. **Test Yardımcı Aracı (`tests/fd_writer.c`):**
     - `stdout`, `stderr` ve verilen fd numarasına (ör. `3` veya `9`) yazan küçük C programı (Senaryo 4 ve 5 için).
- **Akademik & Deney Sorumluluğu:** **RQ1 + H4 + Deney E1 (Redirection)**
  - `command > out.txt 2>&1` ve `command 2>&1 > out.txt` (ayrıca `3>`/`9>` ve `>>`) senaryolarını çalıştırıp `stdout` hedefi, `stderr` hedefi ve dosya içeriklerini tablo halinde raporlamak; H4 hipotezini tartışmak.
- **Test Senaryoları (PDF 7.1):** Senaryo 1, 2, 3, 4, 5.

---

### Üye 2 — Ayşenur Yılmaz: Dizin Gezintisi & Metadata Analizi (`feature/dir-manager`)

- **Sahip Olduğu Dosyalar:** `include/dir_manager.h`, `src/dir_manager.c`
- **Kod Gereksinimleri (PDF 4.3 & 4.4):**
  1. **`myls -F [directory]` (Varsayılan dizin `.`):**
     - `opendir()`, `readdir()`, `closedir()` ile dizin okuma.
     - Sembolik linkin kendisini tanımak için kesinlikle **`lstat()`** kullanma (`stat()` hedefi takip eder, yanlış olur!).
     - Dosya tipine göre sonek ekleme:
       - Dizin (`S_ISDIR`) → `/`
       - Sembolik link (`S_ISLNK`) → `@`
       - Çalıştırılabilir regular file (`S_ISREG` ve `(st_mode & (S_IXUSR | S_IXGRP | S_IXOTH))`) → `*`
     - `readdir()`'dan dönen isimleri dinamik bellek (`strdup`/`malloc`) ile kopyalama, **`qsort()` + `strcmp()`** ile alfabetik sıralama ve yazdırma sonrası tüm belleği `free()` etme.
     - Hata durumlarında ilgili dizin/dosya yolunu belirterek raporlama ve açık kaynakları kapatma.
  2. **`mydu [directory]` ve `mydu -n [directory]`:**
     - Verilen dizin ağacındaki **regular file**'ların toplam **mantıksal boyutunu (`st_size`)** hesaplama (fiziksel blok boyutu `st_blocks` ile karıştırılmamalı!).
     - Her dizinde `.` ve `..` girdilerini kesinlikle atlama.
     - Varsayılan olarak **sembolik link hedeflerini takip etmeme** (`lstat()` kullanarak döngüleri engelleme).
     - **Açık `DIR*` stream sayısını sınırlandırma (Çok Kritik!):**
       - Bir dizini tararken bulunan alt dizinlerin tam yollarını dinamik bir kuyruk/yığına (BFS queue veya DFS stack) ekle → mevcut dizini `closedir()` ile **kapat** → sonra sıradaki alt dizini aç! Böylece aynı anda **en fazla 1 adet `DIR*`** açık kalır.
     - **Inode ve Döngü Takibi:** Üye 3'ün `inode_tracker` API'sini çağırarak:
       - Dizinlerde ziyaret edilen `(st_dev, st_ino)` çiftlerini her zaman takip et (döngüsel/tekrarlı erişimi önle).
       - Regular file'larda `-n` bayrağı **yoksa** `(st_dev, st_ino)` kontrolü yap (hard link çift sayımını önle); `-n` bayrağı **varsa** hard-link kontrolünü kapat (Deney E3 için!).
     - Hata dayanıklılığı: İzin hatası (`EACCES`) veya `lstat`/`opendir` hatası oluştuğunda ilgili path ile `stderr`'e hata bas, hata sayacını artır ve **ağacın geri kalanını gezmeye devam et**.
     - Çıktı formatı: Toplam mantıksal boyutu hem **byte** hem de **human-readable (KiB / MiB)** olarak yazdır.
- **Akademik & Deney Sorumluluğu:** **RQ2 + Deney E2 (Directory Traversal)**
  - Farklı dosya sayıları (ör. 100, 1.000, 10.000 dosya) ve farklı dizin derinlikleri (ör. derinlik 2, 10, 50, 100) ile sentetik test ağaçları (artı erişim izni olmayan test dizini) üzerinde gezinme süresi, toplam dosya/dizin sayısı ve hata sayısını ölçüp tablo + grafik ile yorumlamak.
- **Test Senaryoları (PDF 7.1):** Senaryo 6 ve Senaryo 7 (iç içe ağaç & `DIR*` derinlik/hata testleri).

---

### Üye 3 — Rana İrem Özen: Inode Takibi & Dosya/Link İşlemleri (`feature/file-link-ops`)

- **Sahip Olduğu Dosyalar:** `include/inode_tracker.h`, `src/inode_tracker.c`, `include/file_ops.h`, `src/file_ops.c`, `tests/unlink_open_test.c`
- **Kod Gereksinimleri (PDF 4.4 Inode kısmı & 4.5):**
  1. **Inode Tracker Veri Yapısı (`inode_tracker.h/c`):**
     - `(dev_t st_dev, ino_t st_ino)` çiftlerini saklayan dinamik hash tablosu (O(1) arama + otomatik büyütme).
     - Arayüz: `inode_set_create()`, `inode_set_add(set, dev, ino)` (zaten varsa `1`, yeni eklendiyse `0`, hata `-1`), `inode_set_destroy()`.
     - Tüm bellek tahsislerinde `NULL` kontrolü ve eksiksiz `free()`.
  2. **6 Zorunlu Dosya & Link Komutu (`file_ops.h/c`):**
     - `mylink source target`: `link(source, target)` ile hard link oluşturma.
     - `mysymlink target link_name`: `symlink(target, link_name)` ile sembolik link oluşturma.
     - `myreadlink link_name`: `readlink()` ile link hedefini okuyup yazdırma (`\0` eklemeyi ve buffer doluluğu kontrolünü unutma!).
     - `mychmod mode file`: Oktal izin modunu (`strtol(mode, &end, 8)`) doğrulayıp `chmod()` uygulama.
     - `myumask mask`: Oktal maske doğrulayıp `umask()` uygulama ve **etkisini gösterme** (ör. önceki/yeni maskeyi yazdırma + demo dosya oluşturup `0666 & ~mask` izin bitlerini `stat()` ile kanıtlama).
     - `myunlink file`: `unlink(file)` ile dizin girdisini silme.
     - Tüm başarısız sistem çağrılarında ilgili dosya yolu ve işlem adıyla açıklayıcı hata raporlama.
  3. **Açık Dosya Üzerinde `unlink()` Kanıt Testi (`tests/unlink_open_test.c`):**
     - Dosyayı `open()` ile aç (bilinen veri yaz).
     - Dosya açıkken `unlink()` ile dizin girdisini sil.
     - `stat()`/`access()` ile dosya adının dizinde **artık bulunmadığını (`ENOENT`)** doğrula.
     - Açık olan fd üzerinden `lseek(fd, 0, SEEK_SET)` + `read()` ile verinin **hâlâ eksiksiz okunabildiğini** doğrula.
     - `close(fd)` çağrısı ile son referansın kapandığını ve kaynağın serbest bırakıldığını göster.
- **Akademik & Deney Sorumluluğu:** **RQ3 + H3 + Deney E3 (Inode Effect)**
  - Hard link içeren/içermeyen test ağaçlarında `mydu` (inode takibi açık) ve `mydu -n` (inode takibi kapalı) sonuçlarını beklenen gerçek boyutla karşılaştırıp sapma yüzdesini tablo & grafikle raporlamak; H3 hipotezini tartışmak.
- **Test Senaryoları (PDF 7.1):** Senaryo 7 (hard-link çift sayım doğrulaması), Senaryo 8, Senaryo 9.

---

### Üye 4 — Vildan Karaca: I/O Buffering Benchmark & Build/Test Altyapısı (`feature/io-benchmark`)

- **Sahip Olduğu Dosyalar:** `include/benchmark.h`, `src/benchmark.c`, `Makefile`, `tests/test_suite.sh`, `README.md`
- **Kod Gereksinimleri (PDF 4.6, 7, 8):**
  1. **I/O Buffering Benchmark Aracı (`mycat_bench`):**
     - **Zorunlu 4 Yöntem:**
       - **A — Byte-level syscalls:** `read(fd, &c, 1)` ve `write(fd, &c, 1)`
       - **B — Buffered syscalls:** `read()`/`write()` — **`128 B`, `1 KiB`, `8 KiB`, `64 KiB`**
       - **C — Character-level stdio:** `fgetc()`/`fputc()` — **okunan değişken kesinlikle `int` olmalı!**
       - **D — Buffered stdio:** `fread()`/`fwrite()` — **`128 B`, `1 KiB`, `8 KiB`, `64 KiB`**
     - **Ölçüm Modları:**
       - Varsayılan: `mycat_bench source target_prefix` → tüm yöntemleri ayrı hedeflere çalıştırır ve çıktıları doğrular.
       - Tekil mod: `mycat_bench -m <A|B|C|D> [-b <bytes>] source target` → dışarıdan `/usr/bin/time -p` ile her kombinasyonun `real`/`user`/`sys` sürelerini ayrı ayrı ölçebilmek için.
     - **Zorunlu Doğruluk ve Hata Kuralları:**
       - Kaynak dosya **en az 20 MiB** olmalı.
       - Her yöntem **ayrı hedef dosyaya** yazmalı; önceki hedefler silinip yeniden oluşturulmalı (`O_CREAT | O_TRUNC`).
       - **YASAK KURAL:** `source` ve `target` aynı dosya olmamalı (`st_dev`/`st_ino` ile kontrol edip reddet!).
       - Syscall yöntemlerinde (A ve B) **short read ve short write** döngüyle yönetilmeli.
       - `stdio` yöntemlerinde (C ve D) **`fclose()` öncesinde `ferror()` ile yazma hatası kontrolü** yapılmalı ve `fflush()`/`fclose()` kontrol edilmeli.
       - Her çıktı dosyası kaynak ile **aynı boyut ve byte-by-byte aynı içerik** açısından doğrulanmalı.
  2. **Build Sistemi (`Makefile`):**
     - `-Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L` ile `minishell` üretir; `make clean` her şeyi temizler.
  3. **Otomatik Test Paketi (`tests/test_suite.sh`) ve `README.md`:**
     - `mktemp -d` ile **geçici çalışma dizininde** çalışır, kullanıcının mevcut dosyalarına dokunmaz, **root yetkisi gerektirmez**, otomatik **`PASS` / `FAIL`** yazdırır ve başarısız senaryoyu belirtir.
     - PDF 7.1'deki **10 minimum senaryonun tamamını** kapsar.
- **Akademik & Deney Sorumluluğu:** **RQ4 + H1 & H2 + Deney E4 (Copy Performance)**
  - ≥20 MiB dosya üzerinde tüm 10 kombinasyon için **en az 3 tekrarlı** `/usr/bin/time` ölçümü.
  - Tabloda Run 1, Run 2, Run 3, Mean (`real`) + **`user` ve `system` süreleri ayrı ayrı** gösterilmeli.
  - Buffer boyutuna karşı süre grafiği, H1 & H2 değerlendirmesi, varyasyon nedenleri ve ortam bilgileri (OS, FS, CPU, RAM, dosya boyutu, ölçüm komutu).
- **Test Senaryoları (PDF 7.1):** Senaryo 10 + tüm 10 senaryonun entegrasyonu.

---

## 4. Ortak Header Arayüz Kontratları (Repoda Hazır)

4 kişinin birbirini beklemeden paralel çalışabilmesi için `main` dalında sabitlenen imzalar:

- `include/redirection.h`: `redir_list_init`, `redir_list_add`, `redir_list_free`, `apply_redirections(const RedirList *list)`
- `include/shell.h`: `command_init`, `command_free`, `parse_command_line`, `execute_command`, `shell_run`
- `include/dir_manager.h`: `cmd_myls(int argc, char **argv)`, `cmd_mydu(int argc, char **argv)`
- `include/inode_tracker.h`: `inode_set_create`, `inode_set_add`, `inode_set_destroy`
- `include/file_ops.h`: `cmd_mylink`, `cmd_mysymlink`, `cmd_myreadlink`, `cmd_mychmod`, `cmd_myumask`, `cmd_myunlink`
- `include/benchmark.h`: `cmd_mycat_bench(int argc, char **argv)`

---

## 5. GitHub Branch ve İş Akışı Planı

### Dal (Branch) Yapısı

| Dal Adı | Sahibi | Yetki Alanı (Sadece Bu Dosyalara Dokunur) |
|---|---|---|
| `main` | Ortak (PR ile) | Daima derlenebilir (`make` uyarısız) kararlı sürüm |
| `feature/shell-redirection` | Üye 1 (Elif) | `src/main.c`, `include/shell.h`, `src/shell.c`, `include/redirection.h`, `src/redirection.c`, `tests/fd_writer.c` |
| `feature/dir-manager` | Üye 2 (Ayşenur) | `include/dir_manager.h`, `src/dir_manager.c` |
| `feature/file-link-ops` | Üye 3 (Rana) | `include/inode_tracker.h`, `src/inode_tracker.c`, `include/file_ops.h`, `src/file_ops.c`, `tests/unlink_open_test.c` |
| `feature/io-benchmark` | Üye 4 (Vildan) | `include/benchmark.h`, `src/benchmark.c`, `Makefile`, `tests/test_suite.sh`, `README.md` |

### Çalışma Adımları

```bash
# 1. Repoyu klonla ve kendi dalına geç
git clone https://github.com/aysenurylmaz/SysProg_Project2.git
cd SysProg_Project2
git checkout feature/<kendi-dalin>

# 2. Derleyip 0 warning doğrula
make

# 3. Sadece kendi dosyalarını commit & push et
git add <kendi-dosyalarin>
git commit -m "feat(<modul>): <aciklama>"
git push origin feature/<kendi-dalin>
```

**Önerilen PR Merge Sırası:**
1. `feature/file-link-ops` (`inode_tracker` ilk merge edilirse Üye 2 beklemeden entegre eder)
2. `feature/dir-manager`
3. `feature/shell-redirection`
4. `feature/io-benchmark`

---

## 6. Teknik Rapor (Maks. 10 Sayfa) Görev Paylaşımı

| Bölüm | İçerik | Sorumlu |
|---|---|---|
| **1. Problem Definition & Objective** | Projenin çözdüğü sistem programlama problemleri ve hedefler | Üye 1 |
| **2. Technical Background** | Sadece projede gerçekten kullanılan sistem çağrıları ve fd'ler | 4 Üye (Üye 4 birleştirir) |
| **3. System Architecture** | Modüller, veri akışı diyagramı, görev paylaşımı tablosu | Üye 1 + Ortak |
| **4. Design Decisions** | Süreç/redirection (Üye 1), symlink & `DIR*` sınırı (Üye 2), inode & `unlink` (Üye 3), short I/O & stdio (Üye 4) | 4 Üye |
| **5. Experimental Method** | RQ1–RQ4, H1–H4, bağımsız değişkenler, ölçüm yöntemi, test verisi, sabit koşullar | 4 Üye |
| **6. Results** | Numaralı tablolar, eksen/birimli grafikler, 3 tekrarlı ölçümler, doğruluk kontrolleri (E1–E4) | 4 Üye |
| **7. Discussion** | H1–H4 kararları (*desteklendi / kısmen / reddedildi*), teknik nedenler, kısıtlamalar | 4 Üye |
| **8. Conclusion & Future Work** | Kazanımlar ve kapsam dışı olası geliştirmeler | Üye 2 + Ortak Son Okuma |

> [!IMPORTANT]
> - *"Daha hızlıdır"* gibi genel ifadeler yerine mutlaka sayısal ölçüm ve teknik gerekçe yazılmalı.
> - Donanım, OS, dosya sistemi ve ölçüm komutu belirtilmeden genelleme yapılmamalı.
> - Her tablo ve grafik numaralanmalı, başlığı olmalı ve metin içinde yorumlanmalı.
> - Toplam sayfa sayısı **10 sayfayı geçmemeli!**

---

## 7. Uygulama Takvimi (06.12.2026 – 22.12.2026)

| Tarih Aralığı | Faz | Hedefler ve Çıktılar |
|---|---|---|
| **6 Aralık** | **Faz 0: Kurulum** | Herkesin repoyu çekip kendi dalına geçmesi *(4 kişi onayını teyit et!)*. |
| **7 – 12 Aralık** | **Faz 1: Paralel Geliştirme** | Her üye kendi dalında tüm C kodlarını 0 uyarıyla tamamlar ve birim testlerini yazar. *(Üye 3 `inode_tracker`'ı 8 Aralık'a kadar PR açarsa Üye 2 hiç beklemez.)* |
| **13 – 14 Aralık** | **Faz 2: Entegrasyon & QA** | 4 PR'ın `main`'e birleştirilmesi; `tests/test_suite.sh` 10/10 **PASS**; Valgrind (`--leak-check=full --track-fds=yes`) temizliği. |
| **15 – 17 Aralık** | **Faz 3: Deneyler (E1–E4)** | **Aynı Linux makinede** E1–E4 deneylerinin en az 3 tekrarla çalıştırılması, tabloların ve grafiklerin oluşturulması. |
| **18 – 20 Aralık** | **Faz 4: Rapor & README** | Maks. 10 sayfalık `doc/Project_Report.pdf` ve `README.md` yazımı. |
| **21 Aralık** | **Faz 5: Son Kontrol & Prova** | Temiz klasörde zip testi (`Makefile` en üstte mi? `make` + `test_suite.sh`) ve 4 kişilik canlı demo provası. |
| **22 Aralık** | **TESLİM** | `student_numbers_SysProg_Project2.zip` SABİS yüklemesi. |

---

## 8. Teslim Öncesi Kontrol Listesi

- [ ] `make` ve `make all` sıfır uyarı ile `minishell` üretiyor (`-Wall -Wextra -Wpedantic`).
- [ ] `make clean` tüm `.o`, binary ve geçici çıktıları temizliyor.
- [ ] `cat out.txt >> out.txt` gibi aynı dosyayı kaynak+hedef kullanan hiçbir test yok.
- [ ] `mycat_bench` kaynak dosyası **≥ 20 MiB**, her yöntem ayrı hedefe yazıyor, `fgetc` dönüş değeri **`int`**, `fclose` öncesi hata kontrolü var, çıktılar byte-by-byte doğrulandı.
- [ ] `mydu` derin dizinlerde açık `DIR*` sayısını sınırlıyor (`closedir` sonrası iniş), `st_size` kullanıyor, `mydu -n` çalışıyor.
- [ ] `myls -F` sembolik linkler için `lstat()` kullanıyor ve `/`, `@`, `*` soneklerini sıralı basıyor.
- [ ] Açık fd varken `unlink()` testi dizinde yokluğu ve açık fd'den okumayı ayrı ayrı kanıtlıyor.
- [ ] `tests/test_suite.sh` geçici dizinde, root istemeden çalışıp 10 senaryo için otomatik `PASS/FAIL` veriyor.
- [ ] `doc/Project_Report.pdf` ≤ 10 sayfa, 8 zorunlu başlık eksiksiz, E1–E4 tabloları + grafikleri + donanım/OS/FS bilgileri mevcut.
- [ ] Arşiv adı `student_numbers_SysProg_Project2.zip` ve **`Makefile` arşivin en üst dizininde**.
