# Kora UI 0.6.0 ve Electron 45.8.2 ölçümleri

27 Aralık 2026 tarihinde Linux x86-64 üzerinde çalıştırıldı. [Notlar ham verileri](default.json) ve [Katalog ham verileri](catalog.json) uygulama başına altı tur ve 144 tuş gecikmesi içerir. Her iki deneyde de ilk ısınma turu dışarıda bırakıldı. İki uygulama aynı anda çalıştırılmadı. Sıra her turda değişti.

| İş yükü | Ölçüm | Kora | Electron |
| --- | --- | ---: | ---: |
| Notlar | Açılış | 3,938 ms | 205,993 ms |
| Notlar | Tuş → gösterge | 0,854 ms | 2,711 ms |
| Notlar | Tuş → gösterge p95 | 2,266 ms | 7,666 ms |
| Notlar | Toplam PSS | 2,441 MiB | 241,822 MiB |
| Katalog | Açılış | 4,244 ms | 211,906 ms |
| Katalog | Tuş → gösterge | 0,974 ms | 3,955 ms |
| Katalog | Tuş → gösterge p95 | 2,994 ms | 6,560 ms |
| Katalog | Toplam PSS | 3,887 MiB | 246,103 MiB |

Her satırda p95 belirtilmedikçe medyan raporlanır. İki testte de medyan süreç sayısı Kora için 1, Electron için 7 oldu. Ayrı oturumların açılış süreleri arasında sistem yükünden kaynaklanan değişkenlik vardır.

## İş yükleri

- [Notlar](note.rca) ve [HTML karşılığı](electron/index.html) boş bir metin alanı, başlık ve her tuşta renk değiştiren bir durum işareti gösterir. Her açılışta 24 harf girilir. Kora yalnız iki değişen alanı aktarır. Electron yenileme kararını Chromium'a bırakır.
- [Katalog](catalog.rca) ve [HTML karşılığı](electron/catalog.html) aynı yerel 1.600.000 baytlık veri dosyasını yükler. Her birinin 16 bayt olduğu 100.000 satır bulunur. Her harf yeni bir ilk harf filtresi uygular. İki program da tamamını tarar, eşleşme sayısını kontrol eder ve ilk 12 sonucu gösterir. Kora her defasında 800 × 500 piksel aktarır. Electron bir metin düğümünü ve bir durum işaretini değiştirir. Bu iş yükü 100.000 görünür bileşen veya tam bir üretim uygulaması içermez.

## Nasıl ölçüldü

Sanal Xvfb ekranı 1500 × 960, 24 bit. Uygulamalar kenarlıksız 800 × 500 pencereler açar. Electron varsayılan grafik ayarlarını, test başına tek bir geçici profili ve sandbox etkin renderer'ı kullanır. Kora Roca ve Xlib ile çalışır. Dosyalar yereldir. Bu ortamda fiziksel GPU ve D-Bus hizmetleri yoktu. Electron bazı hizmetler için uyarı verdi. Xvfb'ye erişim yerel TCP üzerinden yapıldı.

Başlatma süresi süreç oluşturulmadan önce başlar ve ilk mor gösterge pikseli XGetImage ile görüldüğünde biter. Girdi gecikmesi XTest ile tuş gönderiminden renk değişimi gözlenene kadardır. Yaklaşık 0,5 ms aralıkla örneklenir. p95 sıralı dizinin sıfır tabanlı floor(0,95 × N) indisidir. Bu yöntem bütün karenin ekrana ulaşma süresini veya fiziksel ekran gecikmesini ölçmez.

Bellek, son tuştan 450 ms sonra ana süreç ve o sırada yaşayan alt süreçlerin /proc/PID/smaps_rollup içindeki PSS değerleri toplanarak ölçülür. Ortak sayfalar süreçlere orantılı dağıtılır. Tepe bellek, X sunucusu, GPU belleği, ayrılmış süreçler ve QEMU dahil değildir. Görsel ayrıntılar, çalışma zamanı ve platformların sunduğu hizmetler farklıdır.

## Boşta çalışma

[Doğrudan derlenen pencere](../examples/direct.rca) için ayrı bir ölçüm yaptık. 773.320 baytlık program bir saniye bekledikten sonra beş kez birer saniye izlendi. Her örnekte 2,016 MiB PSS kaydedildi. Süreç CPU sayacı ölçüm çözünürlüğünde ilerlemedi. X sunucusu hariçtir. [Ham örnekler](idle.json) ve [izleyici](../tools/monitor.py) depodadır. Bu değerler QEMU sanal makinesine ait değildir.

## Tekrarlama

Roca 0.1.0, GCC, Python 3, psutil, Xvfb, xauth, libXtst, libX11 ve [Electron 45.8.2](https://github.com/electron/electron/releases/tag/v45.8.2) gerekir. Depo kökünde çalıştırın.

```sh
export ELECTRON=/tam/yol/electron
make benchmark
make bench-large
make idle-test
```

Yeni çıktılar `build/results.json` ve `build/catalog.json` dosyalarına yazılır. [Ölçüm kodu](measure.py) varsayılan olarak altı tur uygular. `REPEATS=20 make bench-large` ile daha fazla tur alınabilir. Yalıtılmış bir test ekranı kullanın. Karşılaştırmayı kendi makinenizde ve hedeflediğiniz uygulama yükünde tekrarlayın.
