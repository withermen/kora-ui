# Kora UI 0.8.0

Roca için arayüz ve 3B çizim kütüphanesi. Çekirdek kendisine verilen piksel tamponuna çizer. İşletim sistemi, libc, Vulkan, OpenGL, SDL2 veya tarayıcı motoru gerektirmez. Roca projenize kaynak paket olarak kurulur.

![Kora Studio • Arctian ve QEMU üzerinde CPU ile çizilen bileşenler](docs/media/v8/arctian-cpu.png)

[22 saniyelik Studio videosu](docs/media/v8/Kora-UI-0.8-Studio.mp4) · [1024 × 768 Arctian karesi](docs/media/v8/arctian-1024.png) · [Studio ve Intel sürücüsü](docs/STUDIO.md) · [0.7 ölçümleri](bench/README.md)

## Bileşen stüdyosu

Renk, kalınlık, yüzey ve animasyon denetimlerini 9.216 üçgenlik bir model üzerinde deneyin. Aşağıdaki iki komut depo kökünde Linux ve X11 için örneği açar.

```sh
roca build examples/lab_app.rca -o studio
./studio
```

**Intel HD Graphics 4000 desteği deneyseldir.** [Gen7 sürücüsü](drivers/ivb) doku örnekleme ve derinlik testli üçgen çizimi için Intel komutları üretir. Arctian'da doğrudan gönderim varsayılan olarak kapalıdır. Fiziksel kartta sonuç doğrulanmadı. Video ve QEMU görüntüleri CPU çizimidir. [Arctian kurulumu ve doğrulama](docs/STUDIO.md#arctian).

## Doğrudan roca build

