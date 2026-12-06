# RGDE Proje Şablonları

Bu klasör, yeni RGDE projeleri için başlangıç tanımlayıcılarını içerir.
Her şablon bir `.rgdeproj` dosyasıdır ve `rgde-cli` ile doğrulanabilir.

## Mevcut şablonlar

| Şablon | Amaç | Etkin modüller |
| --- | --- | --- |
| `Blank` | Boş sahne, minimum editör | Engine.Core, Editor.UI, Editor.Viewport, Editor.ContentBrowser, Editor.BuildManager |

## Yeni proje oluşturma

```bash
mkdir -p Projects/MyGame
cp Templates/Blank/Blank.rgdeproj Projects/MyGame/MyGame.rgdeproj
# "name" alanını düzenleyin, ardından doğrulayın:
./Build/Native/Linux/rgde-cli validate Projects/MyGame/MyGame.rgdeproj
./Build/Native/Linux/rgde-cli modules  Projects/MyGame/MyGame.rgdeproj
```

Şablonların UE5 tarafındaki karşılığı (Content klasörü, harita, varsayılan
ayarlar) Asama 2'de eklenecektir.
