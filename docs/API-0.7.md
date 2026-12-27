# Kora UI 0.7.0

Bu sürümde uygulama paketini bir kez kurmak yeterli. [Çekirdek](../src/lib.rca) yalnızca çağıranın verdiği belleği kullanır. Yeni bir işletim sisteminde piksel tamponu, girdi ve saat için [portlama rehberine](PORTING.md) bakın. [0.6 rehberi](API-0.6.md) yerleşim ve bileşenleri açıklar.

## Hangi modülü kullanmalıyım?

| Hedef | Modül veya örnek | Deneme durumu |
|---|---|---|
| Kendi framebuffer'ım | `import koraui`, [memory.rca](../examples/memory.rca) | x64 ve ARM64 bağımsız nesneleri dış simgesiz |
| QEMU PC | [desktop7.rca](../examples/desktop7.rca) ve [live.rca](../bare/live.rca) | x86-64 konukta VirtIO-GPU, PS/2, PIT ve HPET ile açıldı |
| Linux X11 | `import koraui.window`, [direct.rca](../examples/direct.rca) | Xvfb üzerinde çalıştı |
| Linux GTK 3 | `import koraui.native`, [native.rca](../examples/native.rca) | X11 üzerinde çalıştı. Wayland yolu GDK'ya bağlı ve çalışma testi yapılmadı |
| Windows x64 | [Win32 örneği](../ports/win32.c) | Roca COFF nesnesi MinGW ile bağlandı. Windows'ta çalıştırılmadı |
| macOS | [Cocoa taslağı](../ports/cocoa.m) | Deneysel. Roca 0.1.0 bu ortamda Mach-O üretmiyor. Derleme ve çalıştırma doğrulanmadı |

Arctian x64 ve ARM64 hedefleri için nesne derleme testi gerçek işletim sistemine önyükleme testi değildir. Win32 ve Cocoa örnekleri [aynı kare işlevini](../examples/platform.rca) kullanır. Bu iki örnekte pencere, boyutlandırma, fare, boşluk ve Esc işlenir. GTK hizmetleri bu iki örnekte bulunmaz.

## Linux pencereleri ve metin

Boş bir proje klasöründe ve kora-ui yan dizindeyken aşağıdaki komutları çalıştırın.

```sh
roca install ../kora-ui --local
cp ../kora-ui/examples/native.rca main.rca
roca build main.rca -o app
./app
```

GDK arka ucunu seçmek için oturumunuza göre `GDK_BACKEND=x11 ./app` veya `GDK_BACKEND=wayland ./app` kullanın. Bu örnek çalışma anında GTK 3.22+ ve onunla gelen Pango, Fontconfig, ATK ve Cairo simgelerini yükler. Bu modül ve POSIX iş parçacığı modülü çekirdekten otomatik olarak içe aktarılmaz.

- Her pencere için kalıcı bir `KNative` ayırın. `k_native` ile başlatın, ardından `k_desktop(&items[0],count)` çağırın. En fazla 64 pencere desteklenir. Son pencere kapanınca döner. Dönüş değerleri 0 başarı, 1 geçersiz boyut veya sayı, 2 GTK yok, 3 eksik simge ve 4 ekran açılamadı anlamına gelir.
- `framed`, `fullscreen` ve `tray` ilk görünümü belirler. F11 tam ekranı, Esc pencereyi kapatır. `mods` GDK değiştirici bitlerini verir. `bounds` etkin monitörün mantıksal koordinatlarını, `monitors` sayıyı, `scale` tamsayı ölçeği verir. Tampon mantıksal piksel kullanır. Kesirli ölçek ve her bileşen için ayrı erişilebilirlik ağacı yoktur. ATK'ya pencere adı aktarılır.
- Çizim geri çağrısı içinde `k_host_copy` sistem panosuna yazar. `k_host_paste` ve `k_pick` bellek ayırabilir. Boş olmayan dönüşü `k_host_free` ile bırakın. Dosya bırakılırsa ilk yerel yol yalnızca o çizim çağrısı boyunca `dropped` içinde geçerlidir. Örnek, O tuşuyla seçilen veya bırakılan dosya yolunu panoya alır.
- `k_notify` libnotify ve çalışan bir bildirim hizmeti ister. Tepsi simgesi için masaüstünün durum simgelerini desteklemesi gerekir. Seçici, bırakma, tepsi ve bildirim uçtan uca doğrulanmadı.
- `k_work` bir GLib iş parçacığı başlatır. Girdiyi `k_join` tamamlanana dek tutun. Pencere ve çizim çağrılarını ana iş parçacığında yapın. Örnekteki A tuşu pano ve kısa iş denetimini birlikte yapar.
- `k_load_font` bir TTF veya OTF yolunu uygulama fontlarına kaydeder. `k_shaped` UTF-8 metni Pango ile şekillendirir. Arapça, çift yön ve emoji görünümü mevcut fontlara bağlıdır. Bu işlev yüzeye doğrudan çizer ve Kora kırpmasını kullanmaz. Bağımsız çekirdek paketlenmiş atlasla çalışır. Karmaşık yazılarda imleç, IME ve tüm Unicode grafemleri için düzenleme desteği tamamlanmadı.

## 3B çizim

