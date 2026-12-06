# RCAN Teknoloji Entegrasyon Planı

Her RCAN teknolojisi **ayrı bir UE5 modülü** olarak geliştirilir ve
motor-bağımsız çekirdekteki doğrulanmış mantığı kullanır. Durum tablosu
kasıtlı olarak muhafazakârdır: yalnızca derlenmiş ve test edilmiş iş "tamam"
sayılır.

## Durum tablosu

| Teknoloji | Çekirdek (test edilir) | UE5 modülü | Durum | Aşama |
| --- | --- | --- | --- | --- |
| **RGT** — Graphics | `QualityProfiles` + `RendererBindings` (CVar eşlemesi) | `RCANRGT` (`URCANGraphicsSettings::ApplyToRenderer`) | Çekirdek ✓ · UE5 yazıldı, derlenmedi | 7 |
| **RCFG** — Frame Generation | `ResolutionSettings.bFrameGeneration` (destek kapısı) | — | Çekirdek kısmi · UE5 yok | 7 |
| **RCSR** — Super Resolution | `ApplyUpscalerPreset`, ölçek tablosu | `RCANRCSR` (`URCANUpscalerSettings`) | Çekirdek ✓ · UE5 yazıldı, derlenmedi | 7 |
| **RCNI** — Neural Intelligence | `NeuralBehavior` (durum makinesi, hafıza, histerezis) | `RCANRCNI` (`URCANBehaviorComponent`) | Çekirdek ✓ · UE5 yazıldı, derlenmedi | 9 |
| **RCPS** — Physics | — | — | Yok | 8 |
| **RCWT** — World | — | — | Yok | 10 |
| **RCAT** — Audio | — | — | Yok | 8 |
| **RCMT** — Memory | `MemoryBudget` (bütçe, LRU+öncelik tahliye) | `RCANRCMT` (`URCANMemorySubsystem`) | Çekirdek ✓ · UE5 yazıldı, derlenmedi | 11 |
| **RCPT** — Performance | `PerformanceMonitor` (geçerlilik işaretli ölçüm, P95, darboğaz, öneriler) | `RCANRCPT` (`URCANPerformanceSubsystem`) | Çekirdek ✓ · UE5 yazıldı, derlenmedi | 11 |

"UE5 yazıldı, derlenmedi" = kaynak mevcut ve UE5 API'lerine göre yazıldı, ancak
bu ortamda Unreal Engine bulunmadığı için **hiç derlenmedi**. İlk UE5
derlemesinde düzeltme gerekebilir.

## Teknoloji bazlı plan

### RGT — RCAN Graphics Technology
**Çekirdek:** Profil (Low→Ultra) + donanım kademesi → nihai ayarlar. Kurallar:
RT desteği yoksa RT/path tracing kapatılır; <6 GB VRAM'de path tracing kapanır;
LowEnd'de Lumen/Nanite kapanır; Ultra + ≥16 GB + RT varsa path tracing açılır.
Her kapatma `Notes`'a gerekçe yazar. **Testli.**
**UE5:** `URCANGraphicsSettings` UE5 render bayraklarını (Lumen, Nanite, VSM,
RT, path tracing, shadow/post-process kalitesi, RCSR ölçeği) çözer ve
`ApplyToRenderer()` ile çalışma zamanında CVar'lara yazar (Lumen yöntemi,
`r.Nanite`, `r.Shadow.Virtual.Enable`, `r.RayTracing*`, `r.PathTracing`,
`r.ScreenPercentage`, `sg.*`). Eşleme çekirdekteki `BuildRendererCVars`
fonksiyonundadır ve testlidir; UE5 tarafı yalnızca `IConsoleManager` ile yazar.
Eksik CVar'lar `FRCANRendererApplyResult.Missing` ve log ile raporlanır; önceki
değerler saklanır ve `RevertRenderer()` ile geri alınır. RCFG bir CVar olmadığı
icin sahte atama üretilmez. **Sınır:** bu kod UE5'te derlenmedi.
**Sınır:** RGT kendi render geçişlerini (özel post-process, materyal katmanı)
henüz içermiyor; bunlar Aşama 7'nin ikinci yarısıdır.

### RCFG — RCAN Frame Generation
**Çekirdek:** Yalnızca donanım destekliyorsa ve RCSR açıksa etkinleşir; kapalıysa
`GeneratedFrameCount = 0`. **Testli** (destek yok → açılmaz).
**UE5:** Yok. Gerçek kare üretimi sürücü/API entegrasyonu gerektirir (DLSS-FG,
FSR-FG veya platforma özel). Üçüncü taraf SDK lisansı netleşmeden
uygulanmayacak.

