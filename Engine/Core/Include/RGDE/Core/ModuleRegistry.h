// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/ModuleRegistry.h
//
// RGDE modul yasam dongusu yonetimi. Her modul (Engine/Core, RCAN/RGT,
// RCAN/RCPT, Editor/UI ...) bir ModuleDescriptor ile kaydedilir; bagimliliklar
// topolojik olarak cozulur ve baslatma/kapatma dogru sirada yapilir.
//
// Bu kayit defteri UE5'in "LoadingPhase" mantiginin motor-bagimsiz karsiligidir;
// RGDEEditor modulu ayni kayitlari UE modul acilisinda kullanir.
#pragma once

#include "RGDE/Core/Types.h"

#include <functional>
#include <vector>

namespace rgde
{
enum class ModulePhase
{
    Core = 0,   // Motor cekirdegi ve RCAN temel altyapisi
    Runtime = 1, // Oyun calisma zamani modulleri
    Editor = 2   // Editor ve arac modulleri
};

const char* ToString(ModulePhase Phase);
const char* ToStringPhaseId(ModulePhase Phase); // "Core" / "Runtime" / "Editor"

enum class ModuleStatus
{
    Registered,
    Initialized,
    Failed,
    ShutDown
};

const char* ToString(ModuleStatus Status);

struct ModuleDescriptor
{
    FString Name;                        // "RCAN.RGT", "Editor.PerformanceMonitor"
    ModulePhase Phase = ModulePhase::Core;
    FString Owner = "Engine";            // "Engine" veya "RCAN"
    std::vector<FString> Dependencies;   // bagimli oldugu modul adlari
    bool bEnabled = true;
    FString Summary;                     // kisa aciklama (arac/dokuman icin)
};

// Baslatma fonksiyonu. Hata durumunda false doner ve OutError doldurulur.
using ModuleInitFn = std::function<bool(FString& OutError)>;
using ModuleShutdownFn = std::function<void()>;

class ModuleRegistry
{
public:
    // Ayni isimde modul varsa veya tanim gecersizse hata doner.
    bool Register(const ModuleDescriptor& Descriptor,
        ModuleInitFn OnInit,
        ModuleShutdownFn OnShutdown,
        FString& OutError);

    // Etkin modulleri bagimlilik sirasina gore baslatir.
    // Bir modul basarisiz olursa o ana kadar baslatilanlar geri alinir.
    bool InitializeAll(FString& OutError);

    // Baslatilanlari ters sirada kapatir.
    void ShutdownAll();

    const ModuleDescriptor* Find(const FString& Name) const;
    ModuleStatus GetStatus(const FString& Name) const;
    bool IsInitialized(const FString& Name) const;

    // Etkin modullerin yukleme sirasi (bagimliliklar once). Hata: dongu veya
    // tanimsiz bagimlilik.
    std::vector<FString> ResolveLoadOrder(FString& OutError) const;

    // Initialization order, in the order they were initialized.
    const std::vector<FString>& GetInitializedOrder() const { return InitializedOrder; }

    size_t Num() const { return Modules.size(); }
    std::vector<FString> Names() const;
    void Reset();

private:
    struct Entry
    {
        ModuleDescriptor Desc;
        ModuleInitFn Init;
        ModuleShutdownFn Shutdown;
        ModuleStatus Status = ModuleStatus::Registered;
    };

    int IndexOf(const FString& Name) const;
    bool BuildOrder(FString& OutError, std::vector<FString>& OutOrder) const;

    std::vector<Entry> Modules;
    std::vector<FString> InitializedOrder;
    bool bInitialized = false;
};
} // namespace rgde
