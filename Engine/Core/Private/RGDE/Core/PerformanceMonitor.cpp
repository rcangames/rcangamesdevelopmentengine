// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/PerformanceMonitor.cpp
#include "RGDE/Core/PerformanceMonitor.h"

#include <algorithm>
#include <cmath>

namespace rgde
{
namespace
{
double Percentile(std::vector<double> Values, double Ratio)
{
    if (Values.empty())
    {
        return 0.0;
    }
    std::sort(Values.begin(), Values.end());
    const double Index = Ratio * static_cast<double>(Values.size() - 1);
    const size_t Low = static_cast<size_t>(Index);
    const size_t High = std::min(Low + 1, Values.size() - 1);
    const double Fraction = Index - static_cast<double>(Low);
    return Values[Low] + (Values[High] - Values[Low]) * Fraction;
}

double ValueOf(const FrameSample& Sample, Metric Value)
{
    switch (Value)
    {
    case Metric::FrameTime: return Sample.DeltaSeconds;
    case Metric::GameThread: return Sample.GameThreadMs;
    case Metric::RenderThread: return Sample.RenderThreadMs;
    case Metric::Gpu: return Sample.GpuMs;
    case Metric::DrawCalls: return static_cast<double>(Sample.DrawCalls);
    case Metric::Triangles: return static_cast<double>(Sample.Triangles);
    case Metric::Ram: return Sample.RamMb;
    case Metric::Vram: return Sample.VramMb;
    default: return 0.0;
    }
}
} // namespace

const char* ToString(Metric Value)
{
    switch (Value)
    {
    case Metric::FrameTime: return "FrameTime";
    case Metric::GameThread: return "GameThread";
    case Metric::RenderThread: return "RenderThread";
    case Metric::Gpu: return "Gpu";
    case Metric::DrawCalls: return "DrawCalls";
    case Metric::Triangles: return "Triangles";
    case Metric::Ram: return "Ram";
    case Metric::Vram: return "Vram";
    default: return "Unknown";
    }
}

const char* ToString(Bottleneck Value)
{
    switch (Value)
    {
    case Bottleneck::Idle: return "Idle";
    case Bottleneck::Balanced: return "Balanced";
    case Bottleneck::CpuBound: return "CPU Bound";
    case Bottleneck::GpuBound: return "GPU Bound";
    case Bottleneck::Unknown: return "Unknown";
    }
    return "Unknown";
}

PerformanceMonitor::PerformanceMonitor(size_t InCapacity)
    : Capacity(InCapacity == 0 ? 1 : InCapacity)
{
    Samples.reserve(Capacity);
}

void PerformanceMonitor::Push(const FrameSample& Sample)
{
    Samples.push_back(Sample);
    if (Samples.size() > Capacity)
    {
        Samples.erase(Samples.begin());
    }
}

void PerformanceMonitor::Clear()
{
    Samples.clear();
}

bool PerformanceMonitor::HasFrameTime() const
{
    return ValidCount(Metric::FrameTime) > 0;
}

size_t PerformanceMonitor::ValidCount(Metric Value) const
{
    size_t Count = 0;
    for (const FrameSample& Sample : Samples)
    {
        if (Sample.IsValid(Value))
        {
            ++Count;
        }
    }
    return Count;
}

double PerformanceMonitor::AverageFps() const
{
    const MetricStats Stats = FrameTimeStats();
    return (Stats.bHasValue && Stats.Average > 1e-9) ? 1.0 / Stats.Average : 0.0;
}

FrameSample PerformanceMonitor::Average() const
{
    FrameSample Result;
    if (Samples.empty())
    {
        return Result;
    }

    // Her alan yalnizca kendi gecerli ornekleri uzerinden ortalanir; gecersiz
    // ornekler 0 gibi davranip ortalamayi asagi cekmez.
    struct Accumulator
    {
        Metric Field;
        double Sum = 0.0;
        size_t Count = 0;
    };
    Accumulator Accumulators[] = {
        { Metric::FrameTime, 0.0, 0 },
        { Metric::GameThread, 0.0, 0 },
        { Metric::RenderThread, 0.0, 0 },
        { Metric::Gpu, 0.0, 0 },
        { Metric::DrawCalls, 0.0, 0 },
        { Metric::Triangles, 0.0, 0 },
        { Metric::Ram, 0.0, 0 },
        { Metric::Vram, 0.0, 0 },
    };

    for (const FrameSample& Sample : Samples)
    {
        for (Accumulator& Entry : Accumulators)
        {
            if (Sample.IsValid(Entry.Field))
            {
                Entry.Sum += ValueOf(Sample, Entry.Field);
                ++Entry.Count;
            }
        }
    }

    for (const Accumulator& Entry : Accumulators)
    {
        if (Entry.Count == 0)
        {
            continue;
        }
        const double Mean = Entry.Sum / static_cast<double>(Entry.Count);
        switch (Entry.Field)
        {
        case Metric::FrameTime: Result.DeltaSeconds = Mean; break;
        case Metric::GameThread: Result.GameThreadMs = Mean; break;
        case Metric::RenderThread: Result.RenderThreadMs = Mean; break;
        case Metric::Gpu: Result.GpuMs = Mean; break;
        case Metric::DrawCalls: Result.DrawCalls = static_cast<uint32_t>(Mean + 0.5); break;
        case Metric::Triangles: Result.Triangles = static_cast<uint64_t>(Mean + 0.5); break;
        case Metric::Ram: Result.RamMb = Mean; break;
        case Metric::Vram: Result.VramMb = Mean; break;
        default: break;
        }
        Result.MarkValid(Entry.Field);
    }
    return Result;
}

MetricStats PerformanceMonitor::StatsFor(Metric Value) const
{
    MetricStats Result;
    std::vector<double> Values;
    Values.reserve(Samples.size());
    for (const FrameSample& Sample : Samples)
    {
        if (Sample.IsValid(Value))
        {
            Values.push_back(ValueOf(Sample, Value));
        }
    }
    if (Values.empty())
    {
        // Olculmedi: 0 dondurmek "0 ms" gibi yanlis bir izlenim verirdi.
        return Result;
    }

    double Sum = 0.0;
    for (const double SampleValue : Values)
    {
        Sum += SampleValue;
    }
    Result.bHasValue = true;
    Result.Count = Values.size();
    Result.Average = Sum / static_cast<double>(Values.size());
    Result.Median = Percentile(Values, 0.5);
    Result.P95 = Percentile(Values, 0.95);
    Result.Min = *std::min_element(Values.begin(), Values.end());
    Result.Max = *std::max_element(Values.begin(), Values.end());
    return Result;
}

MetricStats PerformanceMonitor::FrameTimeStats() const
{
    return StatsFor(Metric::FrameTime);
}

Bottleneck PerformanceMonitor::ClassifyLatest() const
{
    if (Samples.empty())
    {
        return Bottleneck::Idle;
    }
    const FrameSample& Sample = Samples.back();
    if (!Sample.IsValid(Metric::FrameTime))
    {
        // Kare suresi bile bilinmiyorsa siniflandirma yapilamaz.
        return Bottleneck::Unknown;
    }
    if (Sample.DeltaSeconds <= 0.0005)
    {
        return Bottleneck::Idle;
    }

    const bool bCpuKnown = Sample.IsValid(Metric::GameThread) || Sample.IsValid(Metric::RenderThread);
    const bool bGpuKnown = Sample.IsValid(Metric::Gpu);
    if (!bCpuKnown && !bGpuKnown)
    {
        return Bottleneck::Unknown;
    }

    // Tek taraf olculduyse yalnizca "bu taraf butceyi tek basina tuketiyor"
    // denilebilir; diger taraf hakkinda iddia uretilmez.
    const double CpuBudgetMs = Limits.TargetFrameMs * 0.9;
    const double GpuBudgetMs = Limits.TargetFrameMs * 0.9;

    if (bCpuKnown && !bGpuKnown)
    {
        double CpuMs = 0.0;
        if (Sample.IsValid(Metric::GameThread)) CpuMs = std::max(CpuMs, Sample.GameThreadMs);
        if (Sample.IsValid(Metric::RenderThread)) CpuMs = std::max(CpuMs, Sample.RenderThreadMs);
        return CpuMs >= CpuBudgetMs ? Bottleneck::CpuBound : Bottleneck::Unknown;
    }
    if (!bCpuKnown && bGpuKnown)
    {
        return Sample.GpuMs >= GpuBudgetMs ? Bottleneck::GpuBound : Bottleneck::Unknown;
    }

    double CpuMs = 0.0;
    if (Sample.IsValid(Metric::GameThread)) CpuMs = std::max(CpuMs, Sample.GameThreadMs);
    if (Sample.IsValid(Metric::RenderThread)) CpuMs = std::max(CpuMs, Sample.RenderThreadMs);

    // CPU isi kare butcesinin buyuk kismini tuketiyorsa CPU sinirli.
    const double Balance = CpuMs - Sample.GpuMs;
    if (Balance > Limits.CpuOverBudgetMs * 0.5)
    {
        return Bottleneck::CpuBound;
    }
    if (-Balance > Limits.GpuOverBudgetMs * 0.5)
    {
        return Bottleneck::GpuBound;
    }
    return Bottleneck::Balanced;
}

std::vector<FString> PerformanceMonitor::BuildRecommendations() const
{
    std::vector<FString> Result;
    if (Samples.empty())
    {
        Result.push_back("Henuz kare ornegi yok; olcum icin sahneyi calistirin.");
        return Result;
    }

    const FrameSample Mean = Average();
    const MetricStats FrameTime = FrameTimeStats();

    if (!FrameTime.bHasValue)
    {
        Result.push_back("Kare suresi olculemedi; hedef butce karsilastirmasi yapilamiyor.");
        return Result;
    }

    if (FrameTime.Average * 1000.0 > Limits.TargetFrameMs)
    {
        Result.push_back("Ortalama kare suresi hedefin (" +
            std::to_string(static_cast<int>(Limits.TargetFrameMs)) +
            " ms) uzerinde. RCAN RCSR upscaling kalitesini dusurmeyi deneyin.");
    }
    if (FrameTime.P95 > Limits.TargetFrameMs * 1.5)
    {
        Result.push_back("P95 kare suresi " + std::to_string(static_cast<int>(FrameTime.P95 * 1000.0)) +
            " ms: tekil takilmalar (hitch) var. Yeni yuklenen varliklar RCMT streaming ile on-yuklenmeli.");
    }

    const Bottleneck Bound = ClassifyLatest();
    if (Bound == Bottleneck::CpuBound)
    {
        Result.push_back("CPU sinirli: cok sayida aktor/blueprint tick'i var. Tick gruplarini ve RCNI karar sikligini azaltin.");
    }
    else if (Bound == Bottleneck::GpuBound)
    {
        Result.push_back("GPU sinirli: RGT golge/reflection kalitesini dusurun, Lumen yerine yazilim yansimasini test edin.");
    }
    else if (Bound == Bottleneck::Unknown)
    {
        Result.push_back("DarBOGAZ siniflandirmasi icin olcum eksik (GPU veya CPU suresi bilinmiyor); "
            "platform profiler ile GPU/CPU surelerini besleyin.");
    }

    // Yalnizca olculmus metrikler esik karsilastirmasina girer.
    if (Mean.IsValid(Metric::DrawCalls) && Mean.DrawCalls > Limits.HighDrawCalls)
    {
        Result.push_back("Draw call sayisi yuksek (" + std::to_string(Mean.DrawCalls) +
            "). RCWT HLOD/instancing ve materyal birlestirme kullanin.");
    }
    if (Mean.IsValid(Metric::Triangles) && Mean.Triangles > Limits.HighTriangles)
    {
        Result.push_back("Ucgen sayisi yuksek: Nanite etkin mi kontrol edin, LOD mesafelerini RGT ile ayarlayin.");
    }
    if (Mean.IsValid(Metric::Vram) && Mean.VramMb > Limits.VramWarningMb)
    {
        Result.push_back("VRAM kullanimi sinira yaklasmis: RCMT doklari akilli yuklemeye alin, doku boyutlarini dusurun.");
    }
    if (Mean.IsValid(Metric::Ram) && Mean.RamMb > Limits.RamWarningMb)
    {
        Result.push_back("RAM kullanimi yuksek: RCMT streaming penceresini daraltin, kullanilmayan seviyeleri bellekten cikarin.");
    }

    if (Result.empty())
    {
        Result.push_back("Performans hedef araliginda; darBOGAZ tespit edilmedi.");
    }
    return Result;
}
} // namespace rgde
