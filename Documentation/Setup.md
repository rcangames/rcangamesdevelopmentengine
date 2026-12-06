# Kurulum ve Derleme

## 1. Bu depoda doğrulanan kısım (UE5 gerekmez)

Gereksinimler: **g++ 13+** (veya clang/MSVC, C++17) ve **make**.

```bash
make            # libRGDE_CORE.a + rgde-tests + rgde-cli
make test
```

Çıktılar: `Build/Native/Linux/`.

Windows'ta MSVC ile çekirdek kütüphanesi:

```bat
REM "x64 Native Tools Command Prompt for VS 2022" içinden:
Scripts\BuildCore.bat
REM çıktı: Build\Native\Win64\RGDE_CORE.lib
```

## 2. UE5 tarafı için gereksinimler

| Araç | Sürüm | Not |
| --- | --- | --- |
| Unreal Engine | **5.4.x** (kaynak) | `RGDE.uproject` → `EngineAssociation: "5.4"` |
| Visual Studio 2022 | 17.8+ | "Game development with C++", MSVC v143, Windows 11 SDK 10.0.22621 |
| .NET SDK | 6.0 / 8.0 | UnrealBuildTool |
| Git LFS | güncel | Büyük binary varlıklar |
| Git | 2.40+ | |
| Python | 3.9+ | UE5 yardımcı araçları |

Disk: UE5 kaynak + türetilmiş veri için **~150 GB** boş alan önerilir.

### UE5 kaynağını alma

Epic Games hesabınızı GitHub'a bağladıktan sonra:

```bash
git clone --depth 1 -b 5.4 https://github.com/EpicGames/UnrealEngine.git C:/UE_5.4
cd C:/UE_5.4
Setup.bat
GenerateProjectFiles.bat
```

`Setup.bat` ve `GenerateProjectFiles.bat` yalnızca Windows'ta çalışır.

### RGDE'yi derleme

```bat
REM 1) Motor-bağımsız çekirdeği derle (ZORUNLU - önce bu)
Scripts\BuildCore.bat
REM -> Build\Native\Win64\RGDE_CORE.lib

REM 2) UE5 proje dosyalarını üret
"C:\UE_5.4\Engine\Build\BatchFiles\Build.bat" -projectfiles ^
   -project="<depo>\RGDE.uproject" -game -rocket -progress

REM 3) Editörü derle
"C:\UE_5.4\Engine\Build\BatchFiles\Build.bat" RGDEEditor Win64 Development ^
   -Project="<depo>\RGDE.uproject" -WaitMutex

REM 4) Çalıştır
"C:\UE_5.4\Engine\Binaries\Win64\UnrealEditor.exe" "<depo>\RGDE.uproject"
```

Linux'ta (UE5 Linux derlemesi varsa):

```bash
./Scripts/BuildCore.sh
<UE5>/Engine/Build/BatchFiles/Linux/Build.sh RGDEEditor Linux Development \
    -Project="$(pwd)/RGDE.uproject"
```

### Derleme sırası neden önemli?

`RCANCore.Build.cs`, `Build/Native/<Platform>/` altındaki statik kütüphaneyi arar.
Dosya yoksa **uyarı** verir ve UE5 derlemesi `rgde::` sembollerinde bağlama
hatasıyla durur. Çözüm: `Scripts/BuildCore` adımını atlamayın.

## 3. Editörü açtıktan sonra

- `Window → RCAN Performance Monitor` paneli RCPT verisini gösterir.
- `Window → RCAN AI Assistant` paneli önerileri listeler; onay kutusu işaretlenip
  "Onayla ve Uygula"ya basılsa bile **Aşama 12'ye kadar hiçbir dosya değişmez**
  (panel bunu bildirir).
- `Output Log`'da `LogRCAN` kategorisi modül yükleme sırasını listeler:

```
LogRCAN: RGDE module catalog resolved (16 modules):
LogRCAN:    1. Engine.Core                  [Core]
...
```

## 4. Testler

| Test | Komut | Durum |
| --- | --- | --- |
| Çekirdek birim testleri (174 kontrol) | `make test` | ✓ Bu depoda çalıştırıldı |
| UE5 modül derlemesi | yukarıdaki adım 3 | ✗ Bu ortamda UE5 yok |
| Editör paneli | Editörü aç, Window menüsü | ✗ Doğrulanmadı |

## 5. Konsol platformları

| Platform | Gereksinim | Durum |
| --- | --- | --- |
| PS5 | Sony DevNet erişimi + PlayStation SDK (NDA) | SDK olmadan derlenmez; `BuildConfig` bunu engeller |
| Xbox Series X/S | Microsoft GDK + Xbox geliştirici hesabı | Aynı |
| Windows | VS2022 + Windows SDK | Desteklenen ilk hedef |

`rgde-cli build --platform=PS5` komutu SDK bayrağı verilmeden hata döner:

```
HATA: PS5 derlemesi icin platform ureticisinin SDK'si ve gelistirici yetkisi gerekir.
```

## 6. Bu geliştirme ortamı hakkında

Bu kilometre taşı, Unreal Engine **bulunmayan** bir Linux ortamında üretildi.
Sonuç olarak:

- `Engine/Core`, testler ve `rgde-cli` **gerçekten derlendi ve çalıştırıldı**.
- `Source/`, `Plugins/`, `Config/` altındaki UE5 dosyaları **derlenmedi**.
  UE5 API kullanımları belgelenmiş kalıplara dayanır, ancak ilk gerçek derlemede
  küçük düzeltmeler (include sırası, API imzası) gerekebilir.
- Hiçbir ekran görüntüsü/arayüz doğrulaması yapılmadı (editör çalıştırılamadı).
