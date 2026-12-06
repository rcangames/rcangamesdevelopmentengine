# RGDE Yol Haritası

Her aşama "teslim edilebilir" + "kabul kriteri" olarak tanımlıdır. Bir aşama,
kabul kriteri **ölçülebilir şekilde** sağlanmadan tamamlanmış sayılmaz.

## Aşama 1 — UE5 kaynağı ve geliştirme ortamı
- **Teslim:** UE5 5.4 kaynağı, VS2022 derlemesi, `.uproject`, `Target.cs`, `Build.cs`,
  çekirdek statik kütüphane iş akışı, `Scripts/BuildCore.*`, `Documentation/Setup.md`.
- **Kabul:** `Scripts/BuildCore.bat` temiz makinede `.lib` üretir; `RGDEEditor`
  hedefi hatasız derlenir; editör açılır.
- **Durum:** Çekirdek iş akışı ✓ (Linux'ta doğrulandı). UE5 derlemesi bu ortamda
  yapılamadı — **açık**.

## Aşama 2 — Ana proje mimarisi ve RCAN modül altyapısı
- **Teslim:** `ModuleRegistry`, `ModuleCatalog`, 16 modüllü katalog, bağımlılık
  kapanışı, geri almalı başlatma, `.rgdeproj` şeması, `rgde-cli`.
- **Kabul:** Modül sırası döngüde hata verir; başarısız başlatma kısmi durum
  bırakmaz; proje dosyası doğrulanır. → **Sağlandı (testli).**

## Aşama 3 — Ana editör arayüzü
- **Teslim:** Koyu metalik tema, dockable panel iskeleti, Window menüsü,
  kısayol sistemi. 15 panelin tamamı.
- **Mevcut:** Tema + modül + 2 panel (Performans, AI Assistant) yazıldı.
- **Kabul:** Tüm 15 panel açılır/kapanır/yeniden boyutlanır; düzen oturumlar arası
  korunur (`.uasset` layout).
- **Durum:** **Kısmi** — 2/15 panel, hiçbiri derlenmedi.

## Aşama 4 — Scene Editor ve Viewport
- **Teslim:** Transform araçları (move/rotate/scale), grid/snap, çoklu seçim,
  undo/redo, sahne kaydet/yükle.
- **Kabul:** 1000 aktörlü sahnede seçim < 16 ms; undo/redo tüm transformları
  kapsar.
- **Durum:** Yok (UE5'in kendi level editorünü sarmalama stratejisi belirlenecek).

## Aşama 5 — Asset Browser ve içerik yönetimi
- **Teslim:** `Engine/Core/AssetRegistry` üzerine UI; import (FBX/OBJ/GLTF/PNG/…),
  LOD üretimi, bağımlılık görünümü, kopya tespiti.
- **Mevcut:** Çekirdek varlık kaydı ✓ (sınıflandırma, bağımlılık, kopya, eksik
  tespiti — testli).
- **Kabul:** 10.000 varlıklı projede tarama < 2 sn.

## Aşama 6 — Blueprint ve C++ entegrasyonu
- **Teslim:** Düğüm tabanlı grafik düzenleyici (UE Blueprint üzerine), C++ köprüsü,
  debugger görünümü.
- **Kabul:** Oluşturulan grafik derlenip PIE'de çalışır.

## Aşama 7 — RCAN Graphics (RGT, RCSR, RCFG)
- **Teslim:** Profil çözümleyici (✓ çekirdek), renderer uygulaması
  (✓ CVar eşlemesi testli, UE5'te derlenmedi), upscaler ölçek yönetimi (✓),
  frame generation kapısı (✓ çekirdek).
- **Kabul:** LowEnd donanımda Lumen/Nanite otomatik kapanır ve gerekçe raporlanır
  (✓ çekirdek); 1080p'de RCSR balanced → 1114×626 dahili çözünürlük (✓ testli).

## Aşama 8 — Physics ve Animation (RCPS, RCAT)
- **Teslim:** Chaos araç fiziği, yıkım, kumaş, ragdoll geçişleri, 3B ses miksajı.
- **Kabul:** 200 araçlık sahnede fizik bütçesi aşılmaz (RCPT ile ölçülür).

## Aşama 9 — RCAN Neural Intelligence
- **Teslim:** Davranış bileşeni (✓), Behavior Tree entegrasyonu, hafıza, LOD'lu
  karar sıklığı; öğrenen model adaptörü.
- **Kabul:** 500 NPC'de AI tick maliyeti < 2 ms (2 çekirdek).

## Aşama 10 — Open World (RCWT)
- **Teslim:** World Partition üzerine prosedürel arazi, hava, gece-gündüz,
  popülasyon/trafik bütçesi.
- **Kabul:** 64 km² dünyada streaming takılması < 2 kare.

## Aşama 11 — Performance ve Memory (RCPT, RCMT)
- **Teslim:** GPU süresi ölçümü (✓ `GGPUFrameTime`, UE5'te derlenmedi),
  bilinmeyen metrik işaretleme (✓ çekirdek), draw call/üçgen sayaçları için dış
  besleme (`SetExternalTimings`), gerçek varlık streaming'i bütçeye bağlama,
  otomatik öneriler (✓ çekirdek).
- **Kabul:** Öneriler ölçümle uyumlu; yanlış pozitif < %10.

## Aşama 12 — AI Assistant
- **Teslim:** Model entegrasyonu (kod/blueprint/materyal önerisi), **onay kapısı**
  (✓ UI), diff önizleme, geri alma.
- **Kabul:** Onaysız hiçbir dosya yazımı olmaz (audit log testi).

## Aşama 13 — Build Manager ve Windows EXE
- **Teslim:** Derleme doğrulama (✓), BuildCookRun üretimi (✓), log/crash toplama,
  paketleme.
- **Kabul:** Temiz makinede `Shipping` `.exe` çalışır.

## Aşama 14 — Test, optimizasyon, kararlılık
- **Kabul:** Çekirdek test kapsamı ≥ %80; 8 saatlik soak testinde çökme yok.

## Aşama 15 — RGDE Developer Preview
- **Kabul:** Dış geliştirici kurulum dokümanıyla 30 dakikada ilk sahnesini açar.

---

## Öncelik sırası (öneri)

1. **UE5 derlemesini yeşile çevirmek** (Aşama 1 açığı) — RCAN modülleri ve editör
   paneli ilk kez gerçekten derlenmeli.
2. Aşama 3'ün kalan 13 paneli (Blueprint/Material/Animation editörleri UE5
   editörlerini sarmalayacak).
3. Aşama 7 RGT renderer uygulaması (çekirdek hazır).
4. Aşama 13 Build Manager (çekirdek komut üretimi hazır).
