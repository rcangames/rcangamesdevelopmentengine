# RGDE Mimarisi

## 1. Katmanlar

```
┌──────────────────────────────────────────────────────────────┐
│  Editör (UE5 Slate)                                          │
│  Plugins/RGDEEditor  — panel, tema, menü                     │
├──────────────────────────────────────────────────────────────┤
│  RCAN köprüleri (UE5 modülleri)                              │
│  RCANCore (geçiş noktası) · RGT · RCSR · RCMT · RCPT · RCNI  │
├──────────────────────────────────────────────────────────────┤
│  Çekirdek (motor-bağımsız C++17)                             │
│  Engine/Core — modül kaydı, kalite, bellek, AI, build, proje  │
├──────────────────────────────────────────────────────────────┤
│  Unreal Engine 5.4+                                          │
│  Render (Lumen/Nanite/VSM/RT) · Fizik · Animasyon · World     │
└──────────────────────────────────────────────────────────────┘
```

**Neden motor-bağımsız çekirdek?** Motorun karar mantığı (hangi modül hangi sırada
yüklenir, 4 GB VRAM'de hangi ayar açılır, hangi varlık bellekten atılır) UE5
gerektirmez. Bu katman `g++`/`cl` ile saniyeler içinde derlenip test edilir; UE5
derlemesi (dakikalar) yalnızca entegrasyonu doğrular. Aynı kod `rgde-cli` ile
UE5 kurulmadan da çalışır.

**Neden statik kütüphane?** UnrealBuildTool yalnızca modül klasörü altındaki
`.cpp` dosyalarını derler. `Engine/Core` bu yüzden önceden derlenip
`Build/Native/<Platform>/` altına bırakılır ve `RCANCore.Build.cs` tarafından
linklenir (`PublicIncludePaths` + `PublicAdditionalLibraries`).

## 2. Çekirdek modüller

| Başlık | Sorumluluk | Test |
| --- | --- | --- |
| `Types.h` | `Guid`, `FString`, dize yardımcıları | ✓ |
| `Json.h` | Bağımlılıksız JSON okuyucu/yazıcı | ✓ |
| `ModuleRegistry.h` | Modül kaydı, topolojik sıra, döngü tespiti, geri almalı başlatma | ✓ |
| `ModuleCatalog.h` | Motorun bildiği tüm modüller + bağımlılık kapanışı | ✓ |
| `AssetRegistry.h` | Varlık sınıflandırma, bağımlılık grafiği, kopya/eksik tespiti | ✓ |
| `PerformanceMonitor.h` | Kare örnekleri (geçerlilik işaretli), P50/P95, darboğaz sınıfı, öneriler | ✓ |
| `MemoryBudget.h` | RAM/VRAM bütçesi, LRU + öncelik tahliyesi | ✓ |
| `QualityProfiles.h` | Donanım kademesi, RGT/RCSR/RCFG ayar çözümleme | ✓ |
| `RendererBindings.h` | Çözülen profil → UE5 CVar eşlemesi (motor-bağımsız, testli) | ✓ |
| `NeuralBehavior.h` | NPC durum makinesi, histerezis, hafıza | ✓ |
| `BuildConfig.h` | Derleme doğrulama, UBT/RunUAT komut üretimi | ✓ |
| `ProjectDescriptor.h` | `.rgdeproj` oku/yaz/doğrula | ✓ |

Testler: `Tests/test_main.cpp` (382 kontrol). Çalıştırma: `make test`.

## 3. Modül yaşam döngüsü

`ModuleRegistry` üç faz tanır: `Core → Runtime → Editor`. Yükleme sırası:

1. Etkin modüller (faz, ad) sırasına göre köklenir.
2. Her modül için DFS: **bağımlılıklar önce** yüklenir (deterministik).
3. Döngü veya tanımsız bağımlılık → hata, hiçbir modül başlatılmaz.
4. Başlatma sırasında bir modül `false` dönerse, o ana kadar başlatılanlar
   **ters sırada kapatılır** (kısmi durum bırakılmaz).

Bu davranış `TestModuleRegistry` içinde olay sırası doğrulanarak test edilir.

`ModuleCatalog::ApplyProjectModuleSelection` bir modül seçildiğinde
bağımlılıklarını **otomatik etkinleştirir** ve bunu uyarı olarak raporlar; böylece
proje dosyasında eksik bağımlılık yüzünden motor açılmaz hale gelmez.

## 4. Veri akışı: kalite profili

```
Donanım bilgisi (VRAM, RT/FG desteği, konsol?)
        │
        ▼  DetectHardwareTier
Console / HighEnd / MidRange / LowEnd
        │
        ▼  ResolveProfile(profil, donanım)
GraphicsSettings + ResolutionSettings + Notes[]
        │
        ├─ UE5: URCANGraphicsSettings::ResolveForHardware  → Blueprint
        └─ UE5: URCANUpscalerSettings::ComputeInternalResolution → r.ScreenPercentage
```

Desteklenmeyen özellik *sessizce açılmaz*: kapatılır ve `Notes` içine gerekçe
yazılır (ör. "Lumen kapatıldı: düşük VRAM sınırı"). Her düşürme kuralı testlidir.

## 5. Klasör → modül eşlemesi

İstenen klasör ağacı ile UE5'in zorunlu yerleşimi çakıştığında UE5 kuralları
korunur, istenen klasörler işlevsel karşılıklarına bağlanır:

| İstenen klasör | Gerçek konum | Neden |
| --- | --- | --- |
| `Engine/Core` | `Engine/Core` | Aynı; motor-bağımsız çekirdek |
| `Engine/Rendering`, `Physics`, `Audio`, `Animation`, `AI`, `Memory`, `World` | `Plugins/RCAN/Source/RCAN*` | UE5 modülleri eklenti olmak zorunda; RCAN teknolojileri UE5 alt sistemlerini genişletir |
| `Editor/UI`, `Panels`, `Scene`, `BuildManager` | `Plugins/RGDEEditor/Source/RGDEEditor` | Editör kodu UE5 editör modülü olmalı |
| `RCAN/RGT`, `RCFG`, … | `Plugins/RCAN/Source/RCANRGT` … | Aynı gerekçe; her teknoloji ayrı UE modülü |
| `Runtime`, `Templates`, `Projects`, `Tests`, `Build`, `Documentation` | Aynı | Doğrudan kullanılıyor |
| `Engine/Networking` | — | Henüz yok; Aşama 10+ |

## 6. Genişletme noktaları

- **Yeni RCAN teknolojisi:** `ModuleCatalog.cpp`'ye descriptor ekle, ayrı UE modülü
  aç, `RCAN.uplugin`'e kaydet, `Build.cs`'te `RCANCore`'a bağımlı ol.
- **Yeni editör paneli:** `FRGDEEditorModule::StartupModule` içinde
  `RegisterNomadTabSpawner` + `RegisterMenuEntries`.
- **Yeni kalite kuralı:** `QualityProfiles.cpp` → `ResolveProfile`; kuralı
  `Tests/test_main.cpp` içinde doğrula (gerekçe metni dahil).
- **Yeni derleme hedefi:** `BuildConfig.h` enumu + `ValidateBuildRequest` kuralı.
