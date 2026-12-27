# Beş not uygulamasının karşılaştırması

27 Aralık 2026 tarihinde aynı Linux x86-64 ortamında 800 × 500 boyutlu bir not uygulamasını beş farklı araçla çalıştırdık. Her uygulamada ilk ısınma turunu dışarıda bıraktık. Tablo altı açılış ve 144 tuş örneğinin medyanlarını ve tuş gecikmesinin 95. yüzdelik değerini gösteriyor.

| Uygulama | İlk gösterge (ms) | PSS (MiB) | Tuş (ms) | Tuş p95 (ms) | Boşta CPU (%) |
|---|---:|---:|---:|---:|---:|
| Kora UI 0.7.0 | 6,599 | 2,564 | 0,900 | 4,149 | 0,000 |
| Electron 45.8.2 | 258,213 | 212,351 | 3,331 | 13,546 | 0,749 |
| Qt Widgets 5.15.15 | 68,418 | 36,692 | 0,946 | 5,917 | 0,000 |
| Flutter 3.50.4 | 234,862 | 192,466 | 23,630 | 40,587 | 0,000 |
| Tauri 2.13.1 | 538,246 | 202,140 | 20,605 | 30,384 | 0,249 |

Bu örnekte Kora'nın ilk gösterge süresi Electron'a göre %97,4, süreç ağacının PSS değeri %98,8 daha düşüktü. Kora ve Qt arasındaki küçük tuş gecikmesi farkı bu ölçümle güvenilir şekilde sıralanamaz. Sıfır görünen CPU değerleri ölçüm çözünürlüğünün altında kalabilir.

Kora örneği X11'e yalnızca değişen bölgeleri gönderiyor. GTK hizmetleri ve 3B sahne devrede değil. Sonuçlar tüm masaüstü uygulamalarına, QEMU'ya veya fiziksel GPU performansına genellenemez.

[Ham ölçümler](five.json) · [Ölçüm kodu](measure.py) · [Kora](note.rca) · [Electron](electron/index.html) · [Qt](qt.cpp) · [Flutter](flutter/lib/main.dart) · [Tauri](tauri)

## Ölçüm yöntemi

- Tüm pencereler 1500 × 960 çözünürlüklü 24 bit Xvfb ekranında TCP üzerinden çalıştı. Pencere yöneticisi yoktu. Fiziksel GPU olmadan Mesa yazılım yolu ve Electron için `--disable-gpu --disable-dev-shm-usage` seçildi. Flutter Impeller ve Tauri WebKitGTK kendi çalışma katmanlarını içerir. Kora OpenGL veya Vulkan kullanmadı.
- Uygulamalar ayrı ayrı başlatıldı. Her turda sıra tersine çevrildi. İlk süre, süreç başlatma isteğinden (710, 52) koordinatındaki mor gösterge okunana kadar geçen zamandır. Soğuk disk başlangıcını veya tüm uygulamanın kullanıma hazır olmasını ölçmez.
- XTest ile a'dan x'e kadar 24 tuş gönderildi. Uygulamalar metni güncelleyip gösterge rengini mor ve yeşil arasında değiştirdi. Her tuşun ardından renk değişimi beklendi. Okumalar arasında 0,5 ms bekleme ve X11 iletişim süresi var. Fiziksel ekran gecikmesi ölçülmedi.
- Süreç ve yaşayan alt süreçlerin Linux `smaps_rollup` dosyalarındaki PSS değerleri toplandı. PSS paylaşılan sayfaları orantılı sayar. Xvfb, dış sistem hizmetleri ve GPU belleği hariçtir. Boşta CPU, iki saniye boyunca süreç ağacındaki kullanıcı ve çekirdek zamanının tek mantıksal işlemciye oranıdır.
- Yazı tipleri ve çizim stratejileri değişir. Kora ve Qt yalnızca değişen alanları yeniler. Tauri, Electron'la aynı yerel HTML dosyasını çalıştırır. Flutter Dart AOT ve küçük bir GTK başlatıcısı kullanır. Bu çalıştırmada pub TLS hatası nedeniyle paketler SDK sürümlerine göre yerel yapılandırıldı ve SDK'nın AOT araçları doğrudan kullanıldı.
- Kora not programının dosyası 812.216 bayttı. Paylaşılan sistem kütüphaneleri bu boyuta dahil değil. 3 ms açılış, 2 MiB PSS, 500 KiB dosya ve 0,5 ms tuş gecikmesi hedeflerine bu yapılandırmada ulaşılmadı.

## Yeniden çalıştırma

Roca, GCC, X11, Qt5Widgets, GTK 3, WebKitGTK 4.1 geliştirme paketleri, Rust/Cargo, Flutter Linux SDK, Electron, Xvfb, XTest, Python ve psutil kurulu olmalı. Depo kökünden çalıştırın.

```sh
sh bench/build-five.sh
FIVE=1 BENCH_CPU=1 LIBGL_ALWAYS_SOFTWARE=1 ELECTRON=/path/to/electron xvfb-run -a -s '-screen 0 1500x960x24' python3 bench/measure.py
```

Sonuçlar `build/results.json` dosyasına yazılır. Standart xvfb-run yerel soket kullanabilir. Özellikle milisaniyenin altındaki farklar ortama bağlıdır.

---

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
