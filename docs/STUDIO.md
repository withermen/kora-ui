# Kora Studio 0.8.0

[Örnek kaynak kodu](../examples/lab.rca) · [Video](media/v8/Kora-UI-0.8-Studio.mp4) · [Arctian ekran görüntüsü](media/v8/arctian-1024.png)

## Roca ile çalıştırma

Kora kaynak ağacının kökünde Linux X11 için örneği derleyin. Roca 0.1.0 ve GCC kullanılabilir olmalı.

```sh
roca build examples/lab_app.rca -o studio
./studio
```

Özellikler panelinde şekli, rengi ve kalınlığı değiştirin. Krom kaplamayı açın, otomatik dönüşü kapatıp modeli sürükleyin. Roca kodu sekmesi seçili satırları gösterir. `make studio-video` aynı bileşenlere kayıtlı işaretçi olaylarını gönderir, kareleri Kora'da çizer ve FFmpeg ile 22 saniyelik video üretir. Ham kareler için yaklaşık 3,5 GB boş alan gerekir. 30 fps video zaman çizelgesidir. Canlı performans ölçümü yapılmadı.

## Çizim motoru

`src/studio3d.rca` içinde `k_tube` kapalı eğri boyunca halkalar üretir. 144 halka, halka başına 32 köşe, toplam 9.216 üçgen kullanılır. Z eksenine tam paralel veya uzunluğu sıfır teğetler reddedilir. İndisler döngünün sonunu başına bağlar. `k_matcap` kamera uzayında normal yönüne göre renk ve yansıma seçen bir doku üretir. Bu, ortam yansımasını taklit eden bir malzeme tekniğidir. Işın izleme yapılmaz. CPU yolu perspektif düzeltme ve 4x MSAA kullanır.

## Arctian

