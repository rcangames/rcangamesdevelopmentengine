# RGDE — RCAN Games Development Engine

Unreal Engine 5 tabanlı, RCAN Games teknolojileriyle genişletilmiş oyun geliştirme
motoru. Bu depo motorun **ilk çalışabilir kilometre taşını** içerir: doğrulanmış
bir çekirdek katman, UE5 entegrasyon iskeleti, editör kabuğu ve dokümantasyon.

## Durum (dürüst özet)

| Katman | Durum | Doğrulama |
| --- | --- | --- |
| `Engine/Core` (motor-bağımsız C++17) | **Çalışıyor** | `make test` → 174 kontrol, 0 hata |
| `rgde-cli` (proje doğrulama, modül sırası, derleme adımları) | **Çalışıyor** | Örnek projede çalıştırıldı |
| UE5 proje iskeleti (`.uproject`, Target/Build.cs, RCAN modülleri) | **Yazıldı, derlenmedi** | UE5 bu ortamda yok |
| Editör teması + 2 panel (Performans, AI Assistant) | **Yazıldı, derlenmedi** | UE5 gerekir |
| Editor'ün diğer 13 paneli, Blueprint, Material, Animation, Build Manager | **Yok** | Yol haritası Aşama 3–13 |
| RCAN RCFG / RCPS / RCWT / RCAT modülleri | **Yok** (planı hazır) | Aşama 7–10 |

UE5 tarafındaki hiçbir dosya bu ortamda derlenmedi; Unreal Engine kaynak kodu ve
Windows/konsol araç zinciri burada bulunmuyor. Ayrıntı: [Documentation/Setup.md](Documentation/Setup.md).

## Hızlı Başlangıç (motor-bağımsız katman)

Gereksinim: `g++` (C++17) ve `make`. Harici kütüphane yok.

```bash
make            # çekirdek kütüphane + testler + CLI
make test       # birim testleri

# Örnek projeyi doğrula ve modül sırasını çöz
./Build/Native/Linux/rgde-cli validate Projects/SampleGame/SampleGame.rgdeproj
./Build/Native/Linux/rgde-cli modules  Projects/SampleGame/SampleGame.rgdeproj
./Build/Native/Linux/rgde-cli catalog

# Derleme adımlarını üret (komutlar çalıştırılmaz, üretilir)
./Build/Native/Linux/rgde-cli build Projects/SampleGame/SampleGame.rgdeproj \
    --target=Shipping --platform=Windows --engine-root="C:/UE_5.4"
```

## Dizin Haritası

```
RGDE/
├── Engine/Core/            Motor-bağımsız çekirdek (derlenir + test edilir)
│   ├── Include/RGDE/Core/  Genel başlıklar
│   └── Private/RGDE/Core/  Uygulamalar
├── RCAN/                   (Aşama 7–10) RCAN teknoloji kaynakları
├── Source/                 UE5 oyun modülü (RGDE) + Target.cs
├── Plugins/RCAN/           RCAN UE5 modülleri (Core, RGT, RCSR, RCMT, RCPT, RCNI)
├── Plugins/RGDEEditor/     Editör kabuğu: tema, paneller, menüler
├── Editor/                 (Aşama 3–5) ek editör araçları buraya
├── Runtime/                (Aşama 6+) oyun tarafı yardımcıları
├── Templates/              Proje şablonları (.rgdeproj)
├── Projects/               Örnek projeler
├── Tests/                  Çekirdek birim testleri
├── Tools/rgde-cli/         Komut satırı aracı
├── Scripts/                BuildCore.sh / BuildCore.bat
├── Config/                 DefaultEngine.ini, DefaultEditor.ini
├── Build/Native/           Üretilen statik kütüphane (git'e girmez)
└── Documentation/          Mimari, entegrasyon planı, kurulum, yol haritası
```

Klasör→modül eşlemesi ve gerekçeleri: [Documentation/Architecture.md](Documentation/Architecture.md).

## Tasarım İlkeleri

1. **Sahte özellik yok.** Derlenmeyen veya çalışmayan hiçbir şey "tamam" sayılmaz;
   durum tabloları bunu açıkça yazar.
2. **Çekirdek motor-bağımsızdır.** Tüm karar mantığı (modül sırası, kalite çözümleme,
   bellek bütçesi, NPC beyni, derleme planı) UE5 olmadan test edilebilir.
3. **UE5 yeniden yazılmaz.** RCAN modülleri UE5 sistemlerini *genişletir*; render,
   fizik ve varlık boru hattının sahibi UE5'tir.
4. **Tek katalog.** Modül listesi ve bağımlılıkları `ModuleCatalog` içinde tanımlıdır;
   editör, build manager ve CLI aynı listeyi kullanır.

## Lisans / Platform Notu

Unreal Engine kaynak kodu Epic Games EULA'sına tabidir. PlayStation ve Xbox
derlemeleri yalnızca ilgili üreticinin SDK'sı ve geliştirici yetkisiyle yapılır;
`BuildConfig` bu koşulu zorunlu tutar (SDK yoksa derleme planı üretilmez).
