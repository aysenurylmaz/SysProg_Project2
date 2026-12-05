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

Derleme bayrakları: `-Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L` (sıfır açıklanmamış uyarı).

## Desteklenen Komutlar ve Yönlendirmeler

- **Harici komutlar:** `fork()`, `execvp()`, `waitpid()` ile yürütme; tek (`'...'`) ve çift (`"..."`) tırnak desteği
- **Yönlendirmeler (soldan sağa):** `>`, `>>`, `<`, `2>`, `2>&1`, `N>` (ör. `3>`, `9>`)
- **Dizin analizi:**
  - `myls -F [directory]` (`/` dizin, `@` sembolik link, `*` çalıştırılabilir dosya)
  - `mydu [-n] [directory]` (toplam mantıksal boyut `st_size`, byte + KiB/MiB; `-n` hard-link takibini kapatır)
- **Dosya & link işlemleri:** `mylink`, `mysymlink`, `myreadlink`, `mychmod`, `myumask`, `myunlink`
- **I/O Benchmark:** `mycat_bench` (A: 1B syscall, B: buffered syscall, C: `fgetc`/`fputc`, D: `fread`/`fwrite`)

## Otomatik Testler

```bash
make all test-helpers
chmod +x tests/test_suite.sh
./tests/test_suite.sh
```

> **Not:** Testler `mktemp -d` ile geçici dizinde çalışır, root yetkisi gerektirmez ve hiçbir testte kaynak ile hedef olarak aynı dosya kullanılmaz.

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
