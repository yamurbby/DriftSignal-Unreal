# Sanat incelemesi — 2026-12-03, tur 1

Genel benzerlik: 3 / 10. Gökyüzü ve gece rengi doğru. Ama sahne boş kutulardan, neon şeritlerden ve ayna gibi ıslak bir zeminden oluşuyor. Referansın gerçekçi, kuru ve detaylı liman havası henüz yok.

Kamera notu: referans göz hizasından geniş açıyla çekilmiş, bizimki araç arkası kamera. Karşılaştırma havaya göre yapıldı, birebir kadraja göre değil.

## Öncelikli farklar
| # | Alan | Referansta | Bizde | Önerilen düzeltme | Etki | Maliyet |
|---|------|-----------|-------|-------------------|------|---------|
| 1 | Renk / ışık | Neon yok; renkli ışık sadece küçük vurgu (mor pencere, minik camgöbeği lamba) | Çatı ve zeminde parlak camgöbeği şeritler sahneye hâkim | Şeritleri kaldır ya da çok kıs (emissive ~%10–20). Camgöbeğini tek tük küçük lambalara indir. **Bilinçli fark olabilir, kullanıcı karar verecek** | Yüksek | Düşük |
| 2 | Işık | Duvar lambası dar, sıcak (#FFE2B8) bir havuz yapıyor; duvarın çoğu gölgede | Sağ duvar bembeyaz, aşırı pozlanmış; ışık havuzu tüm duvarı kaplıyor | Lamba şiddetini düşür, Attenuation Radius'u küçült, rengi sıcak beyaza çek. Post Process'te Auto Exposure'ı sabitle (Min = Max) ki sahne gece gibi kalsın | Yüksek | Düşük |
| 3 | Yüzey | Kuru, mat, çatlaklı asfalt; üzerinde lastik izleri | Islak, ayna gibi yansıyan zemin | Asfalt roughness'ını ~0.75–0.9'a çıkar, yansımayı kaldır. Lastik izi decal'ları ekle (drift oyununa tam uyar). Bonus: yansıma maliyeti de düşer | Yüksek | Düşük |
| 4 | Atmosfer / kompozisyon | Yolun sonunda deniz, vinç siluetleri ve turuncu liman ışıkları var; ufukta mavi pus | Yol karanlık bir boşlukta bitiyor, arka plan yok | Yolun sonuna düz bir deniz yüzeyi koy. Uzağa basit vinç siluetleri ve turuncu emissive noktalar ekle (gerçek ışık değil). Exponential Height Fog'u düşük yoğunlukta, soğuk mavi inscattering ile aç | Yüksek | Orta |
| 5 | Siluet / prop | Babalar, elektrik direkleri ve kablolar, çit, merdiven, korkuluk, bordür, saçak | Düz yol, düz duvar; birkaç varil ve modern sokak lambası | Bordür + beyaz kenar şeridi, sıra sıra babalar, 3–4 elektrik direği ve kablo, bir çit. Kavisli modern lambaları duvara monte lambalarla değiştir | Yüksek | Orta |
| 6 | Materyal | Sol bina kaba beton, sağ bina koyu oluklu metal | Dokusuz, tek renk düz kutular | Fab'daki ücretsiz Megascans beton ve metal sac materyallerini uygula (lisansını kontrol et, ASSET_REGISTRY'ye yaz). İki binayı birbirinden ayır: biri açık beton, biri koyu metal | Orta | Düşük |
| 7 | Işık | Sol üstten gelen soğuk ay ışığı, yumuşak gölgeler | Belirgin bir ana yön yok, ışık sadece lambalardan geliyor | Directional Light: soğuk mavi, düşük şiddet, sol üstten açılı; gölgeler yumuşak | Orta | Düşük |
| 8 | Detay | Kapıların üstünde saçak, borular, yerde kablolar, elektrik kutuları | Kepenkler düz plakalar | Kepenklere oluklu doku, üstlerine saçak; sağ binaya birkaç dış boru | Düşük | Orta |

## Doğru olanlar (korunacak)
- Gökyüzü rengi ve yıldızlar referansa çok yakın
- Mor vurgu ışığı (sağdaki kapının yanında) referanstaki mor pencereyle aynı dilde
- Bina ölçeği ve sokak genişliği uygun
- HUD (minimap, Clarity göstergesi, SHALLOW/MID/DEEP) bu incelemenin kapsamı dışında

## Belirsiz / kullanıcıya sorulacak
- Camgöbeği neon şeritler oyunun kimliğinin bir parçası mı (HUD'daki renkle bağlantılı), yoksa kalkabilir mi? 1. madde buna bağlı.
- Islak zemin bilinçli bir tercih miydi? Konsept incelemesi neon + ıslak asfaltı "jenerik" diye işaretlemişti; referans da kuru zemin kullanıyor.

## Önerilen ilk tur (en yüksek etki, en düşük maliyet)
1, 2, 3 ve 7. maddeler. Hepsi ayar düzeyinde değişiklik, birkaç saatte biter, yeni asset gerektirmez.
