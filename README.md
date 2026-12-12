# SysProg Project 2 — Custom Mini-Shell & File System Analysis Tool

Sakarya Üniversitesi Yazılım Mühendisliği Bölümü **2026–2027 Sistem Programlama 2. Dönem Projesi** kapsamında C dili ve POSIX sistem çağrılarıyla geliştirilen özel mini-shell, dosya sistemi analiz aracı ve I/O tamponlama benchmark uygulaması.

## Derleme ve Çalıştırma (Linux / WSL)

Proje kök dizininde:

```bash
make
./minishell
```

Test yardımcılarını da derlemek ve temizlemek için:

```bash
make test-helpers
make clean
```

Derleme bayrakları `-Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L`.

## Desteklenen Komutlar ve Yönlendirmeler

- **Harici komutlar:** `fork()`, `execvp()`, `waitpid()` ile yürütme; tek (`'...'`) ve çift (`"..."`) tırnak desteği
- **Yönlendirmeler (soldan sağa):** `>`, `>>`, `<`, `2>`, `2>&1`, `N>` (ör. `3>`, `9>`)
- **Dizin analizi:**
  - `myls -F [directory]` (`/` dizin, `@` sembolik link, `*` çalıştırılabilir dosya)
  - `mydu [-n] [directory]` (toplam mantıksal boyut `st_size`, byte + KiB/MiB; `-n` hard-link takibini kapatır)
- **Dosya & link işlemleri:** `mylink`, `mysymlink`, `myreadlink`, `mychmod`, `myumask`, `myunlink`
- **I/O Benchmark:** `mycat_bench` ile dört dosya kopyalama yönteminin karşılaştırması.

## I/O Benchmark

Girdi en az 20 MiB boyutunda bir normal dosya olmalıdır. Mini-shell içinde tüm
yöntemleri çalıştırmak veya tek bir yapılandırmayı seçmek için:

```text
mycat_bench source.bin result
mycat_bench -m D -b 8192 source.bin result.bin
```

| Yöntem | Kopyalama | Tam modda çıktı |
|---|---|---|
| A | 1 baytlık `read` / `write` | `result.A` |
| B | 128, 1024, 8192 ve 65536 baytlık `read` / `write` | `result.B-<bayt>` |
| C | `fgetc` / `fputc` | `result.C` |
| D | 128, 1024, 8192 ve 65536 baytlık `fread` / `fwrite` | `result.D-<bayt>` |

Tek yöntem modunda `-b` seçeneği B ve D için geçerlidir ve varsayılan değer
8192 bayttır. Mevcut hedef sıfırdan yazılır. Kaynağın kendisine, hard link'ine
veya kaynağa giden sembolik linke yazma girişimi reddedilir. Her başarılı koşu
bayt sayısını, `real`, `user` ve `sys` sürelerini saniye cinsinden ve
bayt-bayt karşılaştırmanın sonucunu yazar. Dahili süreler hedefi kısaltma ve
kopyalamayı kapsar. Stdio yöntemlerinde tamponun boşaltılması da bu süreye
dahildir. Karşılaştırma zaman aralığının dışında yapılır.

E4 için tek yöntemi GNU time ile ölçme örneği:

```bash
make benchmark-tool
bench="$PWD/tests/testdata/mycat_bench"
(
    set -e
    dir="$(mktemp -d)"
    trap 'rm -rf -- "$dir"' EXIT
    cd "$dir"
    dd if=/dev/zero of=source.bin bs=1M count=20 status=none
    printf '\377\000\200' >> source.bin
    for trial in 1 2 3; do
        /usr/bin/time -f 'real=%e user=%U sys=%S' \
            "$bench" -m D -b 8192 source.bin "result-$trial.bin"
        cmp source.bin "result-$trial.bin"
    done
)
```

E4 tablosu için her A/B/C/D yapılandırmasını üç kez ölçün. GNU time,
benchmark aracı başlatılırken ve doğrulama yapılırken geçen süreyi de ölçer.
Kopyalama sürelerini yöntemler arasında karşılaştırırken dahili ölçümleri kullanın.

## Otomatik Testler

```bash
make test-benchmark   # Senaryo 10, benchmark fonksiyonu üzerinden
make test             # Senaryo 10, minishell üzerinden
```

Testler `mktemp -d` ile açılan geçici dizinde ve normal kullanıcı yetkisiyle
çalışır. Senaryo 10 on çıktıyı `cmp` ile doğrular. Ayrı bir hata kontrolünde,
kaynakla aynı inode'a yazma girişiminin kaynak değişmeden reddedildiğini sınar.
Senaryo 1–9 ekip entegrasyonunda eklenecektir.

## Ekip Modül ve Branch Dağılımı

| Branch | Modül & Dosyalar | Araştırma Sorusu / Deney |
|---|---|---|
| `feature/shell-redirection` | `src/main.c`, `src/shell.c`, `include/shell.h`, `src/redirection.c`, `include/redirection.h`, `tests/fd_writer.c` | RQ1, H4, E1 |
| `feature/dir-manager` | `src/dir_manager.c`, `include/dir_manager.h` | RQ2, E2 |
| `feature/file-link-ops` | `src/inode_tracker.c`, `include/inode_tracker.h`, `src/file_ops.c`, `include/file_ops.h`, `tests/unlink_open_test.c` | RQ3, H3, E3 |
| `feature/io-benchmark` | `src/benchmark.c`, `include/benchmark.h`, `Makefile`, `tests/test_suite.sh`, `README.md` | RQ4, H1, H2, E4 |

## Bilinen Kısıtlamalar (Kapsam Dışı)

- Pipe (`|`), arka plan çalıştırma (`&`), job control ve ortam değişkeni genişletme (`$VAR`) temel gereksinimler dışındadır.
- `mydu` varsayılan olarak sembolik link hedeflerini takip etmez ve fiziksel disk blokları (`st_blocks`) yerine mantıksal dosya boyutunu (`st_size`) hesaplar.
