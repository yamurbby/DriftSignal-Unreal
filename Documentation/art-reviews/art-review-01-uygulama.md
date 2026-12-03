# Uygulama raporu: art-review-01, tur 1 (2026-12-03)

Uygulanan maddeler: 1, 2, 3 ve 7. Her madde ayrı bir scene-builder çalışmasıyla, Unreal MCP üzerinden uygulandı. C++ değişmedi, derleme gerekmedi. Commit yapılmadı.

Sahibin kararları (2026-12-03):
- Neon şeritler kaldırılmayacak, emissive %15'e indirilecek.
- Sokak lambaları sıcak beyaz (#FFE2B8) olacak. Bu karar CLAUDE.md'deki "şehir ışığı çoğunlukla elektrik mavisi" kuralının önüne geçiyor.
- Zemin kuru ve mat olacak. Lastik izleri için şimdilik decal eklenmeyecek, sadece liste çıkarılacak.

Karşılaştırma kamerası: editör görüş alanında konum (0, −7000, 300) cm, pitch −5, yaw −90, FOV 90. Görüntüler `Saved/MCPShots/art-review-01/` altında (git'te yok). Hepsi editör görüş alanı ya da Simulate görüntüsü. PIE'de, arabanın arka kamerasıyla bakılmadı.

## Değişiklikler

| # | Madde | Ne değişti (eski → yeni) | Nerede | Durum |
|---|-------|--------------------------|--------|-------|
| 1 | Neon şeritler | `NeonBrightness` 0.6 → 0.09 | `Graybox` haritası, `DSGrayboxBuilder_1` | Uygulandı, görüldü |
| 2a | Sokak lambaları (lamba havuzu) | `LampIntensityCandelas` 180 → 110, sonra 350 (aşağıdaki düzeltmeye bakın); `LampColor` mavi (0.45, 0.62, 1.0) → #FFE2B8 (1.0, 0.761, 0.479 lineer); `LampRadiusMeters` 24 → 12; `LampOuterConeDegrees` 55 → 32; `LampInnerConeDegrees` 8 → 12 | `DA_NightLook` | Uygulandı, Simulate'te görüldü |
| 2b | İskele lambası | `Intensity` 2500 → 700 lm; renk soğuk beyaz → #FFE2B8; `AttenuationRadius` 1500 → 1000 cm; koni 62/30 → 40/20 | `Graybox`, `SpotLight_0` (NF_DockLamp) | Uygulandı |
| 2c | Lamba başlarının parlaması | `LampHeadColor` (0.62, 0.80, 1.0) → (1.0, 0.761, 0.479) | `DSGrayboxBuilder_1` | Uygulandı, görüntüde hâlâ beyaza yakın (parlaklık 1.5) |
| 2d | Pozlama | Değişiklik yok. Zaten sabit (manuel, `ExposureCompensation` 1.9) | `ADSNightLook` / `DA_NightLook` | Kontrol edildi |
| 3a | Yol ve pad asfaltı | `RoadRoughness` 0.18 → 0.85 | `DSGrayboxBuilder_1` | Uygulandı, görüldü |
| 3b | Büyük zemin | `GroundRoughness` 0.6 → 0.85 | `DSGrayboxBuilder_1` | Uygulandı |
| 3c | Fab yol ve pad kaplamaları | `WetMaxRoughness` 0.25 → 1.0 (dokunun kendi roughness'ı kalır) | `DA_DistrictDressing` | Uygulandı |
| 3d | Fab zemin kaplamaları | `GroundMaxRoughness` 0.30 → 1.0 | `DA_DistrictDressing` | Uygulandı |
| 3e | Su birikintisi decal'ları | `PuddlesPerPad` 3 → 0 (liste yerinde, geri açmak için 3 yapmak yeterli) | `DA_DistrictDressing` | Uygulandı |
| 7a | Ay yönü | `MoonRotation` (pitch −45, yaw 200) → (pitch −30, yaw 330) | `DA_NightLook` | Uygulandı, görüldü |
| 7b | Gökyüzündeki ay diski | `MoonDirection` (0.9077, 0.3304, 0.2588) → (−0.8365, 0.4830, 0.2588) | `M_DS_NightSky` | Uygulandı |
| 7c | Deniz parıltıları | `MoonDirection` aynı yeni değer | `M_DS_Water` | Uygulandı, deniz yakından görülmedi |
| 7d | Yumuşak gölge | Değişiklik yok (aşağıya bakın) | | Atlandı |

Dokunulmayanlar: deniz roughness'ı (`WaterRoughness` 0.65), ay şiddeti (0.32 lux) ve rengi, sinyal kolonları ve halkaları, HUD, mor servis penceresi, üçüncü taraf Fab asset'leri.

Kaydedilen asset'ler: `Graybox.umap`, `DA_NightLook`, `DA_DistrictDressing`, `M_DS_NightSky`, `M_DS_Water`.

## Sonuç (açı 1, görüntüye göre)
- Neonların parlaması ve bloom'u gitti. Şeritler hâlâ okunaklı mavi çizgiler olarak duruyor.
- Zemindeki ayna gibi yansımalar ve uzun ışık yansımaları tamamen kalktı.
- Ay artık sol üstten geliyor. Sol bina caddenin yarısına yumuşak, çapraz bir gölge düşürüyor. Sağ duvar ay ışığı alıyor, sol duvar gölgede. Sağ-sol kontrastı arttı.
- Lamba havuzları dar ve sıcak, ama sadece Simulate/PIE'de görünüyor. Lamba havuzu ışıkları oyuncu kamerasına en yakın lambalara yerleşiyor.

## Açık kalan sorunlar (sahibin kararı gerekiyor)
1. **Duvarlar hâlâ çok açık.** Kaynak lambalar değil. Sebep ortam ışığı: sky light 0.24, ay 0.32 lux, sabit pozlama telafisi +1.9 ve açık renkli duvar materyali. Ay yön değiştirince açık duvar soldan sağa geçti. Seçenekler:
   - `DA_NightLook` içinde `ExposureCompensation` değerini düşürmek;
   - `SkyLightIntensity` değerini düşürmek;
   - duvarları koyu malzemeye geçirmek (madde 6).
2. **Asfalt neredeyse siyah.** Ölçülen piksel değerleri yaklaşık (4, 6, 12). ART_DIRECTION'daki #2A2D32–#3A3D42 aralığından çok daha koyu. Islak yansımalar zemini aydınlık gösteriyordu, kalkınca gerçek tonu ortaya çıktı. Asfaltın albedo'su ya da ortam ışığı ayarlanmalı. Bu ayar 1. sorundaki ışık ayarıyla birlikte ele alınmalı.
3. **Yumuşak gölge.** Proje cascaded shadow ve PCF filtresi kullanıyor. Bu kurulumda `LightSourceAngle` gölge kenarını yumuşatmıyor. Kenar zaten oldukça yumuşak. Daha yumuşak gölge için iki yol var:
   - PCSS (`r.Shadow.FilterMethod 1`, 5.8'de deneysel, GPU maliyeti var);
   - C++ ile ayarı `UDSNightLookSettings`'e açmak.
4. **Lamba başları beyaz görünüyor.** Renk değeri sıcak, ama 1.5 parlaklıkta pozlamayla beyaza patlıyor. Pozlama düşerse kendiliğinden düzelebilir.
5. **Tabela neon çerçeveleri de söndü.** Şeritlerle aynı `NeonBrightness` değerini kullanıyorlar. Ayrı tutmak için C++'ta ayrı bir parlaklık değeri gerekir.
6. **CLAUDE.md renk kuralı.** "City light is mostly electric blue" satırı sokak lambaları için artık geçerli değil. Güncellenmesi önerilir. Sahibin onayıyla yapılmalı.

## Düzeltme: lamba havuzu görünmüyordu (2026-12-03, sahibin PIE görüntüsü)
- Sahibin görüntüsünde lambanın altı karanlıktı, arabanın ~10 m önünde ise bir ışık şeridi vardı. Bu şerit lamba değil, büyük olasılıkla arabanın farları: 1500 cd, 4° aşağı bakıyor ve yere yaklaşık 10 m önde değiyor. Mat zeminde artık bir leke olarak görünüyor.
- 110 cd'de lamba havuzu farların ve ay ışığının yanında kayboluyordu. `DA_NightLook` `LampIntensityCandelas` 110 → 350 yapıldı, kaydedildi. Renk, yarıçap ve koni aynı kaldı.
- PIE'de görülmedi. Kontrol: lambanın altında dar, sıcak bir havuz olmalı. Arabayla birlikte hareket eden şerit farlardır.

## Düzeltme: lamba direkleri ışıktan ~9 m kaymıştı (2026-12-03)
- Fab'dan gelen `Street_Light_A_05` modelinin pivotu direkten yaklaşık 3.66 m uzakta. Model 7.5 m'ye ölçeklenince bu kayma yaklaşık 9 m oluyor. Dresser pivotu direğin dibi sandığı için direkler, ışıkların bulunduğu lamba noktalarından ~9 m yanda duruyordu.
- C++'a yeni bir ayar eklendi: `UDSDistrictDressing::StreetLightPoleOffsetCm`, varsayılanı (0, 365.8, 0). Dresser artık direğin dibini lamba noktasına oturtuyor. `StreetLightYawOffset` 90'da kaldı; −90 denendi ve geri alındı.
- `Build.bat` ile derlendi, başarılı. Editörde ve PIE'de henüz görülmedi.

## Lastik izi decal listesi (eklenmedi, bir şey indirilmedi)
| Decal | Amaç | Boyut | Doku | Yer |
|-------|------|-------|------|-----|
| Uzun drift yayları | Ana "burada biri drift attı" izi | 8–15 m uzunluk, 0.25–0.35 m genişlik, çift iz, aralık ~1.6 m | Kenara doğru yumuşayan koyu kauçuk şerit, boyunca incelen yoğunluk | Liman döngüsünün köşeleri, sağa dönüş şevronlarının girişi, tepe yolu virajları |
| Kısa fren izleri | Durma ve giriş noktaları | 2–5 m, düz, çift iz | Başı açık, sonu koyu şerit | Başlangıç yolunun sonu, iskele ucu, sinyal pad'lerinin girişleri |
| Donut halkaları | Sinyal pad'lerinde oyun hissi | 4–6 m çap, 2–3 iç içe halka | Üst üste binen dairesel izler | First Contact ve diğer sinyal pad'leri |
| Soluk üst üste binen lekeler | Tekrarı kırmak | 6–10 m, düzensiz | Düşük opaklıkta kauçuk kirliliği | Pad ortaları, köşe tepe noktaları |
| Tek iz parçaları (isteğe bağlı) | Aradaki boşlukları doldurmak | 1–3 m | Kısa tek şerit | Yaylar ve fren izlerinin arası |

Notlar:
- Hepsi tek bir atlasa (örneğin 2048×1024) sığabilir.
- Deferred decal kullanılmalı (Color + Roughness, roughness ~0.6, iz hafif parlak kalsın). Fade Screen Size ayarlanmalı. Toplam decal sayısı 40–60'ı geçmemeli.
- Lisansı temiz kaynak seçenekleri:
  - editörde prosedürel maske (mevcut `UDSSkidMarkComponent` görünümünü temel alarak);
  - CC0 dokular (ambientCG, Poly Haven).
- Eklenen her doku `Documentation/ASSET_REGISTRY.md` dosyasına yazılmalı.

## Test ve performans
- Doğrulama sadece MCP üzerinden, editör görüş alanı ve Simulate görüntüleriyle, Medium önizleme seviyesinde yapıldı. Kontrol edilenler: haritadan geri okunan değerler ve önce/sonra görüntüleri.
- Test edilmeyenler: PIE'de sürüş, arka kamera, Low ve High kalite, başlık sahnesi, deniz yakından, tepe yolu (açı 2).
- Performans ölçülmedi. Beklenti: yüksek roughness yolda ve zeminde SSR maliyetini düşürür. 9 su birikintisi decal'ının kalkması decal geçişini hafifletir. Lamba ışıklarının yarıçapı küçüldü. Yeni ışık ya da gölge eklenmedi.

## Sonraki adım
PIE'de açı 1'den (başlangıç noktası, arka kamera, limana bakış) yeni bir ekran görüntüsü alıp art-critic'e vermek. 1. ve 2. sorunlar için ışık ve pozlama kararı vermek.
