# Roca uygulamasını Kora UI ile başlatmak

## Doğrudan Roca ile başlamak

Projenizin ana dizininde `roca install ../kora-ui --local` komutu ile kaynakları bir kez kurun. Kora güncellendiğinde yerel kopyayı aynı komutla yenileyin. `import koraui` yalnızca çekirdeği getirir. Host ve işletim sistemsiz derleme örneği [memory.rca](../examples/memory.rca) dosyasındadır. Depo kökündeki `make test` bu örneği temiz bir tüketici projesine kurar, çalıştırır ve freestanding nesnesinde dış simge kalmadığını denetler.

Linux'taki [direct.rca](../examples/direct.rca) ve [board.rca](../examples/board.rca) ayrıca `import koraui.window` kullanır. `roca build main.rca -o app` yeterlidir. Roca 0.1.0 Linux'ta çalıştırılabilir dosyayı bağlamak için GCC çağırır. Pencere bağdaştırıcısı glibc üzerinden libX11.so.6'yı çalışma anında yükler. X11 geliştirme başlıkları bu iki örnekte kullanılmaz.

## İsteğe bağlı canlı geliştirme

Depo kökünde `export PATH="$PWD:$PATH"` çalıştırın. Roca 0.1.0, Python 3, C derleyicisi ve X11 geliştirme dosyaları kurulu olmalı. Linux x86-64 ve 24 bit TrueColor ekran kullanın.

```sh
kora create ../ilk-uygulama
cd ../ilk-uygulama
kora dev
# Başka bir terminalde aynı proje dizininde
kora build
./build/app
```

[Şablondaki](../cli/app.rca) başlığı veya renkleri kaydedin. Geliştirme aracı değişen Roca kodunu yeni bir paylaşımlı nesneye derler. Yükleme başarılıysa pencereyi ve 64 KiB durum alanını korur. Derleme hatası sırasında önceki kod çalışır. Model alanlarının sırası veya boyutu değişirse uygulamayı yeniden başlatın. Durum içindeki fonksiyon işaretçilerini her yüklemede yeniden bağlayın. Bu sürümde otomatik şema taşıma ve bellek sınırını derleme sırasında denetleme yoktur.

Uygulamanın üretim derlemesi şablonu ve çekirdeği tek yürütülebilir dosyaya bağlar. Linux pencere katmanı X11 kullanır. Derleme aracına ve C başlıklarına çalışma sırasında ihtiyaç yoktur. X11 örneği tek ve sabit boyutlu bir penceredir.

## Kendi görüntü katmanınız

Proje klasöründen `roca install /tam/yol/kora-ui --local` çalıştırın. Roca kaynak dosyasında `import koraui` kullanın.

```roca
import koraui
pub fn paint(pixels:*u32,count:i64,width:i64,height:i64,stride:i64) -> bool {
    mut canvas:KSurface
    if not k_surface(&canvas,pixels,count,width,height,stride) { return false }
    k_rect(&canvas,0,0,width,height,0x121424)
    k_round(&canvas,24,24,280,80,18,0x302A55)
    k_label(&canvas,46,72,"Merhaba, dünya",K_MANROPE22,0xFFFFFF)
    return true
}
```

Tamponu çağıran sağlar. Uzunluk ve satır adımı piksel cinsindendir. Düşük 24 bit RGB, üst sekiz bit opaktır. Başka bir piksel biçimi gerekiyorsa sunum aşamasında dönüştürün. Uygulama olaylarını, monoton saati ve pencere ömrünü platform katmanı sağlar. Verileri çağrılar arasında geçerli tutun.

## Bileşenler ve çizim

- `k_mount` bir ağaç için 1–63 bileşen yuvası ayırır. Çizim geri çağrısındaki `k_read` sinyale abone olur. `k_set` yalnız değer değişirse okuyucuları işaretler. `k_flush` biriken güncellemeleri tek geçişte çizer. Sinyalleri ağaçlar arasında paylaşmayın. Okuyucu maskesi birikimlidir, dinamik abonelik silme ve sanal DOM yoktur.
- `k_clock` ve `k_frame_due` 60, 120 veya 144 Hz hedefiyle monoton mikrosaniye kullanır. Kaçırılan kareleri atlar. `k_animate` milisaniye bekler. Çizim ve ekran yenileme hızını donanım belirler. QEMU masaüstü girdi geldiğinde güncellenir.
- `k_edit`, `k_insert`, `k_move`, `k_delete`, `k_select_all` ve `k_undo` çok satırlı 4096 baytlık UTF-8 tamponu kullanır. Kod noktalarına göre hareket eder. Birleşik grafem düzenleme, karmaşık yazı şekillendirme ve IME henüz yoktur. 16 değişiklik saklanır. İleri alma için `k_redo` kullanın. `k_copy` ve `k_paste` editöre ait yerel panoyu kullanır. Atlas Türkçe, ASCII ve bazı ek işaretleri gösterir. Gömülü yazı tiplerinin lisanslarını dağıtımınıza ekleyin.
- `k_depth` her karede en az genişlik × yükseklik adet i32 derinlik hücresi ister. `k_mesh` üçlü u32 indisleri, `KVertex` dizisini ve ekran koordinatlarını alır. XYZ aralığı −32768…32767'dir. Büyük z yakındır. Görünüm dönüşümünü uygulama gerçekleştirir. [Düğüm](../examples/knot.rca) örneği 160 halka ve 24 kesitle iki komşu halkayı bellekte tutar.
- [Forma](../FORMA.md) CSS benzeri özellikleri, önceki tek satırlı Flexbox kapsamını, SVG alt kümesini ve eski SVGA II örneğini açıklar. Bu sürümde HTML, tarayıcı motoru veya JavaScript çalışma zamanı bulunmaz.

## Sürücü sınırı

[drivers/virtio.rca](../drivers/virtio.rca) x86 PC'de PCI veri yolu 0 üzerinden VirtIO-GPU bulur. Modern PCI yeteneklerini ve BAR adreslerini okur. VERSION_1 anlaşması, kontrol kuyruğu 0, sekiz girdili split ring ve tek eşzamanlı istek kullanır. Kaynak oluşturma, belleği bağlama, scanout 0, bölgesel aktarım ve flush işlemlerini gönderir. QEMU konuk belleği doğrudan eşlenir. Kuyruk 8 MiB, ön tampon 12 MiB, çizim 16 MiB, duvar kâğıdı 20 MiB, 3B görünüm 24 MiB, örnekler ve derinlik 26 MiB, sahne komutları 36 MiB adresinde başlar. Zamanlama için QEMU PC HPET kullanılır.

Bu düzen yalnız örnek PC içindir. Başka bir çekirdekte fiziksel bellek tahsisi, PCI numaralandırma, MMIO eşleme, DMA tutarlılığı, kesmeler ve aygıt sıfırlama platforma göre uyarlanmalıdır. Yalnız framebuffer olan sistemde VirtIO katmanını atlayabilirsiniz. 3B işlemler için fiziksel GPU komutları, virgl, GPU shader derleyicisi veya donanım hızlandırmalı bir üçgen hattı bulunmaz.
