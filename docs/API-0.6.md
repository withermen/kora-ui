# 0.6 API rehberi

## Yerleşim ve bileşenler

[layout.rca](../src/layout.rca) içinde `k_responsive` stil metnini, seçiciyi ve geçerli genişliği alır. Genişlik değişince yeniden çağırın. Kök tanımları kullanımlarından önce gelmelidir. En çok 32 değişken ve açıldıktan sonra 8192 stil baytı desteklenir. CSS'in seçici önceliği veya DOM mirası uygulanmaz.

```css
:root { --surface: #252744; }
.app { display: grid; grid-columns: 3; padding: 12px; gap: 8px; background: var(--surface); }
@media (max-width: 640px) { .app { grid-columns: 1; } }
```

- `k_layout` eşit genişlikte ızgara veya satır/sütun yönünde Flexbox uygular. `flex-wrap: wrap` ile `flex-basis` ve `cross-size` kullanın. `k_layers` kararlı z-index sırası verir. `k_backdrop` filtrelenmiş yüzey ve çalışma tamponu ister. `k_gradient` için 0 doğrusal, 1 radyal, 2 konik geçiştir.
- `k_node` ve `k_view` ile satır, sütun, yazı ve eylem ağacı oluşturulur. Kök dâhil 17 düzey, düğüm başına 32 çocuk sınırı vardır. Düğmeler benzersiz pozitif kimliklerle çalışır. Yerleşim çağrısında düğümler ile metinlerinin ömrünü koruyun. Sinyal ve abonelikler için [PORTING](PORTING.md) bölümüne bakın.
- [Workspace](../examples/board.rca) içinde ayırıcıyı sürükleyin, sekmeleri yer değiştirin, W ve S ile sayfalayın. F6 veya sağ tık ile komut menüsünü açın. Filtre büyük/küçük harfe duyarlıdır. `k_menu` null filtreyle bağlam menüsü, `k_hint` son kullanma süresiyle ipucu veya bildirim çizer. `k_treeview` ön sıralı düğüm ve düzey dizilerini kullanır. `k_table` görünen hücrelerin çizimini çağırana bırakır. Tek sütunla sanal liste elde edilir.
- `k_editor` kod veya Markdown kipinde UTF-8 düzenleme, sözcük renklendirme, satır kaydırma ve seçimi destekler. Tam Markdown ayrıştırıcısı veya dil sunucusu yoktur. `KEdit` içinde 4096 bayt, yerel pano ve 16 geri alma kaydı vardır.
- [KDocument](../src/document.rca) ayrı bir parça tablosudur. Orijinal baytları kopyalamaz. Orijinal ve ekleme tamponları belge boyunca geçerli olmalıdır. `k_slice` aralık okur. `k_splice` bayt aralığını değiştirir. `k_multi` en çok 128 sıralı konuma aynı metni ekler. UTF-8 sınırlarını çağıran korur. En çok 1024 parça saklanır. Ek tampon dolarsa veya bölme için yer kalmazsa işlem false döndürür. QEMU örneğinin küçük editöründen ayrıdır.

## 3B boru hattı

[island.rca](../examples/island.rca) ve [v6 testleri](../tests/v6.rca) çalışan örneklerdir. Tüm tamponlar çağırana aittir. Her karede şu sırayı izleyin.

1. Arka planı çizin. `k_pass` için en az `8 * width * height + 65536` adet u32 çalışma sözcüğü ve yeterli sayıda `KDraw` ayırın.
2. `KPoint3` konumlarını kamera uzayında doldurun. Pozitif z kameradan uzaklaşır. UV değerleri 0–1024 arasındadır. Z 1–16384 aralığında olmalıdır. Yakın düzlem kırpmasını uygulama yapar. Çok büyük izdüşümler atlanır.
3. `k_material` veya `k_shader` ile malzeme hazırlayın. [ceramic.kshader](../assets/ceramic.kshader) için desteklenen parametreler taban rengi, metal oranı, pürüzlülük ve emisyondur. Metni sıfır sonlandırmalı olarak iletin. Bu küçük dil GPU koduna derlenmez.
4. `k_submit` indisleri doğrular. Malzeme değerini kopyalar, doku ve geometriye işaretçi tutar. Doku, indis ve köşe tamponlarını `k_execute` tamamlanana dek koruyun.
5. `k_execute` 256 × 256 ışık derinliği, perspektif UV, dört kapsama örneği, yüz normali ve isteğe bağlı ekran uzayı karartma ile parlama uygular. Metalik malzeme modeli Schlick yaklaşımı ve Blinn yansıma terimiyle sınırlıdır. Tam PBR, gerçek zamanlı küresel aydınlatma veya GPU programlama sistemi sunmaz.

## Varlıkları derlemeden önce hazırlama

```sh
python3 tools/model.py assets/triangle.obj model.rca
python3 tools/model.py sahne.gltf model.rca
python3 tools/fontpack.py yazi.otf harfler.rca --name baslik --chars "Kora UIğüç" --size 64
```

Her komut bir kaynak modülü oluşturur. İki model komutu alternatif örneklerdir. OBJ okuyucu yüzleri üçgen yelpazesine dönüştürür. glTF 2.0 okuyucu ilk mesh'in TRIANGLES parçalarını, konum ve UV verisini, yerel veya gömülü tamponları alır. Animasyon, sahne dönüşümleri, GLB, sıkıştırma ve otomatik malzeme aktarımı yoktur. Modülün `MODEL_VERTICES` ve `MODEL_INDICES` uzunluklarıyla yer ayırıp `model_load` çağırın. Küçük, güvenilen modeller içindir.

Yazı tipi paketleyicisi Python, Pillow ve fontTools ile TTF veya OTF alt kümesini sabit boyutta örnekler. `k_run` maskeleri çalışma anında 8–256 piksele ölçekler. İkinci font ve birkaç renkli simge desteklenir. Tam emoji dizileri, karmaşık metin şekillendirme ve ham font dosyasını çalışma anında açma desteklenmez. Yalnızca paketleyicinin ürettiği tabloları kullanın.

## Tanılama

F12 etkin görünümü ve çizim sayaçlarını gösterir. QEMU'da F6 vurgu rengini değiştirir. Ölçümler bir önceki tamamlanmış kareye kadardır. Ortalama FPS girdiler arasındaki beklemeyi içerir. Çizim yüzdesi işlemci kullanımından farklıdır. Tampon sayacı yalnızca `k_account` ile bildirilen bölgeleri sayar. `k_unbalanced` eşleşmeyen ayırma ve bırakma kayıtlarını bildirir, süreç yığınını kendiliğinden taramaz. Linux'ta `python3 tools/monitor.py PID` süreç ağacının CPU ve PSS örneklerini verir.