[withermen/roca](https://github.com/withermen/roca) 0.1.0, 53755b8 ile doğrulandı. Aşağıda yan yana iki proje klasörü kullanılıyor.

```sh
git clone https://github.com/withermen/kora-ui.git
mkdir ilk-uygulama
cd ilk-uygulama
roca install ../kora-ui --local
cp ../kora-ui/examples/direct.rca main.rca
roca build main.rca -o app
./app
```

Kora için ayrı derleme adımı yok. Mevcut projede kurulum komutunu proje kökünde çalıştırın ve `import koraui` ekleyin. Yukarıdaki pencere örneği ek olarak `import koraui.window` kullanır. Bu bağdaştırıcı Linux x86-64 üzerinde glibc ve X11 kullanır. Roca'nın host bağlayıcısı GCC'yi çağırır. Kora CLI, Make ve Python bu örnekte gerekmez.

Kendi görüntü tamponu olan sistemlerde [memory.rca](examples/memory.rca) örneğindeki dışa açık `paint` işlevini kullanabilirsiniz. Kurulumdan sonra aynı proje klasöründe bağımsız nesne üretmek için aşağıdaki komutları kullanın.

```sh
cp ../kora-ui/examples/memory.rca memory.rca
roca build memory.rca --freestanding --target arctian-x64 -o memory.o
nm -u memory.o
```

Son komutun çıktısı boş olmalıdır. Ekran, girdi, saat ve önyükleme işlerini hedef platform sağlar. [Portlama rehberi](docs/PORTING.md) tampon biçimini ve adresleri açıklar.

## Liman masaüstü örneği (0.7)

[QEMU videosu](docs/media/v7/Kora-Liman.mp4) · [Kod editörü](docs/media/v7/code.png) · [Uygulamalar](docs/media/v7/menu.png)

[Kaynak kodu](examples/desktop7.rca) · [Hazır QEMU görüntüsü](prebuilt/desktop.elf)

Başlat menüsünde Ada 3D, editör, dosyalar, terminal, hesap makinesi, sistem göstergesi ve ayarlar var. Sol penceredeki modeli sürükleyerek döndürebilirsiniz. Sağ pencere seçilen aracı gösterir. Dosyalar bellekteki örnek belgelerdir. Terminalde `help`, `ls`, `cat`, `theme` ve `clear` çalışır. Hesap makinesi tamsayılarla işlem yapar.

![Liman uygulama menüsü](docs/media/v7/menu.png)

```sh
cd ../kora-ui
qemu-system-x86_64 -m 64 -vga none -device virtio-gpu-pci -nic none -no-reboot -kernel prebuilt/desktop.elf
```

QEMU 10.0.13 üzerinde konuk işletim sistemi olmadan çalışır. 64 MiB, sanal makineye ayrılan bellektir. Hazır ELF, PC ve VirtIO-GPU için hazırlanmıştır. Masaüstü 1280 × 800 çözünürlüktedir.

| Girdi | İşlev |
| --- | --- |
| F1, F2, F3 | Ada, editör ve tema |
| F5, F7 | Kaynak kodunda blok özeti ve duvar kâğıdı animasyonu |
| F4 | US ve kısmi Türkçe Q harf eşlemeleri |
| F12, F6 | DevTools panelini açıp kapatma ve vurgu rengini değiştirme |
| Sürükleme | Pencereyi başlığından taşıma, adayı döndürme |
| Sol, sağ, boşluk | Ada açısını ve rengini değiştirme |
| Tab, Esc | Pencere değiştirme ve kapatma |
| Notlar.md ve main.rca sekmeleri | Markdown ve kaynak kodu düzenleme |
| Shift + ok, sol Ctrl + A/C/X/V/Z/Y | Seçim, yerel pano, 16 adım geri ve ileri alma |

Düzenlemeler oturum belleğindedir. [Kayıt](docs/media/v7/Kora-Liman.mp4), QMP girişlerinden sonra QEMU'dan alınmış karelerin 12 fps hızında oynatımıdır. Canlı performans ölçümü değildir.

[3B çizim hattı](src/graphics.rca) perspektif, indisli geometri, komut tamponu, doku eşleme, dört örnekli MSAA, gölge haritası, basitleştirilmiş metalik malzemeler ve ekran uzayında ışık efektleri içerir. [Deniz feneri](examples/island.rca) 2.728 üçgenden oluşur. Roca ile yazılan [VirtIO-GPU sürücüsü](drivers/virtio.rca) görüntüyü aktarır. Üçgenler CPU üzerinde çizilir. Bu örnek Intel yolunu kullanmaz.

[0.7 API rehberi](docs/API-0.7.md) altı düzlemde kırpma, arka yüz eleme, karolara bölme, GGX malzeme, normal haritası, iki eklemli harmanlama ve CPU üzerinde çalışan sınırlı KShader komutlarını açıklar. Çok çekirdekli çizim ve SIMD örnekleri isteğe bağlıdır.

## Masaüstü bağlantıları

[Linux örneği](examples/native.rca) için yukarıdaki kurulumda `direct.rca` yerine `native.rca` dosyasını seçin. GTK 3 bağdaştırıcısı sistem panosu, dosya seçimi, çoklu pencere, arka plan işi ve Pango ile metin şekillendirme sağlar. X11 üzerinde çalıştırıldı. Wayland yolu doğrulanmadı. Win32 örneği çapraz derlendi. Cocoa bağdaştırıcısı henüz taslak aşamasında. [Platform ve test kapsamı](docs/API-0.7.md).

## Workspace ve geliştirici araçları

![Sanal tablo, sekmeler ve yeniden boyutlandırılabilir kenar çubuğu](docs/media/v6/board.png)

[board.rca](examples/board.rca) doğrudan derlenebilir. Depo kökünden `make board && ./build/direct/board` ile de açılabilir. W/S tuşlarıyla bir milyon satırlık veri kümesinde gezinin. Sekmeleri ve panel sınırını sürükleyin. F6 veya sağ tık ile komutları, F12 ile tanılama panelini açın.

- **Yerleşim** · Grid, Flexbox satır kaydırma, değişkenler, genişlik sorguları, katman sırası, gradyanlar ve arka plan bulanıklığı.
- **Bileşenler** · Ağaç görünümü, sekmeler, ayırıcılar, menü, modal, ipucu, sanal liste, veri tablosu, sinyaller ve bildirime dayalı görünüm ağacı.
- **Metin** · Çok satırlı UTF-8 düzenleme, Markdown ve Roca için temel renklendirme, ayrı parça tablosu, çoklu konuma ekleme. 1 GiB parça tablosu testi, sınırlı düzenli ifadeyle arama ve değiştirme, sözcük tamamlama.
- **Varlıklar** · OBJ ve glTF için dönüştürücü, TTF ve OTF için geliştirme sırasında font paketleme, sınırlı emoji ve ikinci font desteği.
- **Geliştirme** · İsteğe bağlı `kora dev` ile [durumu koruyan canlı yenileme](docs/media/Hot-Reload.mp4). FPS ve çizim süresi, açıkça bildirilen tamponların muhasebesi ve Linux için [süreç izleyicisi](tools/monitor.py).

Desteklenen biçimler ve sınırlar [0.6 API rehberinde](docs/API-0.6.md) listelenir. Örneğin parça tablosu ayrı bir API'dir. QEMU editörü 4 KiB metin kullanır. 60/120/144 Hz zamanlayıcı seçenekleri ekran hızını garanti etmez.

## 0.7 sürümünün Electron, Qt, Flutter ve Tauri ile karşılaştırması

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

[Yöntem ve tekrar çalıştırma](bench/README.md) · [Ham sonuçlar](bench/five.json)

## Doğrulama

```sh
make test cross parallel-test simd-test studio-test ivb-test
make direct-test native-test board-test reload-test
make live-test
make capture
make boot-test compare
make test-fonts TTF=/path/to/font.ttf OTF=/path/to/font.otf
make benchmark bench-large idle-test
```

GNU Make ve x86-64 binutils önyükleme için kullanılır. Grafik testleri Python 3, Xvfb, xauth, xwininfo, ImageMagick ve libXtst, kayıtlar FFmpeg, font testi Pillow ve fontTools ister. [Electron deneyleri](bench/README.md) ayrıca psutil ve Electron kullanır. Çapraz test Arctian x64/ARM64 ve Windows x64 nesnelerinde dış simge arar. ARM64 çekirdek ve NEON testleri qemu-aarch64 altında geçti. Windows üzerinde çalışma testi yapılmadı. [Yazı tipi lisansları](licenses) dağıtıma dahildir.