Port, [Arctian OS 2824032](https://github.com/withermen/Arctian-OS/tree/282403272518cf1e9dc5addc5d730b6866052553) kaynak ağacına göre hazırlandı. Kora'nın çekirdeği Roca'da kalır. Arctian'a özgü PCI, bellek, saat ve görüntü işlevlerini yalnızca [bağdaştırıcı](../ports/arctian/studio.c) çağırır. Freestanding C sürücüsü x86-64 ve Gen7 içindir. Linux, i915, Mesa, Vulkan, OpenGL ve libc bağlanmaz.

Kora kökünden, Arctian'ın ayrı ve temiz bir kopyasıyla çalışın. `arctian-install` yerel Arctian kopyasında Makefile, kernel_plus/init.c ve gpu_intel.c dosyalarını [yamayla](../ports/arctian/Arctian.patch) değiştirir. Derlenen nesne, iki başlık ve bağdaştırıcıyı kernel_plus/kora altına kopyalar. Mevcut bir kora klasörünün üzerine yazmaz.

```sh
make studio-test ivb-test
make arctian-install ARCTIAN=../Arctian-OS
make -C ../Arctian-OS kernel_plus
```

Arctian'ın normal paketleme araçlarıyla imajı oluşturun. Bu port çekirdeğin açılışında üç örnek kare gösterir ve denetimi Arctian'a verir. Arctian masaüstüne kalıcı uygulama kurmaz. PCI kimliği 8086:0166 veya 8086:0162 için Gen7 sınıflandırması eklenir ve eski BCS denemesi atlanır. Varsayılan kurulumda Kora RCS yazma kodunu çağırmaz.

### Kendi uygulamanızda

[Arayüz](../ports/arctian_lab.h) örnekteki Roca nesnesine erişim verir. Sadece framebuffer kullanmak için aşağıdaki nesne yeterlidir.

```sh
roca build ports/arctian_lab.rca --freestanding --target arctian-x64 -o lab.o
nm -u lab.o
```

Bir örnek için `kora_lab_bytes()` kadar en az 8 bayta hizalı kalıcı bellek ve ayrı 32 bit görüntü tamponu ayırın. Başlangıçta `kora_lab_start(work, bytes)` çağırın. Kesme işleyicisinin dışında zaman, fare ve klavye girdilerini iletin.

```c
int rc = kora_lab_present(work, back, 1024*768, 1024, 768,
                          monotonic_ms, mouse_x, mouse_y, left_down, key);
```

Sıfır başarı anlamına gelir. Satır dolgusu olan tamponlarda doğrudan `kora_lab_tick` kullanın. Olay dizisindeki sıra genişlik, yükseklik, piksel cinsinden satır uzunluğu, milisaniye, fare x ve y, sol tuş durumu ve tuş kodudur. Çıktı 0xffRRGGBB biçimindedir. Fiziksel ekranın kanal sırasını Arctian'ın sunum işlevi yönetir.

## Intel Gen7

**Durum deneysel.** Fiziksel HD 4000 üzerinde henüz denenmedi. Bu yol yalnızca Studio'nun dokulu üçgenlerine yöneliktir. Sistemin tamamını hızlandırmaz. Veri yolu, güç yönetimi ve bellek eşleme hataları sistemi kilitleyebilir. Kartı başka bir sürücüyle paylaşmayın. Sürücü sıfırlama ve uyku dönüşü desteklenmiyor.

- `drivers/ivb/device.c` yalnızca tek sahipli, etkin olmayan ve boş bir render halkasında çalışır. BAR0, forcewake, GGTT, durum sayfası ve RCS kayıtlarını kullanır. Güvenilir ana sistemin kesintisiz sahiplik, sabitlenmiş sayfalar ve doğru DMA adresleri sunması gerekir.
- Arctian örneği DMA için fiziksel adresle bire bir eşleme varsayar. GGTT'de 0x20000000 konumundan başlayan 0x740000 baytlık alan yalnızca Kora'ya ayrılmış olmalıdır. Girdilerin tamamı sıfır değilse deneme reddedilir. Arctian bağdaştırıcısı IOMMU yapılandırmaz ve küresel bir bellek ayırıcısından bu aralığı kiralamaz. Sahipliği garanti edemiyorsanız varsayılan CPU yolunu kullanın.
- `drivers/ivb/commands.c` 3DSTATE paketlerini, yüzeyleri ve SIMD16 piksel programını hazırlar. Uygulama GPU komut tamponu veremez. CPU geometri, projeksiyon, indis açma ve MatCap dokusunu hazırlar. GPU'ya tek örnekli üçgen rasterizasyonu, D32_FLOAT derinlik karşılaştırması ve 256 × 256 dokudan renk örnekleme gönderilir. Sonuç CPU ile arayüze birleştirilir. Görünüm sınırlarının dışındaki geometri ve desteklenmeyen girdiler CPU yoluna gider.
- `drivers/intel_geometry.rca` ayrı bir Gen7 ve Gen9 paket denemesidir. Bu dosyadaki PCI listesi donanım destek listesi değildir.
- Sürücü etkinleşmeden önce iki dokulu üçgeni 64 × 64 alana önce yakın, sonra uzak sırada çizer. Tamamlanma sayacı, halkanın boşalması, ortak piksel, uzak üçgen ve arka plan doğrulanmalıdır. Zaman aşımında gönderim durur ve DMA belleği yeniden başlatmaya kadar ayrılmış kalır. İşlemci çalışmaya devam edebiliyorsa kare CPU ile çizilir.

### Fiziksel kartta doğrulama

Yalnızca yukarıdaki koşulların sağlandığı ayrılmış geliştirme makinesinde, kurtarma için ayrı bir önyükleme seçeneği varken deneyin. `KORA_IVB=1` tek sahiplik ve doğrudan DMA koşullarını **sizin doğruladığınızı** belirtir. Arctian imajını aynı seçenekle derleyin. Tek bir açılışın seri çıktısını kaydedin.

```sh
make -C ../Arctian-OS pack KORA_IVB=1
python3 ports/arctian/check_boot.py ivb serial.log
```

Başarı için `probe=8`, üç karede `backend=IVB`, artan `draws=1/2/3`, temiz kapanış ve masaüstüne geçiş gerekir. Ekrandaki modeli de gözle doğrulayın. Bu araç yalnızca günlüğü denetler. `backend=CPU` GPU kanıtı sayılmaz.

| Durum | Anlamı |
| --- | --- |
| 0 | Kapalı |
| 1, 2 | Destek dışı veya meşgul |
| 3, 4, 5 | Adresleme, uyandırma veya halka kurulum hatası |
| 6 | Tamamlanma veya güvenli kapatma doğrulanamadı |
| 7 | Piksel testi başarısız |
| 8 | Sürücünün açılış testi geçti |
| 9 | Gönderim hazırlığı başarısız |

## Test kapsamı

`make ivb-test` paket uzunlukları, geçersiz adresler, dolu sayfalar, yanlış pikseller, eski tamamlanma değeri, halka başına dönüş, Roca sahne çağrısı ve zaman aşımını test eder. Sahte MMIO aygıtı sınama piksellerini kendisi yazar. Intel programını yürütmez. `make arctian-core` birleşik nesnede çözülemeyen simge olmadığını kontrol eder.

Arctian 1.5.1'in geçici test kopyasında yerel GCC ile `make pack DEBUG=1 CC='gcc -U__linux__' KORA_IVB=1` kullanıldı. Linux'a özel simgeler nedeniyle bağlanamayan desktop/apps/browser ve desktop/apps/blockblast yalnızca test imajından çıkarıldı. İkinci testte vesa.h içindeki varsayılan çözünürlük 1024 × 768 yapıldı. Bu üç değişiklik kurulum yamasında yoktur. Paketleme hatası yaşayanlar çekirdek bağlantısını tek başına `make kernel_plus` ile sınayabilir.

| QEMU x86-64, 1 GiB RAM, Bochs 1234:1111 | Sonuç |
| --- | --- |
| 1280 × 720, CPU max, Intel denemesi açık | 3 CPU karesi, masaüstüne geçiş |
| 1024 × 768, CPU IvyBridge, Intel denemesi açık | 3 CPU karesi, masaüstüne geçiş |
| 1024 × 768, CPU IvyBridge, Intel denemesi kapalı | 3 CPU karesi, masaüstüne geçiş |

QEMU TCG, IvyBridge modelinin TSC deadline özelliğini sağlamadı. Bu testler fiziksel Intel GPU yürütmesini veya performansını ölçmez. QEMU günlüklerini `python3 ports/arctian/check_boot.py cpu serial.log` ile sınayabilirsiniz.

## Kaynak ve lisans

- Paket düzenleri için Intel Ivy Bridge PRM ve [Gen7 XML](https://github.com/grate-driver/mesa/blob/master/src/intel/genxml/gen7.xml) kullanıldı. Piksel programı ve durum kurulumu [intel-gpu-tools rendercopy_gen7.c](https://github.com/tiagovignatti/intel-gpu-tools/blob/master/lib/rendercopy_gen7.c) temel alınarak uyarlandı. [Lisans bildirimleri](../licenses/IGT-COPYING).
- Arctian OS — Copyright 2026 Arctian Developers. [Arctian OS](https://github.com/withermen/Arctian-OS), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Yama açılış, Intel GPU sınıflandırması ve derleme kurallarını değiştirir.
