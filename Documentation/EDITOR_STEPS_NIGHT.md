# Gece görünümü — editör adımları

Bu adımları sırayla yap. Kod tarafı hazır ve derlendi. Bu adımlar yapılmadan oyun yine çalışır, ama neon parlamaz, asfalt ıslak görünmez ve `EmissiveMeshMaterial` uyarısı devam eder.

Malzeme adları ve parametre adları **birebir aynı** olmalı. Kod onları bu adlarla arıyor.

## Başlamadan önce

1. Editörü kapat ve yeniden aç. `Config/DefaultEngine.ini` değişti: Lumen, ray tracing, virtual shadow maps ve distance fields kapalı.
2. İlk açılışta shader derlemesi uzun sürebilir (sağ altta "Compiling Shaders"). Bitmesini bekle.

## A. Malzemeler (3 adet)

### A1. Klasör

1. Content Browser'da `Content/DriftSignal` klasörüne gir.
2. Boş yere sağ tıkla → **New Folder** → adı `Materials`.

### A2. M_DS_Neon (mavi neon, sinyal halkaları ve fenerler)

1. `Materials` klasöründe boş yere sağ tıkla → **Material** → adı `M_DS_Neon`. Çift tıklayıp aç.
2. Grafikte boş yere sağ tıkla, `VectorParameter` yaz, ekle.
3. Sol taraftaki Details panelinde **Parameter Name** kutusuna tam olarak `Color` yaz.
4. **Default Value**: R `0.05`, G `0.38`, B `1.0`.
5. Ana düğüme (sağdaki büyük düğüm) bak:
   - **Front Material** adlı bir giriş görüyorsan (Substrate açık): ona bağlı bir düğüm varsa onu sil. Boş yere sağ tıkla, `Substrate Unlit BSDF` ekle. Çıkışını **Front Material**'a bağla. `Color` düğümünün beyaz çıkışını Unlit BSDF'nin **Emissive Color** girişine bağla.
   - **Emissive Color** girişi doğrudan ana düğümdeyse: boş yere tıkla, Details'te **Shading Model** = `Unlit` seç. `Color` → **Emissive Color**.
6. Grafikte boş bir yere tıkla (hiçbir düğüm seçili olmasın). Details'te **Usage** bölümünü bul. **Used with Instanced Static Meshes** kutusunu işaretle.
7. Sol üstte **Apply**, sonra **Save**.

Bu malzeme kaydedildiğinde sinyal halkaları ve fenerler bunu kullanır. "EmissiveMeshMaterial … Instanced Static Meshes" uyarısı bu yüzden kaybolur. Motor dosyasına dokunmuyoruz.

### A3. M_DS_WetAsphalt (ıslak asfalt, yollar ve zemin)

1. `Materials` klasöründe sağ tık → **Material** → adı `M_DS_WetAsphalt`. Aç.
2. Sağ tık → `VectorParameter` ekle → **Parameter Name** `BaseColor` → Default Value R `0.045`, G `0.04`, B `0.06`.
3. Sağ tık → `ScalarParameter` ekle → **Parameter Name** `Roughness` → Default Value `0.12`. (Düşük değer = daha ıslak, daha parlak yansıma.)
4. Ana düğüm:
   - **Front Material** varsa: bağlı düğüm yoksa sağ tık → `Substrate Slab` ekle, çıkışını **Front Material**'a bağla. `BaseColor` → Slab'ın **Diffuse Albedo** girişi. `Roughness` → Slab'ın **Roughness** girişi.
   - **Base Color** girişi doğrudan ana düğümdeyse: `BaseColor` → **Base Color**, `Roughness` → **Roughness**.
5. Boş yere tıkla → Details → **Usage** → **Used with Instanced Static Meshes** işaretle.
6. **Apply**, **Save**.

### A4. M_DS_Concrete (beton, depolar, bordürler, korkuluklar, direkler)

1. A3'ü aynen tekrarla, adı `M_DS_Concrete` olsun.
2. Tek fark: `Roughness` Default Value `0.8`.
3. `BaseColor` varsayılanı önemli değil, kod her parçanın rengini kendisi veriyor.

## B. Haritayı geceye çevir

1. `Content/DriftSignal/Graybox` haritasını aç.
2. Outliner'da şunları seç ve **Delete** ile sil: **Directional Light**, **Sky Atmosphere**, **Sky Light**, **Exponential Height Fog**. Varsa **Post Process Volume** da.
   (Silmezsen de oyunda kod onları kapatır. Ama editör görüntüsü o zaman gündüz kalır.)
3. Üstteki **Place Actors** (+ simgesi) → arama kutusuna `DSNightLook` yaz → sahneye sürükle.
4. Details'te Location `0, 0, 0` yap.
5. **Ctrl+S** ile kaydet.

## C. (İsteğe bağlı) Ayarları derlemeden değiştirmek için

1. Content Browser'da `Content/DriftSignal` içinde sağ tık → **Miscellaneous** → **Data Asset**.
2. Açılan listeden `DSNightLookSettings` seç. Adı `DA_NightLook`.
3. Sahnedeki DSNightLook aktörünü seç. Details'te **Settings** kutusuna `DA_NightLook`'u sürükle.
4. Artık ay ışığı, sis, pozlama, bloom, lamba sayısı gibi değerleri `DA_NightLook` içinden değiştirebilirsin.
   - Görüntü çok karanlıksa: **Exposure Compensation**'ı 1 artır (3 → 4).
   - Çok sisliyse: **Fog Density**'yi düşür (0.035 → 0.02).
   - Neon çok parlaksa: Graybox Builder'ı seç, **Look** → **Neon Brightness**'ı düşür.
5. **Save**.

## D. Kontrol

1. Editör görüntüsü: zemin koyu, gökyüzü tepede neredeyse siyah lacivert, ufukta hafif sıcak parlama, yıldızlar ve ay (2026-11-21 itibarıyla `DS_NightSkySphere`). Yollar boyunca direkler, depoların çatı kenarında ince mavi çizgiler, konteyner sahasının etrafında yerde mavi çizgi.
2. **Play** → TUNE IN. Araba ilerledikçe yakındaki lambaların altında mavi-beyaz ışık havuzları yanar. Uzaktakiler yumuşakça söner. Bu bilerek böyle (aynı anda en fazla 4 / 8 / 12 ışık).
3. Turuncu renk sadece sinyal halkalarında ve fenerlerde olmalı. Başka turuncu bir şey görürsen bana söyle.
4. Esc → **GRAPHICS** → LOW / MEDIUM / HIGH değiştir. Yaklaşık yarım saniye içinde gölgeler, yansımalar ve yanan lamba sayısı değişmeli. (Lambalar oyun devam edince yeniden dağılır.)
5. Output Log'da (Window → Output Log) `EmissiveMeshMaterial` uyarısı artık çıkmamalı. `Night look found 73 street lamps.` satırını görmelisin.
6. `stat fps` konsol komutu ile FPS'e bak. Yazdığın sayıyı bana söyle (hangi grafik seviyesinde olduğunu da).
