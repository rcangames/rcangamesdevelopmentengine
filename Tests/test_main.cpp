// RGDE - RCAN Games Development Engine
// Tests/test_main.cpp
//
// Cekirdek katmanin birim testleri. Harici test cercevesi kullanilmaz; bu
// dosya dogrudan derlenip calistirilabilir (make test).
#include "RGDE/Core/RGDE_Core.h"
#include "RGDE/Core/ModuleCatalog.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace
{
int32_t GFailures = 0;
int32_t GChecks = 0;

void Check(bool bCondition, const char* Expression, const char* File, int Line)
{
    ++GChecks;
    if (!bCondition)
    {
        ++GFailures;
        std::printf("  FAIL  %s:%d  (%s)\n", File, Line, Expression);
    }
}

void CheckNear(double Actual, double Expected, double Tolerance, const char* File, int Line)
{
    ++GChecks;
    if (std::fabs(Actual - Expected) > Tolerance)
    {
        ++GFailures;
        std::printf("  FAIL  %s:%d  expected %.6f, got %.6f\n", File, Line, Expected, Actual);
    }
}

#define CHECK(Expression) Check((Expression), #Expression, __FILE__, __LINE__)
#define CHECK_NEAR(Actual, Expected, Tolerance) \
    CheckNear((Actual), (Expected), (Tolerance), __FILE__, __LINE__)

void BeginTest(const char* Name)
{
    std::printf("[TEST] %s\n", Name);
}

rgde::AssetRecord MakeAsset(const char* Path, rgde::AssetType Type, uint64_t Bytes, uint64_t Hash)
{
    rgde::AssetRecord Record;
    Record.Id = rgde::Guid::New();
    Record.Path = Path;
    Record.Type = Type;
    Record.SizeBytes = Bytes;
    Record.ContentHash = Hash;
    return Record;
}

void TestGuid()
{
    BeginTest("Guid");
    const rgde::Guid Generated = rgde::Guid::New();
    CHECK(Generated.IsValid());
    CHECK(Generated.ToString().size() == 32);

    const rgde::Guid Parsed = rgde::Guid::FromString(Generated.ToString());
    CHECK(Parsed == Generated);

    CHECK(!rgde::Guid::FromString("not-a-guid").IsValid());
    CHECK(!rgde::Guid::FromString("").IsValid());
}

void TestJson()
{
    BeginTest("Json");
    rgde::JsonValue Root;
    rgde::FString Error;
    const rgde::FString Text = R"({"name":"RGDE","count":3,"nested":{"ok":true},"list":[1,2,3]})";
    CHECK(rgde::JsonValue::Parse(Text, Root, Error));
    CHECK(Root.GetStringOr("name") == "RGDE");
    CHECK_NEAR(Root.GetNumberOr("count"), 3.0, 1e-9);
    CHECK(Root.FindField("nested") != nullptr);
    CHECK(Root.FindField("nested")->GetBoolOr("ok"));
    CHECK(Root.FindField("list")->Num() == 3);

    // Gecersiz belge hatasi donmeli.
    rgde::JsonValue Bad;
    rgde::FString BadError;
    CHECK(!rgde::JsonValue::Parse("{\"a\":}", Bad, BadError));
    CHECK(!BadError.empty());

    // Dizi/nesne serilestirme turu korur.
    const rgde::FString Serialized = Root.ToString(0);
    rgde::JsonValue RoundTrip;
    CHECK(rgde::JsonValue::Parse(Serialized, RoundTrip, Error));
    CHECK(RoundTrip.GetStringOr("name") == "RGDE");
    CHECK(RoundTrip.FindField("list")->Num() == 3);
}

void TestModuleRegistry()
{
    BeginTest("ModuleRegistry");
    rgde::ModuleRegistry Registry;
    rgde::FString Error;

    rgde::ModuleDescriptor RuntimeModule;
    RuntimeModule.Name = "Runtime.Game";
    RuntimeModule.Phase = rgde::ModulePhase::Runtime;
    RuntimeModule.Dependencies = {"Engine.Core"};

    rgde::ModuleDescriptor CoreModule;
    CoreModule.Name = "Engine.Core";
    CoreModule.Phase = rgde::ModulePhase::Core;

    // Ters sirada kayit: bagimlilik cozumu dogru sirayi uretmeli.
    CHECK(Registry.Register(RuntimeModule, nullptr, nullptr, Error));
    CHECK(Registry.Register(CoreModule, nullptr, nullptr, Error));
    CHECK(!Registry.Register(CoreModule, nullptr, nullptr, Error)); // cift kayit

    const std::vector<rgde::FString> Order = Registry.ResolveLoadOrder(Error);
    CHECK(Order.size() == 2);
    CHECK(Order.size() == 2 && Order[0] == "Engine.Core");
    CHECK(Order.size() == 2 && Order[1] == "Runtime.Game");

    // Bilinmeyen bagimlilik
    rgde::ModuleRegistry BrokenRegistry;
    rgde::ModuleDescriptor Broken;
    Broken.Name = "Editor.Broken";
    Broken.Dependencies = {"Does.Not.Exist"};
    CHECK(BrokenRegistry.Register(Broken, nullptr, nullptr, Error));
    CHECK(!BrokenRegistry.InitializeAll(Error));
    CHECK(Error.find("unknown module") != rgde::FString::npos);

    // Basarisiz baslatma geri alinmali.
    rgde::ModuleRegistry FailingRegistry;
    std::vector<rgde::FString> Events;
    rgde::ModuleDescriptor First;
    First.Name = "A";
    rgde::ModuleDescriptor Second;
    Second.Name = "B";
    Second.Dependencies = {"A"};
    rgde::ModuleDescriptor Third;
    Third.Name = "C";
    Third.Dependencies = {"B"};

    CHECK(FailingRegistry.Register(First,
        [&Events](rgde::FString&) { Events.push_back("init:A"); return true; },
        [&Events]() { Events.push_back("shutdown:A"); }, Error));
    CHECK(FailingRegistry.Register(Second,
        [&Events](rgde::FString&) { Events.push_back("init:B"); return true; },
        [&Events]() { Events.push_back("shutdown:B"); }, Error));
    CHECK(FailingRegistry.Register(Third,
        [&Events](rgde::FString&) { Events.push_back("init:C"); return false; },
        nullptr, Error));

    CHECK(!FailingRegistry.InitializeAll(Error));
    // init:A, init:B, init:C, sonra geri alma: shutdown:B, shutdown:A
    CHECK(Events.size() == 5);
    CHECK(Events.size() == 5 && Events[0] == "init:A");
    CHECK(Events.size() == 5 && Events[1] == "init:B");
    CHECK(Events.size() == 5 && Events[2] == "init:C");
    CHECK(Events.size() == 5 && Events[3] == "shutdown:B");
    CHECK(Events.size() == 5 && Events[4] == "shutdown:A");
    CHECK(FailingRegistry.GetStatus("A") == rgde::ModuleStatus::ShutDown);
    CHECK(FailingRegistry.GetStatus("C") == rgde::ModuleStatus::Failed);
}

void TestAssetRegistry()
{
    BeginTest("AssetRegistry");
    CHECK(rgde::ClassifyAssetPath("Crate.fbx") == rgde::AssetType::Mesh);
    CHECK(rgde::ClassifyAssetPath("Rock.GLB") == rgde::AssetType::Mesh);
    CHECK(rgde::ClassifyAssetPath("Brick_ALBEDO.PNG") == rgde::AssetType::Texture);
    CHECK(rgde::ClassifyAssetPath("Step.wav") == rgde::AssetType::Audio);
    CHECK(rgde::ClassifyAssetPath("Cutscene.mp4") == rgde::AssetType::Video);
    CHECK(rgde::ClassifyAssetPath("Wood.mat") == rgde::AssetType::Material);
    CHECK(rgde::ClassifyAssetPath("Main.umap") == rgde::AssetType::Scene);
    CHECK(rgde::ClassifyAssetPath("notes.txt") == rgde::AssetType::Unknown);
    CHECK(!rgde::IsSupportedAssetExtension("notes.txt"));

    rgde::AssetRegistry Registry;
    rgde::FString Error;

    rgde::AssetRecord Mesh = MakeAsset("/Game/Props/Crate", rgde::AssetType::Mesh, 4096, 111);
    Mesh.SourceFile = "Content/Props/Crate.fbx";
    rgde::AssetRecord Material = MakeAsset("/Game/Materials/Wood", rgde::AssetType::Material, 512, 222);
    Material.SourceFile = "Content/Materials/Wood.mat";
    rgde::AssetRecord Texture = MakeAsset("/Game/Textures/Wood_A", rgde::AssetType::Texture, 1024, 111);
    Texture.SourceFile = "Content/Textures/Wood_A.png";
    rgde::AssetRecord DuplicateSource = MakeAsset("/Game/Props/Crate_B", rgde::AssetType::Mesh, 4096, 333);
    DuplicateSource.SourceFile = "Content/Props/Crate.fbx";

    CHECK(Registry.Register(Mesh, Error));
    CHECK(Registry.Register(Material, Error));
    CHECK(Registry.Register(Texture, Error));
    CHECK(Registry.Register(DuplicateSource, Error));
    CHECK(!Registry.Register(Mesh, Error)); // ayni id

    CHECK(Registry.AddDependency(Mesh.Id, Material.Id));
    CHECK(Registry.AddDependency(Material.Id, Texture.Id));
    CHECK(!Registry.AddDependency(Mesh.Id, Mesh.Id)); // kendine bagimlilik reddedilir

    // Kopya icerik (ayni hash) ve kopya kaynak (ayni dosya).
    CHECK(Registry.FindDuplicateContent().size() == 1);
    CHECK(Registry.FindDuplicateSources().size() == 1);

    // Dolayli bagimlilik: Mesh -> Material -> Texture
    const std::vector<rgde::Guid> Transitive = Registry.GetTransitiveDependencies(Mesh.Id);
    CHECK(Transitive.size() == 2);

    // Texture iki varlik tarafindan referans ediliyor.
    CHECK(Registry.GetReferencers(Texture.Id).size() == 1);

    // Eksik bagimlilik: var olmayan bir kimlige bagimlilik ekle.
    CHECK(Registry.AddDependency(Texture.Id, rgde::Guid::New()));
    CHECK(Registry.FindDanglingDependencies().size() == 1);

    const std::vector<rgde::AssetTypeSummary> Summary = Registry.SummarizeByType();
    CHECK(!Summary.empty());
}

void TestPerformanceMonitor()
{
    BeginTest("PerformanceMonitor");
    rgde::PerformanceMonitor Monitor(4);

    rgde::FrameSample Sample;
    Sample.MarkValid(rgde::Metric::FrameTime);
    Sample.DeltaSeconds = 0.010; Monitor.Push(Sample);
    Sample.DeltaSeconds = 0.020; Monitor.Push(Sample);
    Sample.DeltaSeconds = 0.030; Monitor.Push(Sample);
    Sample.DeltaSeconds = 0.040; Monitor.Push(Sample);
    Sample.DeltaSeconds = 0.050; Monitor.Push(Sample);

    // Kapasite asildi: en eski ornek dusmeli.
    CHECK(Monitor.Num() == 4);
    const rgde::MetricStats Stats = Monitor.FrameTimeStats();
    CHECK(Stats.bHasValue);
    CHECK(Stats.Count == 4);
    CHECK_NEAR(Stats.Average, 0.035, 1e-9);
    CHECK_NEAR(Stats.Max, 0.050, 1e-9);
    CHECK(Stats.P95 > 0.04);

    // GPU sinirli kare.
    rgde::PerformanceMonitor GpuMonitor;
    rgde::FrameSample GpuSample;
    GpuSample.DeltaSeconds = 0.030;
    GpuSample.GameThreadMs = 8.0;
    GpuSample.RenderThreadMs = 9.0;
    GpuSample.GpuMs = 24.0;
    GpuSample.DrawCalls = 5000;
    GpuSample.VramMb = 8000.0;
    GpuSample.MarkAllValid();
    GpuMonitor.Push(GpuSample);
    CHECK(GpuMonitor.ClassifyLatest() == rgde::Bottleneck::GpuBound);
    CHECK(!GpuMonitor.BuildRecommendations().empty());

    rgde::PerformanceMonitor CpuMonitor;
    rgde::FrameSample CpuSample;
    CpuSample.DeltaSeconds = 0.025;
    CpuSample.GameThreadMs = 22.0;
    CpuSample.RenderThreadMs = 20.0;
    CpuSample.GpuMs = 9.0;
    CpuSample.MarkAllValid();
    CpuMonitor.Push(CpuSample);
    CHECK(CpuMonitor.ClassifyLatest() == rgde::Bottleneck::CpuBound);

    rgde::PerformanceMonitor BalancedMonitor;
    rgde::FrameSample Balanced;
    Balanced.DeltaSeconds = 0.012;
    Balanced.GameThreadMs = 10.0;
    Balanced.GpuMs = 10.0;
    Balanced.MarkAllValid();
    BalancedMonitor.Push(Balanced);
    CHECK(BalancedMonitor.ClassifyLatest() == rgde::Bottleneck::Balanced);
    CHECK_NEAR(BalancedMonitor.AverageFps(), 83.33, 0.1);

    // Isaretsiz alanlar olcum sayilmaz: "0 ms GPU" uretilmemeli.
    rgde::PerformanceMonitor UnknownMonitor;
    rgde::FrameSample Unmeasured;
    Unmeasured.DeltaSeconds = 0.020;
    Unmeasured.MarkValid(rgde::Metric::FrameTime);
    UnknownMonitor.Push(Unmeasured);
    CHECK(UnknownMonitor.StatsFor(rgde::Metric::Gpu).bHasValue == false);
    CHECK(UnknownMonitor.StatsFor(rgde::Metric::Gpu).Count == 0);
    CHECK(UnknownMonitor.StatsFor(rgde::Metric::DrawCalls).bHasValue == false);
    CHECK(UnknownMonitor.ValidCount(rgde::Metric::FrameTime) == 1);
    CHECK(UnknownMonitor.ValidCount(rgde::Metric::Gpu) == 0);
    CHECK(UnknownMonitor.ClassifyLatest() == rgde::Bottleneck::Unknown);
    CHECK_NEAR(UnknownMonitor.AverageFps(), 50.0, 0.001);
    // GPU bilinmiyorken "GPU sinirli" iddiasi uretilmemeli.
    bool bGpuClaim = false;
    for (const rgde::FString& Recommendation : UnknownMonitor.BuildRecommendations())
    {
        if (Recommendation.find("GPU sinirli") != rgde::FString::npos)
        {
            bGpuClaim = true;
        }
    }
    CHECK(!bGpuClaim);

    // Karisik ornekler: ortalama yalnizca gecerli degerler uzerinden alinir.
    rgde::PerformanceMonitor MixedMonitor;
    rgde::FrameSample WithGpu;
    WithGpu.DeltaSeconds = 0.020;
    WithGpu.GpuMs = 18.0;
    WithGpu.MarkValid(rgde::Metric::FrameTime);
    WithGpu.MarkValid(rgde::Metric::Gpu);
    MixedMonitor.Push(WithGpu);
    rgde::FrameSample WithoutGpu;
    WithoutGpu.DeltaSeconds = 0.020;
    WithoutGpu.MarkValid(rgde::Metric::FrameTime);
    MixedMonitor.Push(WithoutGpu);
    const rgde::MetricStats MixedGpu = MixedMonitor.StatsFor(rgde::Metric::Gpu);
    CHECK(MixedGpu.bHasValue);
    CHECK(MixedGpu.Count == 1);
    CHECK_NEAR(MixedGpu.Average, 18.0, 1e-9);
    CHECK_NEAR(MixedMonitor.Average().GpuMs, 18.0, 1e-9);
    CHECK(MixedMonitor.Average().IsValid(rgde::Metric::GameThread) == false);

    // Yalnizca CPU olculdugunde ve butceyi astiginda CPU sinirli denilebilir.
    rgde::PerformanceMonitor CpuOnlyMonitor;
    rgde::FrameSample CpuOnly;
    CpuOnly.DeltaSeconds = 0.020;
    CpuOnly.GameThreadMs = 19.0;
    CpuOnly.MarkValid(rgde::Metric::FrameTime);
    CpuOnly.MarkValid(rgde::Metric::GameThread);
    CpuOnlyMonitor.Push(CpuOnly);
    CHECK(CpuOnlyMonitor.ClassifyLatest() == rgde::Bottleneck::CpuBound);

    // Olculmemis draw call sayisi esik ihlali gibi yorumlanmamali.
    rgde::PerformanceMonitor NoDrawCalls;
    rgde::FrameSample NoCounter;
    NoCounter.DeltaSeconds = 0.010;
    NoCounter.DrawCalls = 0;
    NoCounter.MarkValid(rgde::Metric::FrameTime);
    NoDrawCalls.Push(NoCounter);
    bool bDrawCallClaim = false;
    for (const rgde::FString& Recommendation : NoDrawCalls.BuildRecommendations())
    {
        if (Recommendation.find("Draw call") != rgde::FString::npos)
        {
            bDrawCallClaim = true;
        }
    }
    CHECK(!bDrawCallClaim);
}

void TestMemoryBudget()
{
    BeginTest("MemoryBudget");
    rgde::MemoryBudget Budget(4096, 1000);
    rgde::FString Error;

    rgde::MemoryAsset A;
    A.Id = rgde::Guid::New();
    A.Path = "A";
    A.Bytes = 400;
    A.Priority = 1;
    A.LastUsedTick = 1;

    rgde::MemoryAsset B;
    B.Id = rgde::Guid::New();
    B.Path = "B";
    B.Bytes = 300;
    B.Priority = 0;
    B.LastUsedTick = 5;

    rgde::MemoryAsset C;
    C.Id = rgde::Guid::New();
    C.Path = "C";
    C.Bytes = 500;
    C.Priority = 5;
    C.LastUsedTick = 0;

    CHECK(Budget.Register(A, Error));
    CHECK(Budget.Register(B, Error));
    CHECK(Budget.Register(C, Error));
    CHECK(!Budget.Register(A, Error));

    CHECK(Budget.MakeResident(A.Id, rgde::MemoryPool::Vram, Error));
    CHECK(Budget.GetUsed(rgde::MemoryPool::Vram) == 400);
    CHECK(Budget.MakeResident(C.Id, rgde::MemoryPool::Vram, Error));
    CHECK(Budget.GetUsed(rgde::MemoryPool::Vram) == 900);

    // B icin 300 gerekir, 100 bos: dusuk oncelikli A tahliye edilmeli.
    CHECK(Budget.MakeResident(B.Id, rgde::MemoryPool::Vram, Error));
    CHECK(Budget.Find(A.Id) != nullptr && !Budget.Find(A.Id)->bResident);
    CHECK(Budget.Find(C.Id) != nullptr && Budget.Find(C.Id)->bResident);
    CHECK(Budget.GetUsed(rgde::MemoryPool::Vram) == 800);
    CHECK_NEAR(Budget.GetUtilization(rgde::MemoryPool::Vram), 0.8, 1e-9);

    CHECK(Budget.Release(B.Id, rgde::MemoryPool::Vram));
    CHECK(!Budget.Release(B.Id, rgde::MemoryPool::Vram)); // zaten cikti
    CHECK(Budget.GetUsed(rgde::MemoryPool::Vram) == 500);

    // Butceden buyuk varlik reddedilmeli.
    rgde::MemoryAsset Huge;
    Huge.Id = rgde::Guid::New();
    Huge.Bytes = 5000;
    Huge.Priority = 10;
    CHECK(Budget.Register(Huge, Error));
    CHECK(!Budget.MakeResident(Huge.Id, rgde::MemoryPool::Vram, Error));
    CHECK(!Error.empty());
}

void TestQualityProfiles()
{
    BeginTest("QualityProfiles");

    rgde::HardwareInfo LowEnd;
    LowEnd.GpuName = "GTX 1060";
    LowEnd.VramMb = 4000;
    LowEnd.CpuCores = 4;
    CHECK(rgde::DetectHardwareTier(LowEnd) == rgde::HardwareTier::LowEnd);

    const rgde::ResolvedProfile LowResolved = rgde::ResolveProfile(rgde::QualityProfile::High, LowEnd);
    CHECK(!LowResolved.Graphics.bLumen);
    CHECK(!LowResolved.Graphics.bNanite);
    CHECK(LowResolved.Resolution.UpscalerQuality == 1);
    CHECK(LowResolved.Resolution.InternalWidth == 960);
    CHECK(!LowResolved.Notes.empty());

    rgde::HardwareInfo HighEnd;
    HighEnd.GpuName = "RTX 4080";
    HighEnd.VramMb = 16000;
    HighEnd.CpuCores = 16;
    HighEnd.bSupportsRayTracing = true;
    HighEnd.bSupportsFrameGeneration = true;
    CHECK(rgde::DetectHardwareTier(HighEnd) == rgde::HardwareTier::HighEnd);

    const rgde::ResolvedProfile Ultra = rgde::ResolveProfile(rgde::QualityProfile::Ultra, HighEnd);
    CHECK(Ultra.Graphics.bHardwareRayTracing);
    CHECK(Ultra.Graphics.bPathTracing);
    CHECK(Ultra.Resolution.bFrameGeneration);
    CHECK(Ultra.Resolution.GeneratedFrameCount == 1);
    CHECK(Ultra.Resolution.UpscalerQuality == 3);
    CHECK_NEAR(Ultra.Resolution.GetRenderScale(), 0.67, 0.01);

    // RT desteklemeyen donanim: RT ve path tracing kapatilmali, gerekce yazilmali.
    rgde::HardwareInfo NoRt;
    NoRt.VramMb = 10000;
    NoRt.CpuCores = 8;
    NoRt.bSupportsRayTracing = false;
    const rgde::ResolvedProfile NoRtUltra = rgde::ResolveProfile(rgde::QualityProfile::Ultra, NoRt);
    CHECK(!NoRtUltra.Graphics.bHardwareRayTracing);
    CHECK(!NoRtUltra.Graphics.bPathTracing);
    CHECK(!NoRtUltra.Notes.empty());

    // RCFG kapali istenirse acilmamali.
    rgde::HardwareInfo NoFg = HighEnd;
    NoFg.bSupportsFrameGeneration = false;
    const rgde::ResolvedProfile NoFgUltra = rgde::ResolveProfile(rgde::QualityProfile::Ultra, NoFg);
    CHECK(!NoFgUltra.Resolution.bFrameGeneration);
    CHECK(NoFgUltra.Resolution.GeneratedFrameCount == 0);

    // Konsol her zaman Console kademesidir.
    rgde::HardwareInfo Console;
    Console.bIsConsole = true;
    Console.VramMb = 16000;
    Console.bSupportsRayTracing = true;
    CHECK(rgde::DetectHardwareTier(Console) == rgde::HardwareTier::Console);
}

void TestRendererBindings()
{
    BeginTest("RendererBindings");

    rgde::HardwareInfo HighEnd;
    HighEnd.GpuName = "RTX 4080";
    HighEnd.VramMb = 16000;
    HighEnd.CpuCores = 16;
    HighEnd.bSupportsRayTracing = true;

    const rgde::ResolvedProfile Ultra = rgde::ResolveProfile(rgde::QualityProfile::Ultra, HighEnd);
    const std::vector<rgde::ConsoleVariableAssignment> UltraCVars = rgde::BuildRendererCVars(Ultra);
    CHECK(!UltraCVars.empty());

    const rgde::FString* Nanite = rgde::FindCVarValue(UltraCVars, "r.Nanite");
    CHECK(Nanite != nullptr && *Nanite == "1");
    const rgde::FString* RayTracing = rgde::FindCVarValue(UltraCVars, "r.RayTracing");
    CHECK(RayTracing != nullptr && *RayTracing == "1");
    const rgde::FString* PathTracing = rgde::FindCVarValue(UltraCVars, "r.PathTracing");
    CHECK(PathTracing != nullptr && *PathTracing == "1");
    const rgde::FString* LumenRt = rgde::FindCVarValue(UltraCVars, "r.Lumen.HardwareRayTracing");
    CHECK(LumenRt != nullptr && *LumenRt == "1");
    const rgde::FString* Vsm = rgde::FindCVarValue(UltraCVars, "r.Shadow.Virtual.Enable");
    CHECK(Vsm != nullptr && *Vsm == "1");

    // r.ScreenPercentage cozulen dahili cozunurlukten gelir.
    const rgde::FString* ScreenPercentage = rgde::FindCVarValue(UltraCVars, "r.ScreenPercentage");
    CHECK(ScreenPercentage != nullptr);
    if (ScreenPercentage != nullptr)
    {
        const int32_t Value = std::stoi(*ScreenPercentage);
        const int32_t Expected = static_cast<int32_t>(std::lround(
            Ultra.Resolution.GetRenderScale() * 100.0f));
        CHECK(Value == Expected);
        CHECK(Value > 0 && Value <= 100);
    }

    // Isimler benzersiz olmali; ayni CVar iki kez yazilmamali.
    for (size_t Index = 0; Index < UltraCVars.size(); ++Index)
    {
        for (size_t Other = Index + 1; Other < UltraCVars.size(); ++Other)
        {
            CHECK(UltraCVars[Index].Name != UltraCVars[Other].Name);
        }
    }

    // RT desteklemeyen donanim: RT ve path tracing CVar'lari kapali olmali.
    rgde::HardwareInfo NoRt;
    NoRt.VramMb = 10000;
    NoRt.CpuCores = 8;
    NoRt.bSupportsRayTracing = false;
    const rgde::ResolvedProfile NoRtUltra = rgde::ResolveProfile(rgde::QualityProfile::Ultra, NoRt);
    const std::vector<rgde::ConsoleVariableAssignment> NoRtCVars = rgde::BuildRendererCVars(NoRtUltra);
    const rgde::FString* NoRtRayTracing = rgde::FindCVarValue(NoRtCVars, "r.RayTracing");
    CHECK(NoRtRayTracing != nullptr && *NoRtRayTracing == "0");
    const rgde::FString* NoRtPathTracing = rgde::FindCVarValue(NoRtCVars, "r.PathTracing");
    CHECK(NoRtPathTracing != nullptr && *NoRtPathTracing == "0");
    const rgde::FString* NoRtLumenRt = rgde::FindCVarValue(NoRtCVars, "r.Lumen.HardwareRayTracing");
    CHECK(NoRtLumenRt != nullptr && *NoRtLumenRt == "0");

    // LowEnd: Lumen/Nanite/VSM kapanir, olcek dusuk cozunurluge iner.
    rgde::HardwareInfo LowEnd;
    LowEnd.VramMb = 4000;
    LowEnd.CpuCores = 4;
    const rgde::ResolvedProfile Low = rgde::ResolveProfile(rgde::QualityProfile::High, LowEnd);
    const std::vector<rgde::ConsoleVariableAssignment> LowCVars = rgde::BuildRendererCVars(Low);
    const rgde::FString* LowLumen = rgde::FindCVarValue(LowCVars, "r.DynamicGlobalIlluminationMethod");
    CHECK(LowLumen != nullptr && *LowLumen == "0");
    const rgde::FString* LowNanite = rgde::FindCVarValue(LowCVars, "r.Nanite");
    CHECK(LowNanite != nullptr && *LowNanite == "0");
    const rgde::FString* LowScale = rgde::FindCVarValue(LowCVars, "r.ScreenPercentage");
    CHECK(LowScale != nullptr && std::stoi(*LowScale) < 100);

    // Low profili VSM'i kapatir; LowEnd kisitlamasi bunu ayrica zorlamaz.
    const rgde::ResolvedProfile LowPreset = rgde::ResolveProfile(rgde::QualityProfile::Low, LowEnd);
    const std::vector<rgde::ConsoleVariableAssignment> LowPresetCVars = rgde::BuildRendererCVars(LowPreset);
    const rgde::FString* LowVsm = rgde::FindCVarValue(LowPresetCVars, "r.Shadow.Virtual.Enable");
    CHECK(LowVsm != nullptr && *LowVsm == "0");

    // Cikis cozunurlugu verildiginde r.ScreenPercentage ayni olcegi korur.
    const rgde::ResolvedProfile Wide = rgde::ResolveProfile(
        rgde::QualityProfile::High, HighEnd, 2560, 1440);
    CHECK(Wide.Resolution.OutputWidth == 2560);
    CHECK(Wide.Resolution.OutputHeight == 1440);
    CHECK(Wide.Resolution.InternalWidth == 1715);
    const std::vector<rgde::ConsoleVariableAssignment> WideCVars = rgde::BuildRendererCVars(Wide);
    const rgde::FString* WideScale = rgde::FindCVarValue(WideCVars, "r.ScreenPercentage");
    CHECK(WideScale != nullptr && *WideScale == "67");

    // RCFG icin sahte bir CVar uretilmemeli.
    CHECK(rgde::FindCVarValue(LowCVars, "r.FrameGeneration") == nullptr);
}

void TestNeuralBehavior()
{
    BeginTest("NeuralBehavior");
    rgde::BehaviorBrain Brain;

    rgde::Stimulus Visible;
    Visible.bVisible = true;
    Visible.Threat = 0.9f;

    // Cok yakin + gorunur -> Attack
    Visible.Distance = 100.0f;
    CHECK(Brain.Tick(0.016, Visible, 1.0f) == rgde::NpcState::Attack);

    // Orta mesafe -> Chase
    Visible.Distance = 500.0f;
    CHECK(Brain.Tick(0.016, Visible, 1.0f) == rgde::NpcState::Chase);

    // Dusuk saglik -> Flee
    CHECK(Brain.Tick(0.016, Visible, 0.1f) == rgde::NpcState::Flee);

    // Saglik dondu, hedef kayboldu: hafiza penceresinde Investigate.
    rgde::Stimulus Hidden;
    Hidden.bVisible = false;
    const rgde::NpcState FirstHidden = Brain.Tick(1.0, Hidden, 1.0f);
    CHECK(FirstHidden == rgde::NpcState::Investigate);
    CHECK_NEAR(Brain.GetTimeSinceLastSeen(), 1.0, 1e-9);

    // Hafiza suresi dolarsa sakinlesmeli.
    for (int32_t Step = 0; Step < 8; ++Step)
    {
        Brain.Tick(1.0, Hidden, 1.0f);
    }
    CHECK(Brain.GetState() == rgde::NpcState::Idle);

    // Ses duyulursa arastirmaya gidilir.
    rgde::Stimulus Noise;
    Noise.bVisible = false;
    Noise.bHeardNoise = true;
    CHECK(Brain.Tick(0.016, Noise, 1.0f) == rgde::NpcState::Investigate);

    // Determinizm: ayni girdi dizisi ayni durum dizisini uretir.
    rgde::BehaviorBrain First;
    rgde::BehaviorBrain Second;
    for (int32_t Index = 0; Index < 20; ++Index)
    {
        rgde::Stimulus Stim;
        Stim.bVisible = (Index % 3) != 0;
        Stim.Distance = static_cast<float>(100 + (Index * 137) % 1500);
        const float Health = Index < 10 ? 1.0f : 0.2f;
        CHECK(First.Tick(0.05, Stim, Health) == Second.Tick(0.05, Stim, Health));
    }
}

void TestBuildConfig()
{
    BeginTest("BuildConfig");
    rgde::BuildRequest Request;
    Request.ProjectName = "RGDE";
    Request.ProjectFilePath = "RGDE.uproject";
    Request.EngineRoot = "C:/UE_5.4";

    rgde::BuildValidation Validation = rgde::ValidateBuildRequest(Request);
    CHECK(Validation.bOk);
    CHECK(Validation.Errors.empty());

    const std::vector<rgde::FString> Steps = rgde::GenerateBuildSteps(Request);
    CHECK(Steps.size() == 2);
    if (Steps.size() == 2)
    {
        CHECK(Steps[1].find("-platform=Win64") != rgde::FString::npos);
        CHECK(Steps[1].find("-clientconfig=Development") != rgde::FString::npos);
        CHECK(Steps[1].find("BuildCookRun") != rgde::FString::npos);
    }

    // Konsol hedefi SDK olmadan derlenemez.
    rgde::BuildRequest ConsoleRequest = Request;
    ConsoleRequest.Platform = rgde::TargetPlatform::PS5;
    rgde::BuildValidation ConsoleValidation = rgde::ValidateBuildRequest(ConsoleRequest);
    CHECK(!ConsoleValidation.bOk);
    CHECK(!ConsoleValidation.Errors.empty());

    // SDK bayragi acikken gecerli olmali.
    ConsoleRequest.bConsoleSdkAvailable = true;
    CHECK(rgde::ValidateBuildRequest(ConsoleRequest).bOk);

    // Pak, cook olmadan gecersiz.
    rgde::BuildRequest PakRequest = Request;
    PakRequest.bCook = false;
    CHECK(!rgde::ValidateBuildRequest(PakRequest).bOk);

    // Shipping + semboller uyari uretir.
    rgde::BuildRequest ShippingRequest = Request;
    ShippingRequest.Target = rgde::BuildTarget::Shipping;
    ShippingRequest.bIncludeDebugSymbols = true;
    const rgde::BuildValidation ShippingValidation = rgde::ValidateBuildRequest(ShippingRequest);
    CHECK(ShippingValidation.bOk);
    CHECK(!ShippingValidation.Warnings.empty());

    // Linux icin .sh yolu kullanilmali.
    rgde::BuildRequest LinuxRequest = Request;
    LinuxRequest.Platform = rgde::TargetPlatform::Linux;
    const rgde::FString LinuxCommand = rgde::GenerateEditorBuildCommand(LinuxRequest);
    CHECK(LinuxCommand.find("Build.sh") != rgde::FString::npos);
}

void TestProjectDescriptor()
{
    BeginTest("ProjectDescriptor");
    const rgde::FString Text = R"({
        "name": "SampleGame",
        "version": "0.2.0",
        "targetPlatforms": ["Windows", "PS5"],
        "modules": ["Engine.Core", "RCAN.RGT", "Editor.UI"],
        "qualityProfile": "Ultra",
        "rendering": { "lumen": true, "pathTracing": true, "upscalerQuality": 3 }
    })";

    const rgde::ProjectLoadResult Loaded = rgde::ParseProjectDescriptor(Text);
    CHECK(Loaded.bOk);
    CHECK(Loaded.Settings.Name == "SampleGame");
    CHECK(Loaded.Settings.EnabledModules.size() == 3);
    CHECK(Loaded.Settings.TargetPlatforms.size() == 2);
    CHECK(Loaded.Settings.ActiveQualityProfile == rgde::QualityProfile::Ultra);
    CHECK(Loaded.Settings.bEnablePathTracing);
    CHECK(Loaded.Settings.bEnableRayTracing); // path tracing RT'yi zorunlu kilar
    CHECK(!Loaded.Warnings.empty());

    // Zorunlu alan eksikse hata.
    const rgde::ProjectLoadResult MissingName = rgde::ParseProjectDescriptor(R"({"version":"1.0"})");
    CHECK(!MissingName.bOk);
    CHECK(!MissingName.Error.empty());

    // Gecersiz JSON hatasi.
    CHECK(!rgde::ParseProjectDescriptor("{oops").bOk);

    // Serilestirme ve geri okuma ayni degerleri vermeli.
    const rgde::FString Serialized = rgde::SerializeProjectDescriptor(Loaded.Settings);
    const rgde::ProjectLoadResult RoundTrip = rgde::ParseProjectDescriptor(Serialized);
    CHECK(RoundTrip.bOk);
    CHECK(RoundTrip.Settings.Name == Loaded.Settings.Name);
    CHECK(RoundTrip.Settings.EnabledModules == Loaded.Settings.EnabledModules);
    CHECK(RoundTrip.Settings.ActiveQualityProfile == Loaded.Settings.ActiveQualityProfile);

    // Gecersiz upscaler degeri kirpilmali.
    const rgde::ProjectLoadResult Clamped = rgde::ParseProjectDescriptor(
        R"({"name":"X","rendering":{"upscalerQuality":9}})");
    CHECK(Clamped.bOk);
    CHECK(Clamped.Settings.UpscalerQuality == 4);
}