1. `k_pass` ile tamponları hazırlayın. Kamerada pozitif Z ileri yöndür. `near` ve `far` varsayılan olarak 1 ve 16384 değerini alır. `cull=true` ekrandaki işaretli alanı negatif üçgenleri eler. XYZ ve UV tamsayıdır. Kırpma altı kamera düzleminde yapılır. Kesişimler tamsayı hassasiyetine yuvarlanır.
2. `k_material` veya `k_shader` ile her malzemeyi başlatın. Örneğin `base #f06040; rough 110; metal 60; pbr 1;` tek yönlü ışık için sabit noktalı GGX, Schlick yansıma ve maskeleme kullanır. Normal haritası `normal` alanında kameraya göre RGB yönleri taşır. Basitleştirilmiş bir ışık çarpanı olarak uygulanır. Tanjant uzayında değildir.
3. `k_compile(&program,"gain 512; tone 255;")` en fazla 16 doğrusal komut üretir. `m.program=&program` ile bağlayın. `gain` için 256 birim kazançtır. `add` ekler, `invert` verilen sayıdan çıkarır, `tone` pozitif katsayı ile Reinhard sıkıştırması yapar. İşlenenler 0…4096 aralığındadır. Kanal başına ara değerler 65535'e kadar çıkar. Çıkış 8 bit SDR'dir. GPU programı, dallanma, tam HDR ekran zinciri veya kayan noktalı ışık tamponu yoktur.
4. `k_skin` iki eklem arasında 0…1024 ağırlıkla doğrusal konum harmanlar. Satır sıralı 3×4 Q10 matrislerine dünya ve ters bağlama dönüşümünü uygulama hazırlar. `k_track` ile eklem anahtarlarını örnekleyebilirsiniz. Animasyon dosyası içe aktarıcısı bulunmuyor.
5. `k_submit` ile geometriyi ekleyin. Tüm işaretçiler son çizim bitene kadar geçerli kalmalı. Basit yol `k_execute` çağrısıdır. Özel zamanlayıcıda `k_prepare` bir defa çağrılır, sonra kesişmeyen `k_tile` dikdörtgenleri çalıştırılır. Bütün işler bitince `k_resolve` çağrılır. Her karo aynı komutları gezer. Küçük sahnelerde maliyet artabilir.
6. Linux'ta `import koraui.parallel` ile `k_parallel(&pass,4,192,false,false)` kullanılabilir. 1…32 iş parçacığı istenir. Test dört iş parçacığının piksel çıktısını tek iş parçacığıyla karşılaştırır. OS'siz hedefte zamanlayıcı size aittir. QEMU demosu tek çekirdekli CPU çizimi kullanır. Özel VirtIO-GPU sürücüsü scanout ve bölgesel aktarım yapar.

[SIMD çözümleme](../ports/resolve.c) isteğe bağlı bir C nesnesidir. AO ve bloom kapalıysa [k_simd](../ports/simd.rca) ile dört örnek birleştirilebilir. Derleyici hedefe göre SSE2, AVX2 veya NEON seçer. AVX2 ikilisini desteklenmeyen işlemcide çalıştırmayın. Varsayılan Roca uygulaması bu nesneye ihtiyaç duymaz. QEMU masaüstünde satır aktarımı için ayrıca SSE2 kullanılır.

## Düzenleme ve hareket

- `k_find(&edit,pattern,from)` ile 4 KiB düzenleyicide ilk boş olmayan eşleşmeyi seçin. Başlangıç bayt konumudur. Arama UTF-8 kod noktaları, sabit karakterler, nokta, `\d`, `\s`, `\w`, `\n`, `?`, `*` ve `+` destekler. Sınıflar ASCII'dir. En fazla 128 atom ve yaklaşık 100 KiB geçici yığın kullanılır. Grup veya alternatif desteği yoktur. `k_replace_match` seçimi tek geri alma işlemiyle değiştirir. `k_complete` verilen sözcüklerden ASCII ön ekiyle eşleşen ilkini uygular.
- `k_fold_end` iç içe süslü parantezleri sayar. QEMU F5 ile ilk bloğun özetini açıp kapatır. Satır işaretleri ve küçük harita basit bir kaynak önizlemesidir. Yorumlar ve dizeler ayrıştırılmaz. Uzun, kaydırılmış veya sarılmış satırlarda numaralar görünümle tam eşleşmeyebilir.
- `KDocument` ayrı bir parça tablosudur. 1 GiB veri üzerinde üç konuma ekleme, dilimleme ve silme doğrulandı. Çağıran kaynak ve ekleme belleğini sağlar. 1024 parça sınırı vardır. Bu test 1 GiB metnin ekranda düzenlendiğini göstermez. Sanal tabloda 10 milyon satırın yalnızca görünen hücreleri sınandı.
- `k_spring` yay ve sürtünme hesaplar. Sıfır sertlik ataletli kaydırma verir. Çağrı başına süre 250 ms ile sınırlıdır. `k_bezier`, `k_track`, `k_transition` ve `k_parallax` 1024 ölçeğini kullanır. `k_gesture` tek işaretçi için dokunma, uzun basma, sürükleme ve dört yönlü kaydırma ayırır. `k_clock` 60, 120 ve 144 Hz zamanlamayı destekler. Ekranın bu hızlara ulaştığı ölçülmedi.

## Testler

```sh
make test cross parallel-test simd-test
make simd-test SIMD_FLAGS=-mavx2
make arm-test ARM_CC=aarch64-linux-gnu-gcc-14
make win32 MINGW_CC=x86_64-w64-mingw32-gcc-posix
make native-test direct-test
make live-test capture
```

ARM testinde Linux için statik bağlı test programları qemu-aarch64 ile çalışır. İşletim sistemsiz masaüstü testi ayrı olarak qemu-system-x86_64 ile yapılır.