### RCSR — RCAN Super Resolution
**Çekirdek:** Kalite→ölçek tablosu (performance 0.50, balanced 0.58, quality 0.67,
native 1.0), dahili çözünürlük hesabı, keskinlik. **Testli.**
**UE5:** `URCANUpscalerSettings::ComputeInternalResolution` → `r.ScreenPercentage`.
**Sonraki adım:** temporal geçmiş / hareket vektörü tabanlı özel upscaler
(Aşama 7); o zamana kadar UE5'in TSR'si kullanılır.

### RCNI — RCAN Neural Intelligence
**Çekirdek:** 7 durumlu deterministik beyin; görünürlük, mesafe, tehdit, ses,
sağlık girdileri; 6 saniyelik hafıza; histerezis ile durum titremesi engellenir.
**Testli** (attack/chase/flee/hafıza sönümü/determinizm).
**UE5:** `URCANBehaviorComponent` her karede görüş hattı (line trace) ölçer,
beyni besler, durumu Blueprint'e açar.
**Sınır:** "Neural" adı hedefi belirtir; şu an kural tabanlı doğrulanabilir bir
model var. Öğrenen model entegrasyonu Aşama 9'un ikinci yarısıdır ve mevcut API
korunacaktır.

### RCPS — RCAN Physics
Yok. UE5 Chaos kullanılacak: araç fiziği (`ChaosVehicle`), yıkılabilir nesneler
(`GeometryCollection`), kumaş (`ChaosCloth`). RCPS bunların *ayar ve bütçe*
katmanı olacak (LOD, simülasyon mesafesi, substep yönetimi). Aşama 8.

### RCWT — RCAN World
Yok. UE5 World Partition + HLOD üzerine: prosedürel arazi, hava durumu, gece-gündüz,
popülasyon/trafik bütçesi. `MemoryBudget` ile VRAM'e bağlanacak. Aşama 10.

### RCAT — RCAN Audio
Yok. UE5 MetaSounds + 3B konumlandırma üzerine miksaj/oklüzyon katmanı. Aşama 8.

### RCMT — RCAN Memory Technology
**Çekirdek:** RAM/VRAM bütçesi; yerleştirme sırasında düşük öncelik + en eski
kullanım (LRU) tahliyesi; bütçeden büyük varlık reddedilir; tahliye sonrası hâlâ
sığmıyorsa **hiçbir şey değişmez**. **Testli.**
**UE5:** `URCANMemorySubsystem` (Blueprint erişimli). **Sonraki adım:** gerçek
varlık streaming'i (async load handle'ları) bu bütçeye bağlamak.

### RCPT — RCAN Performance Technology
**Çekirdek:** 240 karelik pencere, ortalama/P50/P95/min/max, darboğaz sınıfı
(CPU/GPU/dengeli), kural tabanlı öneriler (draw call, üçgen, VRAM, RAM, P95
hitch). **Testli.**
**UE5:** `URCANPerformanceSubsystem` ölçümü STATS global'lerine bağlı olmadan
yapar: kare suresi `FApp::GetDeltaTime`, oyun iş parçacığı süresi
`FCoreDelegates::OnBeginFrame`→`OnEndFrame` arası `FPlatformTime` ölçümü, GPU
süresi `GGPUFrameTime` (RHI, CPU çevrimi → ms), RAM `FPlatformMemory`.
**Bilinmeyen ölçümler:** render thread, draw call, üçgen ve VRAM için bu
ortamda güvenilir, STATS'siz kaynak yoktur. Bu alanlar 0 olarak ortalamaya
girmez; örnekte `ValidMetrics` ile işaretlenmez ve istatistik `bHasValue=false`
(arayüzde "bilinmiyor") döndürür. Darboğaz sınıflandırması eksik ölçümde
"Unknown" olur ve GPU iddiası üretilmez. Platform profiler entegre edilince
`SetExternalTimings()` ile gerçek değerler beslenebilir. **Sınır:** bu kod UE5'te
derlenmedi.

## Bağımlılık grafiği

```
Engine.Core
├── RCAN.RCMT ── RCAN.RCPT
│                   └── Editor.PerformanceMonitor
├── RCAN.RGT ── RCAN.RCSR ── RCAN.RCFG
│    └── Editor.Viewport
├── RCAN.RCNI
├── RCAN.RCPS
├── RCAN.RCWT (RGT'ye bağımlı)
├── RCAN.RCAT
└── Editor.UI ── (diğer tüm Editor.* modülleri)
```

Bu grafik `ModuleCatalog.cpp` içinde tek kaynak olarak tanımlıdır ve
`rgde-cli modules` tarafından çözülür.