void TestModuleCatalog()
{
    BeginTest("ModuleCatalog");
    std::vector<rgde::ModuleDescriptor> Catalog = rgde::BuildDefaultModuleCatalog();
    CHECK(!Catalog.empty());

    rgde::ProjectSettings Settings =
        rgde::MakeDefaultProjectSettings("CatalogTest");
    Settings.EnabledModules = {"RCAN.RCFG", "RCAN.RGT", "Engine.Core"};

    std::vector<rgde::FString> Warnings;
    rgde::ApplyProjectModuleSelection(Settings, Catalog, Warnings);

    rgde::ModuleRegistry Registry;
    rgde::FString Error;
    CHECK(rgde::PopulateRegistry(Registry, Catalog, Error));

    const std::vector<rgde::FString> Order = Registry.ResolveLoadOrder(Error);
    CHECK(Order.size() == 4); // Engine.Core + RGT + RCSR (bagimlilik) + RCFG
    if (Order.size() == 4)
    {
        CHECK(Order[0] == "Engine.Core");
        CHECK(Order[1] == "RCAN.RGT");
        CHECK(Order[2] == "RCAN.RCSR");
        CHECK(Order[3] == "RCAN.RCFG");
    }

    // Projede tanimsiz modul uyari uretmeli.
    Settings.EnabledModules = {"Engine.Core", "RCAN.Unknown"};
    Warnings.clear();
    rgde::ApplyProjectModuleSelection(Settings, Catalog, Warnings);
    CHECK(!Warnings.empty());
}
} // namespace

int main()
{
    std::printf("RGDE Core testleri\n===================\n");

    TestGuid();
    TestJson();
    TestModuleRegistry();
    TestAssetRegistry();
    TestPerformanceMonitor();
    TestMemoryBudget();
    TestQualityProfiles();
    TestRendererBindings();
    TestNeuralBehavior();
    TestBuildConfig();
    TestProjectDescriptor();
    TestModuleCatalog();

    std::printf("===================\n");
    std::printf("%d kontrol, %d basarisiz\n", GChecks, GFailures);
    if (GFailures == 0)
    {
        std::printf("SONUC: BASARILI\n");
        return 0;
    }
    std::printf("SONUC: BASARISIZ\n");
    return 1;
}
