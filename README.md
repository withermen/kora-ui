# Kora UI 0.5.0

**Roca ile taşınabilir kullanıcı arayüzleri.** Kora piksel tamponuna doğrudan çizer. Çekirdek sistem çağrısı, tarayıcı motoru, SDL2, OpenGL veya Vulkan gerektirmez. Bu depoda işletim sistemsiz x86-64 masaüstü, Linux için canlı geliştirme aracı ve iki karşılaştırma uygulaması var.

![Kora Studio’da renkli üç boyutlu düğüm ve Türkçe notlar](docs/media/studio.png)

[QEMU masaüstü videosu](docs/media/Kora-Studio.mp4) · [Canlı kod yenileme videosu](docs/media/Hot-Reload.mp4) · [Uygulama geliştirme rehberi](docs/PORTING.md) · [Ham ölçümler](bench/README.md)

## QEMU'da hemen dene

```sh
git clone https://github.com/withermen/kora-ui.git
cd kora-ui
qemu-system-x86_64 -m 32 -vga none -device virtio-gpu-pci -nic none -no-reboot -kernel prebuilt/desktop.elf
```

Hazır ELF, QEMU 10.0.13 üzerinde test edildi. Ayrılan 32 MiB konuk belleğidir. Açılan pencereye tıklayın. Başlıktan sürükleyerek pencereleri taşıyın, modeli sürükleyerek döndürün veya alttaki üç renkten birini seçin.

| Girdi | İşlev |
| --- | --- |
| F1, F2 | Düğüm, Notlar |
| F3 | Duvar kâğıdını değiştirir |
| F4 | US ve kısmi Türkçe Q harf eşlemesini değiştirir |
| Tab, Esc | Pencere değiştirir veya kapatır |
| Sol, sağ, boşluk | Modeli döndürür veya rengini değiştirir |
| Enter, sol, sağ, Backspace, Delete | Satır ekler, imleci taşır, metni düzenler |
| Sol Ctrl+A, sol Ctrl+Z | Tümünü seçer veya son değişikliği geri alır |

Notlar oturum belleğinde saklanır. Demo PS/2 olayları alır ve değişen bölgeleri ekrana aktarır. Videoda QMP ile verilen girdilerin gerçek QEMU ekran kareleri 12 fps ile yeniden oynatılır. Canlı kare hızı ölçülmemiştir.

<details>
<summary>İkinci tema ve taşınmış Notlar penceresi</summary>

![Sıcak tema](docs/media/warm.png)

</details>

## Electron karşısında nerede avantaj sağladı?

Kora örnekleri uygulama mantığını ve çizimi aynı yerel süreçte çalıştırdı. Basit bir not alanında sadece değişen bölgeleri aktardık. İkinci deneyde iki program da her tuşta 100.000 kaydı taradı. Her iki deneyde de Kora daha erken ilk görüntü verdi, tuşlara daha hızlı tepki verdi ve daha az bellek kullandı.

| Linux / Xvfb üzerinde medyan | Kora UI 0.5.0 | Electron 45.8.2 |
| --- | ---: | ---: |
| Notlar · ilk gösterge | **9,80 ms** | 468,40 ms |
| Notlar · toplam PSS | **2,42 MiB** | 233,27 MiB |
| Notlar · tuş tepkisi | **0,90 ms** | 3,19 ms |
| Katalog · ilk gösterge | **7,14 ms** | 455,22 ms |
| Katalog · toplam PSS | **3,91 MiB** | 237,60 MiB |
| Katalog · tuş tepkisi | **2,12 ms** | 6,50 ms |

Katalog testinde süreç ağacının bellek payı yaklaşık **%98,4 daha düşük** çıktı. Uygulama başına altı açılış ve 144 tuş örneği ölçüldü. Bu iki yerel iş yükü tüm Electron uygulamalarını temsil etmez. Electron'un DOM, web API'leri ve süreç yalıtımı gibi özelliklerinin Kora'da birebir karşılığı yoktur. [Ölçüm yöntemini, p95 değerlerini ve kaynakları inceleyin](bench/README.md).

## Yeni uygulama

[withermen/roca](https://github.com/withermen/roca) 0.1.0 (53755b8) derleyicisini PATH'e ekleyin. Linux x86-64 şablonu için Python 3, GCC ve X11 geliştirme başlıkları gerekir.

```sh
export PATH="$PWD:$PATH"
kora create ../ornek
cd ../ornek
kora dev
# Düzenlemek için app.rca dosyasını açın. Üretim derlemesi için
kora build
./build/app
```

Şablon tıklamayla durum değiştiren iki bileşen içerir. Kod yenileme aynı pencere ve uyumlu model verilerini korur. [API ve platform ayrıntıları](docs/PORTING.md) içinde görüntü tamponu, sinyaller, metin ve sürücü örnekleri var.

## Kaynak haritası

| Dizin | İçerik |
| --- | --- |
| [src](src) | Roca çekirdeği, stil, Flexbox, SVG alt kümeleri, tipografi, animasyon, UTF-8 editör, reaktif bileşenler ve 3B |
| [drivers](drivers) | Doğrudan PCI VirtIO-GPU sürücüsü |
| [bare](bare) | x86-64 açılış, PS/2, masaüstü olay döngüsü, eski SVGA II örneği |
| [examples](examples) | Studio, düğüm modeli ve [Forma](FORMA.md) |
| [cli](cli) ve [ports](ports) | Roca proje şablonu, geliştirme penceresi, isteğe bağlı Linux bağdaştırıcıları |
| [tests](tests) ve [bench](bench) | Doğrulama uygulamaları ve Electron karşılaştırması |
| [licenses](licenses) | Inter ve Manrope yazı tipi lisansları |

### Grafik desteğinin kapsamı

Roca sürücüsü VirtIO-GPU aygıtının PCI ayarlarını, kontrol kuyruğunu, kaynak belleğini ve ekran güncellemelerini doğrudan yönetir. 7.680 üçgenli modelin dönüşümü, renkleri ve derinlik testi CPU'da hesaplanır. Bu sürüm fiziksel GPU üzerinde 3B hızlandırma sağlamaz. 60 ve 120 Hz, animasyon zamanlayıcısının seçilebilir hedefleridir. Diğer donanımlar için bir görüntü bağdaştırıcısı gerekir.

## Doğrulama

```sh
make test cross          # Kütüphane ve freestanding nesnelerde dış simge kontrolü
make live-test           # QEMU, VirtIO-GPU ve PS/2 olayları
make capture             # FFmpeg ile QEMU kaydı
make reload-test         # Xvfb'de durum ve pencere koruma testi
make capture-reload      # FFmpeg ile canlı geliştirme kaydı
make boot-test compare   # Eski SVGA II örneğini piksel piksel doğrula
make benchmark bench-large
```

QEMU örneğini kaynaktan üretmek için GNU Make ve x86-64 binutils gerekir. Başsız pencere testleri Xvfb, xauth, xwininfo, libXtst ve Python 3 kullanır. Çapraz derleme Windows x64 ve Arctian x64/ARM64 nesnelerini kontrol eder. ARM64 ve Windows üzerinde çalıştırma testi yapılmadı.
