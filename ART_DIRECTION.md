# ART_DIRECTION — DRIFT//SIGNAL

Bu dosya projenin görsel hedefini tanımlar. art-critic ve scene-builder agent'ları işe başlamadan önce bu dosyayı okur.

## Referanslar
- Liman: `Documentation/art/reference_port_night.png` (Gemini ile üretilen "Night Freight" liman sokağı)
- Tepe yolu: `Documentation/art/reference_hillside_night.png` (Gemini, limanın üstünden geçen kıvrımlı yol)
- Referanslardan alınacaklar: ışık, renk, atmosfer, prop dili ve derinlik. Bina tasarımları birebir kopyalanmayacak.
- Hangi sahnede hangi referansın kullanılacağı aşağıdaki "Bölgeler" bölümünde yazıyor.

## Tek cümlelik hava
Gece yarısı, sessiz ve kuru bir liman sokağı. Her şey karanlık, sadece birkaç sıcak lamba ve uzakta limanın ışıkları var. Asfalttaki eski lastik izleri burada daha önce birinin drift attığını söylüyor.

## Palet
Değerler referanstan gözle çıkarıldı, yaklaşık.

| Rol | Renk (hex) | Not |
|-----|-----------|-----|
| Gökyüzü (tepe) | #0B1328 | Koyu lacivert, yıldızlı |
| Gökyüzü (ufuk) | #1E3550 | Ufka doğru açılan mavi pus |
| Aydınlanmış beton | #C9C6BE | Sadece lambanın altında bu kadar açık |
| Gölgede beton | #4A4D52 | Duvarların büyük kısmı bu tonda |
| Asfalt | #2A2D32 – #3A3D42 | Kuru, mat, çatlaklı |
| Sıcak lamba | #FFE2B8 | Ana yapay ışık |
| Mor vurgu | #9B5CFF | Tek bir pencere ya da kapı, küçük |
| Camgöbeği vurgu | #4FD3FF | Çok küçük noktasal lamba, şerit değil |
| Liman ışıkları | #FF9A3C | Uzaktaki vinç ve gemi ışıkları |

Doygunluk: düşük (vurgular dışında) · Kontrast: yüksek (karanlık sahnede küçük ışık havuzları)

## Işık
- Zaman: gece, ay ışığı var
- Ana ışık: soğuk mavi ay ışığı, sol üstten, düşük şiddet, yumuşak gölge
- Yapay ışıklar: az sayıda ve küçük. Duvara monte, sıcak beyaz lambalar. Işık havuzları dar, duvarın tamamını aydınlatmaz. Renkli ışık sadece küçük vurgu (bir mor pencere, bir camgöbeği nokta).

## Atmosfer
- Sis: hafif, soğuk mavi; asıl olarak ufukta derinlik için
- Uzak objeler: yarı kaybolmuş; vinç siluetleri ve turuncu ışıklar okunur ama detay görünmez

## Yüzeyler
- Asfalt: kuru, mat (roughness yüksek), çatlaklı, üzerinde lastik izleri. Islak ayna yansıma yok.
- Sol bina: kaba beton, hafif lekeli
- Sağ bina: koyu oluklu metal sac, dış borular
- Yol kenarı: beton bordür, yolun kenarında beyaz şerit

## Prop dili
Kalın metal babalar (bazıları sarı), elektrik direkleri ve aralarında kablolar, tel örgü çit, beton merdiven ve metal korkuluk, varil, yerde kablolar, kapıların üstünde saçak.

## Bölgeler
Tek bir bölge var, iki farklı havası var. Yukarıdaki palet, ışık ve atmosfer kuralları ikisi için de geçerli. Aşağıda sadece aralarındaki farklar yazıyor.

### Liman / sanayi
- Referans: `reference_port_night.png`
- Kapalı ve dar: iki yanda büyük depolar, gökyüzü sadece yukarıda görünüyor
- Odak noktası: yolun sonunda deniz ve vinçler
- Yüzeyler: beton ve oluklu metal, yol kenarında bordür ve babalar

### Tepe yolu
- Referans: `reference_hillside_night.png`
- Açık ve yüksek: bir yanda kaya duvarı, diğer yanda bariyer ve aşağıya doğru geniş manzara
- Odak noktası: aşağıdaki liman. Liman sahnesindeki aynı vinçler ve turuncu ışıklar buradan da görünmeli, böylece iki bölge birbirine bağlanır.
- Yüzeyler: daha yıpranmış asfalt (çatlak ve yama daha fazla), paslı metal bariyer ve ahşap direkler, toprak yol kenarı
- Prop'lar: tek katlı küçük kulübeler (birinde mor vurgu ışığı), elektrik direkleri ve kablolar, seyrek ağaç ve çalılar
- Işık: kulübe lambaları dışında yapay ışık neredeyse yok. Asıl ışık ay ışığı ve aşağıdaki limanın parıltısı.
- Ton: liman referansından biraz daha sıcak (paslı bariyer, kahverengi toprak). Gökyüzü ve gece rengi aynı kalmalı.
- Performans uyarısı: ağaç, çalı ve kaya bu bölgenin en pahalı kısmı. Ağaçlar seyrek olacak, uzaktaki bitkiler basit siluet olarak kalacak, foliage yoğunluğu düşük tutulacak.

### Ortak kurallar (iki bölge de)
- Gökyüzü, yıldızlar ve ufuktaki mavi pus aynı
- Kuru, mat asfalt ve eski lastik izleri
- Renkli ışık sadece küçük vurgu (mor ve camgöbeği)
- Elektrik direkleri ve kablolar iki bölgede de var ve sahneyi birbirine bağlıyor

## Bilinçli farklar (referanstan alınmayacak şeyler)
- "NIGHT FREIGHT" yazısı birebir kopyalanmayacak (kendi tabelamızı yapabiliriz)
- KARAR BEKLİYOR: çatı ve zemindeki camgöbeği neon şeritler referansta yok. Oyunun kimliği mi, kaldırılacak mı? Kullanıcı karar verecek.

## Teknik sınırlar
- Hedef donanım: RTX 3050 4 GB laptop GPU (Monster Abra A5)
- Hedef performans: 1080p / 60 fps
- Motor ve sürüm: Unreal Engine 5.8, C++ + Blueprint
- Pahalı özellikler: volumetrik sis kapalı. Uzaktaki liman ışıkları gerçek ışık değil emissive materyal olacak. Yansımalar sınırlı.
- Kapsam dışı: PCG, World Partition, yeni karakter. Asset'ler lisansı temiz olmalı (oyun itch.io'da yayınlanacak); her asset ASSET_REGISTRY.md'ye yazılır.
- Teslim: hediye build 2026-12-10. Çevre işi en fazla 1–2 gün sürecek.

## Kamera açıları (karşılaştırma için hep aynı açılar kullanılır)
1. Başlangıç noktası, araç arkası kamera, limana doğru bakış (ilk karşılaştırma bu açıyla yapıldı)
2. Tepe yolu virajı, araç arkası kamera, bariyer sağda ve liman aşağıda görünecek şekilde (tam konum ilk tepe yolu incelemesinde belirlenecek)
