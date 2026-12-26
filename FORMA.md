# Kora UI 0.3.0 · Forma

Kora'nın çekirdeği yalnızca Roca kodundan ve gömülü yazı tipi verilerinden oluşur. Çizim hedefini ana uygulama sağlar. Çekirdek SDL2, OpenGL, EGL, pencere yöneticisi, libc, sistem saati veya dosya sistemi istemez. İşletim sistemi olmadan çalıştırılan örnek, x86_64 başlangıç koduyla doğrudan Roca'ya geçer.

## İlk çalıştırma

[withermen/roca](https://github.com/withermen/roca) 0.1.0 (53755b8) ile test edildi. Arşivi açıp koraui dizininde çalışın. Linux'ta GNU Make, GCC ve binutils kullanıldı.

| Komut | Sonuç |
| --- | --- |
| `make run` | Linux x86_64, X11 veya XWayland ve 24 bit TrueColor ekranında Forma'yı açar. libX11.so.6 gerekir. |
| `make test` | Paket kurulumu, metin, girdi, zaman, önceki ekranlar, CSS, yerleşim, SVG ve CPU yedeğini sınar. |
| `make cross` | Arctian x64, Arctian ARM64 ve Windows x64 çekirdekleriyle iki Arctian Forma nesnesini üretir. Tanımsız dış simge olmamasını denetler. |
| `make bare` | x86_64 için Multiboot dosyasını build/kora.elf konumunda üretir. |
| `make boot-test` | qemu-system-x86_64 üzerinde konuk işletim sistemi olmadan açılır. SVGA II komutlarını ve ekran belleğini sınar. |
| `make compare` | QEMU ekranını build/qemu.ppm olarak alır ve ana bilgisayarın çizdiği kareyle her RGB kanalını karşılaştırır. Python 3 gerekir. |
| `make window-test` | Xvfb, xauth, libXtst ve Python 3 ile yalıtılmış pencerede fare, şekil seçimi, dışa aktarım ve çıkışı sınar. |
| `make preview` ve `make video` | ImageMagick ile PNG, FFmpeg ile 24 fps MP4 üretir. Video kaydı yaklaşık 1 GB geçici alan kullanır. |

QEMU başka bir konumdaysa `QEMU=/yol/qemu-system-x86_64 make compare` kullanın. İlk kareyi QEMU penceresinde görmek için `make bare` ardından `qemu-system-x86_64 -m 128 -vga vmware -nic none -kernel build/kora.elf` çalıştırın. Bare-metal test konukta fare veya klavye sürücüsü kurmaz. Bir kare çizer, doğrular ve durur. Bu örnek QEMU PC bellek haritası içindir.

## Forma

Düğüm, Halka veya Sonsuz geometrisini seçin. Beş malzeme arasından seçim yapın. Sürgülerle kalınlığı, kıvrımı ve hızı değiştirin. Sahneyi yatay sürükleyerek döndürün. Otomatik dönüşü anahtarla kapatabilirsiniz. Sekme odağı Tab ile ilerler. Enter veya boşluk seçer. Ok tuşları sürgüleri değiştirir. Esc kapatır.

Linux sürümündeki **Dışa aktar** düğmesi mevcut çalışma klasöründe Forma-0001.bmp gibi yeni bir dosyaya tam pencereyi kaydeder. Önceki kayıtların üstüne yazmaz. Video kaydında tıklamaları belirten halkalar oynatma betiğine aittir. Video kareleri sabit zaman adımıyla üretilir. Canlı kare hızı işlemciye bağlıdır.

- examples/forma.rca arayüz, durum ve kontrol kodunu içerir.
- examples/sculpt.rca üç boyutlu eğri, derinlik tamponu ve yansımaları CPU üzerinde hesaplar.
- ports/x11.rca ile ports/file.rca yalnızca masaüstü ve dosya işlemlerine ayrılmıştır.
- bare/entry.S, bare/svga.rca ve bare/demo.rca QEMU için önyükleme, aygıt erişimi ve sınamayı içerir.
- Önceki Odak ve Piksel Atölyesi örneklerinin çevrimdışı çizim kodu da pakettedir.

## Sıfırdan yazılan bir işletim sistemine bağlama

Uygulama klasörünüzde `roca install ../koraui --local` çalıştırıp `import koraui` kullanın. Alternatif olarak paketin içinden `roca build src/lib.rca --freestanding --target arctian-x64 -o kora.o` ile çekirdek nesnesi üretin. Özel sisteminizde Roca'nın ürettiği nesne biçimini ve çağrı kurallarını destekleyen bir bağlayıcı gerekir. Bir Kora paketini içe aktaran program aynı paketin nesnesini ikinci kez bağlamamalıdır.

1. Hizalı ve yazılabilir bir u32 tamponu hazırlayın. Biçim 0xFFRRGGBB, küçük uçlu bellekte BGRA. `k_surface(&s, pixels, count, width, height, stride)` başarı döndürmelidir. Uzunluklar piksel cinsindendir. Ekran belleğiniz farklıysa arka tamponu sürücünüzle dönüştürün.
2. `k_init(&ui)` bir kez çalışır. Her girdi için `k_begin(&ui, &s, x, y, basili, tus)` çağırın, ardından kontrolleri çizip `k_end(&ui)` ile bitirin. Kimlikler sabit, pozitif ve benzersiz olmalıdır. Tuş yokken 0, odak kaybında K_CANCEL verin. Basma ve bırakmayı ayrı işleyin.
3. Hareketli bileşenlere artan milisaniye değeri verin. Sabit bir kare için zaman 0 olabilir. Yazılar NUL sonlandırmalı UTF-8 kullanır. Çizim ve girdi belleğinin yönetimi ana uygulamadadır.
4. Forma için `forma_init(&app)` bir kez çağrılır. `forma_frame(&app,&s,scratch,ms,x,y,down,key)` en az 1280 × 800 yüzey ve 1.024.000 adet i32 çalışma alanı ister. 1280 × 800 örneğinde iki alan toplam 8.192.000 bayttır. Bu ölçüler örneğe aittir. Çekirdek daha küçük yüzeylerle de çalışır.

## CSS benzeri kurallar ve Flexbox

```css
.page { display: flex; flex-direction: row; padding: 24px; gap: 20px; }
.stage { flex-grow: 1; background: #1B1B24; border-radius: 24px; }
.tools { flex-basis: 356px; flex-shrink: 0; color: #F9F8FF; font: Manrope22; }
```

`k_css(&stil, metin, ".page")` seçici adlarını tam eşleştirir. Eşleşen kurallar sırayla uygulanır. Eksik seçici veya geçersiz eşleşen bildirim false döndürür. Stili bir kez okuyup saklayın. `k_panel` arka plan, opaklık ve köşe yarıçapını kullanır. Renkler #RGB veya #RRGGBB, opaklık 0–100, ölçüler 0–32768 arası tamsayıdır. Yazı seçenekleri Inter16, Inter18, Manrope18, Manrope22 ve Manrope30.

`k_flex(&ebeveyn, &stil, &cocukStilleri[0], &kutular[0], adet)` ana ve çapraz eksenleri hesaplar. 1–1024 elemanlık gerçek dizi kapasitesi çağıranın sorumluluğundadır. Satır ve sütun, gap, padding, flex-basis, flex-grow, flex-shrink, cross-size, justify-content (flex-start, center, flex-end, space-between) ve align-items (flex-start, center, flex-end, stretch) desteklenir. İç içe yerleşim için çıkan kutuları ebeveyn olarak yeniden geçin. Taşma halinde false döner. Çok satıra sarma, CSS kalıtımı, yüzdeli ölçüler ve tarayıcı modeli yoktur.

## SVG simgeleri

```roca
let icon = "<svg viewBox='0 0 24 24'><path d='M3 12 L10 19 L21 5' fill='none' stroke='currentColor' stroke-width='2'/></svg>"
k_svg(&s, icon, 20, 20, 32, 32, 0xB7A3FF)
```

Küçük, uygulamaya gömülü simgeler için viewBox, kendini kapatan rect, circle ve path öğeleri desteklenir. Her path tek kontur ve en çok 256 nokta içerir. Mutlak M, L, H, V, Q ve Z komutları kullanılabilir. Q eğrileri 16 parçaya ayrılır. Çoklu kontur için ayrı path kullanın. Dolgu çift-tek kuralını kullanır. Dolgu ve çizgi renklerini doğrudan öğede belirtin. Dikdörtgenlerde yalnızca dolgu vardır. Koordinatlar hedef ölçeğine ayrı eksenlerde gerilir. Bu işlev tam bir SVG/XML motoru değildir. Harici kaynak, betik, stil sayfası, dönüşüm ve filtre işlemez. Başarısız olursa daha önce çizdiği öğeler kalabilir.

## 2B hızlandırma

`k_clear_rect` ve `k_copy_rect` çağrılarında ikinci parametre null ise CPU kullanılır. KAccel bağlandığında caps 1 doldurma, 2 kopyalama ve 3 iki işlemi temsil eder. send işlevine ctx, u32 komut sözcükleri ve sözcük sayısı verilir. Doldurma sırası 2, renk, x, y, w, h. Kopyalama sırası 3, sx, sy, dx, dy, w, h. Bağlı yüzey aynı aygıta ait olmalıdır. Geri dönüş 1 ise işlem aygıtta tamamlanmıştır. 0 desteğin bulunmadığını belirtir ve CPU devralır. -1 geçersiz alan veya aygıt hatasıdır. Olası kısmi yazma nedeniyle -1 sonrasında komut yinelenmez.

Bare-metal örneğinde SVGA II FIFO üzerinden iki komutun sonucu sanal ekran belleğinden okunur. Ardından Forma CPU'da çizilip ekrana aktarılır. Hızlandırma bu iki işleme özeldir. Fiziksel GPU hız testi veya genel 3B donanım sürücüsü içermez. Farklı aygıtlar için KAccel uygulaması ekleyin veya CPU yolunu kullanın.

Protokol başvuruları [SVGA arayüzü](https://github.com/prepare/vmware-svga/blob/master/doc/svga_interface.txt) ve [QEMU aygıt modeli](https://github.com/qemu/qemu/blob/v10.0.0/hw/display/vmware_vga.c).

## Yazı ve efektler

Inter ve Manrope maskeleri src/atlas.rca içine gömülüdür. Lisanslar licenses dizinindedir. Yeniden dağıtımda her iki lisansı da taşıyın. Kora'yı çalıştırmak için font dosyaları veya Python gerekmez. İsteğe bağlı maske üretimi için tools/pack_fonts.py kullanılır. k_label, k_center ve k_width Türkçe ve temel Latin karakterlerini destekler. k_fill, k_shadow, k_blur, k_glass, k_switch ve k_animate kullanılabilir. Tam kapsamlı Unicode şekillendirme yoktur.

Çalıştırma sınamaları Linux x86_64 ve QEMU PC'de yapıldı. Windows x64 ve ARM64 için nesne üretimi ve dış simge kontrolü yapıldı. Bu iki hedefte fiziksel çalıştırma doğrulanmadı.
