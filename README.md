# Kora UI 0.6.0

Roca için arayüz ve 3B çizim kütüphanesi. Çekirdek kendisine verilen piksel tamponuna çizer. İşletim sistemi, libc, Vulkan, OpenGL, SDL2 veya tarayıcı motoru gerektirmez. Roca projenize kaynak paket olarak kurulur.

![Kora Ada · QEMU'dan alınmış masaüstü karesi](docs/media/v6/desktop.png)

[QEMU videosu](docs/media/v6/Kora-Ada.mp4) · [Kod editörü](docs/media/v6/code.png) · [DevTools](docs/media/v6/inspect.png) · [API rehberi](docs/API-0.6.md) · [Karşılaştırma](bench/README.md)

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

## Ada masaüstü

```sh
cd ../kora-ui
qemu-system-x86_64 -m 64 -vga none -device virtio-gpu-pci -nic none -no-reboot -kernel prebuilt/desktop.elf
```

QEMU 10.0.13 üzerinde konuk işletim sistemi olmadan çalışır. 64 MiB, sanal makineye ayrılan bellektir. Hazır ELF, PC ve VirtIO-GPU için hazırlanmıştır. Masaüstü 1280 × 800 çözünürlüktedir.

| Girdi | İşlev |
| --- | --- |
| F1, F2, F3 | Ada, editör ve tema |
| F4 | US ve kısmi Türkçe Q harf eşlemeleri |
| F12, F6 | DevTools panelini açıp kapatma ve vurgu rengini değiştirme |
| Sürükleme | Pencereyi başlığından taşıma, adayı döndürme |
| Sol, sağ, boşluk | Ada açısını ve rengini değiştirme |
| Tab, Esc | Pencere değiştirme ve kapatma |
| Notlar.md ve main.rca sekmeleri | Markdown ve kaynak kodu düzenleme |
| Shift + ok, sol Ctrl + A/C/X/V/Z/Y | Seçim, yerel pano, 16 adım geri ve ileri alma |

Düzenlemeler oturum belleğindedir. [Kayıt](docs/media/v6/Kora-Ada.mp4), QMP girişlerinden sonra QEMU'dan alınmış karelerin 12 fps hızında oynatımıdır. Canlı performans ölçümü değildir.

[3B çizim hattı](src/graphics.rca) perspektif, indisli geometri, komut tamponu, doku eşleme, dört örnekli MSAA, gölge haritası, basitleştirilmiş metalik malzemeler ve ekran uzayında ışık efektleri içerir. [Deniz feneri](examples/island.rca) 2.728 üçgenden oluşur. Roca ile yazılan [VirtIO-GPU sürücüsü](drivers/virtio.rca) görüntüyü aktarır. Üçgenler CPU üzerinde çizilir. Fiziksel GPU hızlandırması ve genel amaçlı bir shader derleyicisi mevcut değildir.

## Workspace ve geliştirici araçları

![Sanal tablo, sekmeler ve yeniden boyutlandırılabilir kenar çubuğu](docs/media/v6/board.png)

[board.rca](examples/board.rca) doğrudan derlenebilir. Depo kökünden `make board && ./build/direct/board` ile de açılabilir. W/S tuşlarıyla bir milyon satırlık veri kümesinde gezinin. Sekmeleri ve panel sınırını sürükleyin. F6 veya sağ tık ile komutları, F12 ile tanılama panelini açın.

- **Yerleşim** · Grid, Flexbox satır kaydırma, değişkenler, genişlik sorguları, katman sırası, gradyanlar ve arka plan bulanıklığı.
- **Bileşenler** · Ağaç görünümü, sekmeler, ayırıcılar, menü, modal, ipucu, sanal liste, veri tablosu, sinyaller ve bildirime dayalı görünüm ağacı.
- **Metin** · Çok satırlı UTF-8 düzenleme, Markdown ve Roca için temel renklendirme, ayrı parça tablosu, çoklu konuma ekleme. 100 MiB belge testi depoda.
- **Varlıklar** · OBJ ve glTF için dönüştürücü, TTF ve OTF için geliştirme sırasında font paketleme, sınırlı emoji ve ikinci font desteği.
- **Geliştirme** · İsteğe bağlı `kora dev` ile [durumu koruyan canlı yenileme](docs/media/Hot-Reload.mp4). FPS ve çizim süresi, açıkça bildirilen tamponların muhasebesi ve Linux için [süreç izleyicisi](tools/monitor.py).

Desteklenen biçimler ve sınırlar [0.6 API rehberinde](docs/API-0.6.md) listelenir. Örneğin parça tablosu ayrı bir API'dir. QEMU editörü 4 KiB metin kullanır. 60/120 Hz zamanlayıcı seçenekleri ekran hızını garanti etmez.

## Electron karşılaştırması

27 Aralık 2026, Linux x86-64, Xvfb, Electron 45.8.2 varsayılan grafik ayarları. Medyanlar uygulama ve iş yükü başına altı açılış ve 144 tuş örneğine dayanır.

| İş yükü | Kora UI 0.6.0 | Electron |
| --- | ---: | ---: |
| Notlar · ilk gösterge | 3,938 ms | 205,993 ms |
| Notlar · toplam PSS | 2,441 MiB | 241,822 MiB |
| Notlar · tuş tepkisi | 0,854 ms | 2,711 ms |
| 100.000 kayıt · ilk gösterge | 4,244 ms | 211,906 ms |
| 100.000 kayıt · toplam PSS | 3,887 MiB | 246,103 MiB |
| 100.000 kayıt · tuş tepkisi | 0,974 ms | 3,955 ms |

Kora bu örneklerde tek yerel süreç kullandı. Notlar yalnızca değişen alanları aktardı. Katalogda iki uygulama her tuşta 100.000 kaydı taradı ve ilk 12 sonucu gösterdi. Kora'nın katalogdaki süreç ağacı PSS değeri yaklaşık %98,4 daha düşüktü. Bu deneyler QEMU'yu, 3B performansı veya tam ölçekli masaüstü uygulamalarını ölçmez. Electron'un DOM, web API'leri ve süreç yalıtımı gibi özelliklerinin Kora'da birebir karşılığı yoktur.

[Yöntem ve p95 değerleri](bench/README.md) · [Notlar verileri](bench/default.json) · [Katalog verileri](bench/catalog.json) · [Boşta çalışma](bench/idle.json)

## Doğrulama

```sh
make test cross
make direct-test board-test reload-test
make live-test
make capture
make boot-test compare
make test-fonts TTF=/path/to/font.ttf OTF=/path/to/font.otf
make benchmark bench-large idle-test
```

GNU Make ve x86-64 binutils önyükleme için kullanılır. Grafik testleri Python 3, Xvfb, xauth, xwininfo, ImageMagick ve libXtst, kayıtlar FFmpeg, font testi Pillow ve fontTools ister. [Electron deneyleri](bench/README.md) ayrıca psutil ve Electron kullanır. Çapraz test Arctian x64/ARM64 ve Windows x64 nesnelerinde dış simge arar. ARM64 ve Windows üzerinde çalışma testi yapılmadı. [Yazı tipi lisansları](licenses) dağıtıma dahildir.
