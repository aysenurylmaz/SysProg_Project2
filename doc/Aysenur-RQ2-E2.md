# Deney E2 ve RQ2 Analizi — Dizin Gezintisi (`dir_manager`)

**Sorumlu:** Ayşenur Yılmaz (`feature/dir-manager`)

## 1. Araştırma Sorusu (RQ2)

> **RQ2:** Dizin ağacındaki dosya sayısı ve dizin derinliği arttıkça gezinme (traversal) davranışı nasıl değişir?

- **Bağımsız Değişkenler:** Toplam regular dosya sayısı ($N \in \{100, 1000, 5000, 20000\}$), dizin ağacı derinliği ($D \in \{2, 10, 50, 200\}$) ve erişim izni olmayan (`chmod 000`) alt dizin varlığı.
- **Ölçülen Çıktılar:** Gezinme süresi (`real`, `user`, `sys` — ms cinsinden, 3 tekrar ve ortalama), tespit edilen toplam dosya/dizin sayısı, mantıksal boyut doğruluğu (`st_size`) ve hata sayısı.

## 2. Deney Ortamı ve Sabit Tutulan Koşullar

- **İşletim Sistemi:** Ubuntu 26.04 LTS — WSL2 (`Linux 6.18.33.2-microsoft-standard-WSL2 x86_64`)
- **Donanım:** 13th Gen Intel(R) Core(TM) i7-13700H, 7.6 GiB RAM
- **Dosya Sistemi:** `/tmp` üzerinde `tmpfs` (tüm senaryolar aynı dosya sisteminde, sıcak önbellek koşulunda)
- **Derleyici ve Bayraklar:** `gcc 15.2.0`, `-Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L`
- **Test Verisi:** Her regular dosya sabit **100 bayt**; her yapılandırmada 1 ısınma turunun ardından **3 tekrarlı** ölçüm alınmıştır.
- **Kaynak Yönetimi:** `mydu` her adımda mevcut dizinin alt dizin yollarını yığına ekleyip `closedir()` ile kapattıktan sonra diğer dizine geçer; dolayısıyla 200 derinlikte dahi aynı anda **en fazla 1 adet `DIR*`** akışı açıktır (`ulimit -n 32` altında 121 derinlikli testle ayrıca doğrulanmıştır).

## 3. Ölçüm Sonuçları (Tablo E2)

| Eksen | Senaryo | Dosya | Dizin | Derinlik | Hata | Tekrar 1 (ms) | Tekrar 2 (ms) | Tekrar 3 (ms) | Ortalama Real (ms) | Ort. User / Sys (ms) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Dosya Sayısı | N=100, D=2 | 100 | 11 | 2 | 0 | 0.979 | 0.920 | 0.949 | **0.949** | 0.677 / 0.000 |
| Dosya Sayısı | N=1.000, D=2 | 1000 | 11 | 2 | 0 | 1.691 | 1.683 | 1.634 | **1.669** | 0.966 / 0.486 |
| Dosya Sayısı | N=5.000, D=2 | 5000 | 21 | 2 | 0 | 5.314 | 4.868 | 5.896 | **5.359** | 2.660 / 2.470 |
| Dosya Sayısı | N=20.000, D=2 | 20000 | 51 | 2 | 0 | 32.897 | 32.243 | 37.210 | **34.117** | 5.152 / 28.678 |
| Dizin Derinliği | N=1.000, D=10 | 1000 | 10 | 10 | 0 | 2.237 | 3.201 | 2.311 | **2.583** | 1.320 / 0.977 |
| Dizin Derinliği | N=1.000, D=50 | 1000 | 50 | 50 | 0 | 4.666 | 3.588 | 3.793 | **4.016** | 0.000 / 3.569 |
| Dizin Derinliği | N=1.000, D=200 | 1000 | 200 | 200 | 0 | 12.261 | 9.228 | 10.717 | **10.735** | 0.982 / 9.340 |
| Hata Dayanıklılığı | N=1.000 + 5 erişimsiz dizin | 1000 | 11 | 2 | 5 | 3.221 | 3.204 | 2.886 | **3.104** | 0.915 / 1.756 |

![Deney E2 Grafiği](E2-traversal-chart.svg)

*Şekil E2. Sol panelde sabit derinlikte ($D=2$) dosya sayısı artışının, sağ panelde sabit dosya sayısında ($N=1.000$) dizin derinliği artışının ortalama gezinme süresine (`real`, ms) etkisi.*

## 4. Teknik Yorum ve Bulgular

1. **Dosya Sayısı Ölçeklemesi ($D=2$ sabit):** Dosya sayısı 100'den 20.000'e (200 kat) çıktığında ortalama gezinme süresi **0.949 ms**'den **34.117 ms**'ye (~36 kat) yükselmiştir. Küçük $N$ değerlerinde süreç başlatma maliyeti (~0.8 ms) baskınken, büyük $N$ değerlerinde süre dosya sayısıyla yaklaşık doğrusal ($O(N)$) büyümektedir. $N=20.000$ koşusunda sürenin büyük kısmı çekirdek zamanında (`sys` = 28.678 ms, `user` = 5.152 ms) geçmiştir; bunun temel sebebi her girdi için yapılan `lstat()` ve `readdir()` (`getdents64`) sistem çağrılarıdır.
2. **Dizin Derinliği Etkisi ($N=1.000$ sabit):** Dosya sayısı 1.000'de sabit tutulmasına rağmen derinlik $D=2$'den $D=200$'e çıktığında ortalama süre **1.669 ms**'den **10.735 ms**'ye (~6.4 kat) artmıştır. Bunun iki teknik nedeni vardır:
   - Ziyaret edilen dizin sayısının 11'den 200'e çıkması (`opendir`/`closedir` çağrı artışı),
   - `lstat()` çağrılarına tam yol (full path) verilmesi nedeniyle derin seviyelerde çekirdek VFS yol çözümlemesinin her dosya için onlarca/yüzlerce dizin bileşenini yürümesi ($O(N \cdot D)$ yol çözümleme maliyeti).
   - Buna karşın iteratif yığın tasarımı sayesinde `DIR*` akış sayısı 1 ile sınırlandığından $D=200$ derinlikte **sıfır `EMFILE` hatası** (`errors=0`) ile doğru toplam boyut (100.000 bayt) elde edilmiştir.
3. **Hata Dayanıklılığı (`N=1.000 + 5 erişimsiz dizin`):** `chmod 000` ile kapatılan 5 alt dizinin tamamı ilgili yol bilgisiyle `stderr` üzerinden raporlanmış (`errors=5`), ancak gezinme durmamış ve erişilebilir 1.000 dosyanın tamamı eksiksiz toplanmıştır (`100.000 bytes`, ortalama **3.104 ms**).
4. **Kısıtlamalar:** Ölçümler bellek-tabanlı `tmpfs` (WSL2) üzerinde sıcak önbellek altında yapılmıştır; fiziksel SSD/HDD üzerinde soğuk önbellek koşullarında disk erişim gecikmesi mutlak süreleri artıracaktır.
