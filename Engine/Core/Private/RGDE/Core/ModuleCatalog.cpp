// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/ModuleCatalog.cpp
#include "RGDE/Core/ModuleCatalog.h"

#include <algorithm>
#include <set>

namespace rgde
{
namespace
{
ModuleDescriptor MakeModule(const char* Name,
    ModulePhase Phase,
    const char* Owner,
    std::vector<FString> Dependencies,
    const char* Summary)
{
    ModuleDescriptor Descriptor;
    Descriptor.Name = Name;
    Descriptor.Phase = Phase;
    Descriptor.Owner = Owner;
    Descriptor.Dependencies = std::move(Dependencies);
    Descriptor.Summary = Summary;
    Descriptor.bEnabled = true;
    return Descriptor;
}
} // namespace

std::vector<ModuleDescriptor> BuildDefaultModuleCatalog()
{
    std::vector<ModuleDescriptor> Catalog;

    Catalog.push_back(MakeModule("Engine.Core", ModulePhase::Core, "Engine", {},
        "Cekirdek tipler, JSON, modul yonetimi, varlik kaydi, performans/bellek cekirdegi."));

    // --- RCAN teknoloji modulleri (Runtime) ---
    Catalog.push_back(MakeModule("RCAN.RGT", ModulePhase::Runtime, "RCAN", {"Engine.Core"},
        "RCAN Graphics Technology: render ayarlari, materyal ve GPU optimizasyon katmani."));
    Catalog.push_back(MakeModule("RCAN.RCSR", ModulePhase::Runtime, "RCAN", {"RCAN.RGT"},
        "RCAN Super Resolution: temporal/spatial upscaling ve keskinlik kontrolu."));
    Catalog.push_back(MakeModule("RCAN.RCFG", ModulePhase::Runtime, "RCAN", {"RCAN.RCSR"},
        "RCAN Frame Generation: kare uretimi ve gecikme kontrolu."));
    Catalog.push_back(MakeModule("RCAN.RCNI", ModulePhase::Runtime, "RCAN", {"Engine.Core"},
        "RCAN Neural Intelligence: NPC davranis beyni ve hafiza."));
    Catalog.push_back(MakeModule("RCAN.RCPS", ModulePhase::Runtime, "RCAN", {"Engine.Core"},
        "RCAN Physics System: arac/cisim fizigi ve carpisma ayarlari."));
    Catalog.push_back(MakeModule("RCAN.RCWT", ModulePhase::Runtime, "RCAN", {"Engine.Core", "RCAN.RGT"},
        "RCAN World Technology: World Partition, prosedurel arazi, hava ve populasyon."));
    Catalog.push_back(MakeModule("RCAN.RCAT", ModulePhase::Runtime, "RCAN", {"Engine.Core"},
        "RCAN Audio Technology: 3B ses, miksaj ve cevre simülasyonu."));
    Catalog.push_back(MakeModule("RCAN.RCMT", ModulePhase::Core, "RCAN", {"Engine.Core"},
        "RCAN Memory Technology: RAM/VRAM butcesi ve akilli streaming."));
    Catalog.push_back(MakeModule("RCAN.RCPT", ModulePhase::Core, "RCAN", {"Engine.Core", "RCAN.RCMT"},
        "RCAN Performance Technology: kare olcumu, darbogaz analizi ve oneriler."));

    // --- Editor modulleri ---
    Catalog.push_back(MakeModule("Editor.UI", ModulePhase::Editor, "Engine", {"Engine.Core"},
        "Ana editor kabugu, koyu metalik RCAN temasi ve panel yonetimi."));
    Catalog.push_back(MakeModule("Editor.Viewport", ModulePhase::Editor, "Engine", {"Editor.UI", "RCAN.RGT"},
        "Sahne viewport'u, transform araclari ve kamera kontrolu."));
    Catalog.push_back(MakeModule("Editor.ContentBrowser", ModulePhase::Editor, "Engine",
        {"Editor.UI", "Engine.Core"},
        "Icerik tarayicisi, import ve bagimlilik gorunumu."));
    Catalog.push_back(MakeModule("Editor.PerformanceMonitor", ModulePhase::Editor, "Engine",
        {"Editor.UI", "RCAN.RCPT"},
        "Gercek zamanli FPS/frame time/CPU/GPU paneli."));
    Catalog.push_back(MakeModule("Editor.Assistant", ModulePhase::Editor, "Engine", {"Editor.UI"},
        "RCAN AI Assistant: onay kapili kod/blueprint onerileri."));
    Catalog.push_back(MakeModule("Editor.BuildManager", ModulePhase::Editor, "Engine",
        {"Editor.UI", "Engine.Core"},
        "Derleme hedefleri, paketleme adimlari ve build loglari."));

    return Catalog;
}

void ApplyProjectModuleSelection(const ProjectSettings& Settings,
    std::vector<ModuleDescriptor>& Catalog,
    std::vector<FString>& OutWarnings)
{
    // 1) Projede tanimli adlarin katalogda bulunmasi zorunludur.
    for (const FString& Name : Settings.EnabledModules)
    {
        const auto It = std::find_if(Catalog.begin(), Catalog.end(),
            [&Name](const ModuleDescriptor& Descriptor) { return Descriptor.Name == Name; });
        if (It == Catalog.end())
        {
            OutWarnings.push_back("Projede tanimli bilinmeyen modul: '" + Name + "'");
        }
    }

    // 2) Etkin kume: istenen moduller + her zaman gerekli Engine.Core.
    std::set<FString> Enabled;
    Enabled.insert("Engine.Core");
    for (const FString& Name : Settings.EnabledModules)
    {
        Enabled.insert(Name);
    }

    // 3) Bagimlilik kapanisi: bir modul etkinse bagimliliklari da etkindir.
    bool bChanged = true;
    while (bChanged)
    {
        bChanged = false;
        for (const ModuleDescriptor& Descriptor : Catalog)
        {
            if (Enabled.find(Descriptor.Name) == Enabled.end())
            {
                continue;
            }
            for (const FString& Dependency : Descriptor.Dependencies)
            {
                if (Enabled.find(Dependency) == Enabled.end())
                {
                    Enabled.insert(Dependency);
                    OutWarnings.push_back("'" + Descriptor.Name + "' icin bagimlilik otomatik etkinlestirildi: '"
                        + Dependency + "'");
                    bChanged = true;
                }
            }
        }
    }

    // 4) Sonucu kataloga uygula.
    for (ModuleDescriptor& Descriptor : Catalog)
    {
        Descriptor.bEnabled = Enabled.find(Descriptor.Name) != Enabled.end();
    }
}

bool PopulateRegistry(ModuleRegistry& Registry,
    const std::vector<ModuleDescriptor>& Catalog,
    FString& OutError)
{
    for (const ModuleDescriptor& Descriptor : Catalog)
    {
        if (!Registry.Register(Descriptor, nullptr, nullptr, OutError))
        {
            return false;
        }
    }
    return true;
}
} // namespace rgde
