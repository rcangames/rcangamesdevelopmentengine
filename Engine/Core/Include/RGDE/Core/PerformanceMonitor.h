// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/PerformanceMonitor.h
//
// RCAN Performance Technology (RCPT) cekirdegi: kare ornekleri toplama,
// istatistik (ortalama / P95 / min / max), CPU-GPU darBOGAZ siniflandirmasi ve
// kural tabanli optimizasyon onerileri.
//
// Olcum kaynagi ile yorum ayridir. Her ornek, hangi alanlarin GERCEKTEN
// olculdugunu `ValidMetrics` ile bildirir; olculemeyen alanlar 0 olarak
// ortalamaya katilmaz ve istatistikte "bilinmiyor" (bHasValue == false) olarak
// raporlanir. Boylece "0 ms GPU" gibi yanlis bir sonuc uretilmez.
#pragma once

#include "RGDE/Core/Types.h"

#include <vector>

namespace rgde
{
// Olculebilen metrikler. Sirasi `MetricBit` ile bit maskesine eslenir.
enum class Metric : uint32_t
{
    FrameTime = 0,   // toplam kare suresi
    GameThread,      // oyun is parcacigi isi
    RenderThread,    // render is parcacigi isi
    Gpu,             // GPU suresi
    DrawCalls,       // kare basina draw call
    Triangles,       // kare basina ucgen
    Ram,             // kullanilan fiziksel bellek
    Vram,            // kullanilan video bellegi
    Count
};

const char* ToString(Metric Value);

constexpr uint32_t MetricBit(Metric Value)
{
    return 1u << static_cast<uint32_t>(Value);
}

// Tum metrikler gecerli (testler ve elle beslenen ornekler icin).
constexpr uint32_t AllMetricBits = (1u << static_cast<uint32_t>(Metric::Count)) - 1u;

struct FrameSample
{
    double DeltaSeconds = 0.0;     // toplam kare suresi
    double GameThreadMs = 0.0;
    double RenderThreadMs = 0.0;
    double GpuMs = 0.0;
    uint32_t DrawCalls = 0;
    uint64_t Triangles = 0;
    double RamMb = 0.0;
    double VramMb = 0.0;

    // Hangi alanlarin gercek olcum oldugu. Varsayilan: hicbiri. Bir alani
    // doldurup isaretlemeyi unutan kaynak, istatistikte bilinmiyor sayilir;
    // boylece hatali veri sessizce yayilmaz.
    uint32_t ValidMetrics = 0;

    bool IsValid(Metric Value) const { return (ValidMetrics & MetricBit(Value)) != 0; }
    void MarkValid(Metric Value) { ValidMetrics |= MetricBit(Value); }
    void MarkInvalid(Metric Value) { ValidMetrics &= ~MetricBit(Value); }
    void MarkAllValid() { ValidMetrics = AllMetricBits; }
};

struct MetricStats
{
    // false ise ornek yok veya metrik hic olculmedi; sayisal alanlar anlamsizdir.
    bool bHasValue = false;
    double Average = 0.0;
    double Median = 0.0;
    double P95 = 0.0;
    double Min = 0.0;
    double Max = 0.0;
    size_t Count = 0; // yalnizca gecerli ornek sayisi
};

// Not: Unknown sona eklendi; arayuzdeki 0..3 eslemesi degismesin.
enum class Bottleneck
{
    Idle,       // kare suresi ihmal edilebilir (menu / yukleme)
    Balanced,
    CpuBound,   // game thread veya render thread GPU'yu bekletiyor
    GpuBound,
    Unknown     // olcum eksik: siniflandirma yapilamaz
};

const char* ToString(Bottleneck Value);

class PerformanceMonitor
{
public:
    explicit PerformanceMonitor(size_t Capacity = 240);

    void Push(const FrameSample& Sample);
    void Clear();

    size_t Num() const { return Samples.size(); }
    bool IsEmpty() const { return Samples.empty(); }
    size_t GetCapacity() const { return Capacity; }
    const std::vector<FrameSample>& GetSamples() const { return Samples; }

    // Kare suresi olcumu var mi? (FPS ve P95 icin on kosul.)
    bool HasFrameTime() const;

    // Gecerli kare suresi orneklerinin ortalamasindan FPS. Olcum yoksa 0.
    double AverageFps() const;

    // Alan bazinda yalnizca gecerli ornekler uzerinden ortalama. Sonucun
    // ValidMetrics'i hangi alanlarin ortalamasinin gercek oldugunu soyler.
    FrameSample Average() const;

    MetricStats FrameTimeStats() const;

    // Olculmemis metrik icin bHasValue == false ve Count == 0 doner.
    MetricStats StatsFor(Metric Value) const;

    // Bir metrigin gecerli ornek sayisi.
    size_t ValidCount(Metric Value) const;

    Bottleneck ClassifyLatest() const;

    // Ortalama ornekler ve tanimli esikler uzerinden oneri listesi uretir.
    // Olculemeyen metrikler icin oneri uretilmez; eksik olcum ayrica bildirilir.
    std::vector<FString> BuildRecommendations() const;

    // Onerilerin dayandigi esikler (test ve arayuz icin gorunur).
    struct Thresholds
    {
        double TargetFrameMs = 16.667;   // 60 FPS
        double CpuOverBudgetMs = 14.0;
        double GpuOverBudgetMs = 14.0;
        uint32_t HighDrawCalls = 2500;
        uint64_t HighTriangles = 12'000'000;
        double VramWarningMb = 7800.0;
        double RamWarningMb = 14000.0;
    };

    const Thresholds& GetThresholds() const { return Limits; }
    void SetThresholds(const Thresholds& In) { Limits = In; }

private:
    size_t Capacity;
    std::vector<FrameSample> Samples;
    Thresholds Limits;
};
} // namespace rgde
