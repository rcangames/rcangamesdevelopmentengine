// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCPT/Private/RCANPerformanceSubsystem.cpp
#include "RCANPerformanceSubsystem.h"

#include "DynamicRHI.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "RHIGlobals.h"

namespace
{
	FString ToUeString(const rgde::FString& In)
	{
		return FString(UTF8_TO_TCHAR(In.c_str()));
	}

	FString MetricLabel(rgde::Metric Value)
	{
		return FString(UTF8_TO_TCHAR(rgde::ToString(Value)));
	}
}

void URCANPerformanceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Kare siniri delegeleri STATS'a bagli degildir ve her karede tetiklenir.
	BeginFrameHandle = FCoreDelegates::OnBeginFrame.AddUObject(this, &URCANPerformanceSubsystem::HandleBeginFrame);
	EndFrameHandle = FCoreDelegates::OnEndFrame.AddUObject(this, &URCANPerformanceSubsystem::HandleEndFrame);

	UE_LOG(LogTemp, Log, TEXT("RCPT: olcum baslatildi (kare suresi, oyun is parcacigi, GPU, RAM). "
		"Render thread/draw call/ucgen/VRAM icin STATS'siz guvenilir kaynak yok; bu metrikler bilinmiyor olarak isaretlenir."));
}

void URCANPerformanceSubsystem::Deinitialize()
{
	FCoreDelegates::OnBeginFrame.Remove(BeginFrameHandle);
	FCoreDelegates::OnEndFrame.Remove(EndFrameHandle);
	BeginFrameHandle.Reset();
	EndFrameHandle.Reset();

	Monitor.Clear();
	Super::Deinitialize();
}

void URCANPerformanceSubsystem::HandleBeginFrame()
{
	FrameStartSeconds = FPlatformTime::Seconds();
}

void URCANPerformanceSubsystem::HandleEndFrame()
{
	if (!bMonitoring)
	{
		return;
	}

	rgde::FrameSample Sample;

	// Kare suresi: motorun kendi kare suresi (olceklenmis delta).
	const double DeltaSeconds = static_cast<double>(FApp::GetDeltaTime());
	if (DeltaSeconds > 0.0)
	{
		Sample.DeltaSeconds = DeltaSeconds;
		Sample.MarkValid(rgde::Metric::FrameTime);
	}

	// Oyun is parcacigi: bu karede begin->end arasinda gecen gercek sure.
	const double NowSeconds = FPlatformTime::Seconds();
	if (FrameStartSeconds > 0.0)
	{
		const double GameThreadMs = (NowSeconds - FrameStartSeconds) * 1000.0;
		// 0 veya sacma derecede buyuk deger (duraklatma, debugger) olcum sayilmaz.
		if (GameThreadMs > 0.0 && GameThreadMs < 10000.0)
		{
			Sample.GameThreadMs = GameThreadMs;
			Sample.MarkValid(rgde::Metric::GameThread);
		}
	}

	if (bHasExternalRenderThread)
	{
		Sample.RenderThreadMs = ExternalRenderThreadMs;
		Sample.MarkValid(rgde::Metric::RenderThread);
	}

	// GPU: GGPUFrameTime son karenin GPU suresidir (FPlatformTime cevrimi
	// biriminde). RHI hazir degilse veya deger 0 ise olcum bilinmiyor kalir.
	if (bHasExternalGpu)
	{
		Sample.GpuMs = ExternalGpuMs;
		Sample.MarkValid(rgde::Metric::Gpu);
	}
	else if (GDynamicRHI != nullptr && GGPUFrameTime > 0)
	{
		const double GpuMs = static_cast<double>(FPlatformTime::ToMilliseconds(static_cast<uint32>(GGPUFrameTime)));
		if (GpuMs > 0.0 && GpuMs < 10000.0)
		{
			Sample.GpuMs = GpuMs;
			Sample.MarkValid(rgde::Metric::Gpu);
		}
	}

	// RAM: platform bellek istatistigi her zaman guvenilirdir.
	const FPlatformMemoryStats MemoryStats = FPlatformMemory::GetStats();
	if (MemoryStats.UsedPhysical > 0)
	{
		Sample.RamMb = static_cast<double>(MemoryStats.UsedPhysical) / (1024.0 * 1024.0);
		Sample.MarkValid(rgde::Metric::Ram);
	}

	if (bHasExternalDrawCalls)
	{
		Sample.DrawCalls = ExternalDrawCalls;
		Sample.MarkValid(rgde::Metric::DrawCalls);
	}
	if (bHasExternalTriangles)
	{
		Sample.Triangles = ExternalTriangles;
		Sample.MarkValid(rgde::Metric::Triangles);
	}
	if (bHasExternalVram)
	{
		Sample.VramMb = ExternalVramMb;
		Sample.MarkValid(rgde::Metric::Vram);
	}

	Monitor.Push(Sample);
}

void URCANPerformanceSubsystem::SetExternalTimings(double InRenderThreadMs, double InGpuMs,
	uint32_t InDrawCalls, uint64_t InTriangles, double InVramMb)
{
	// 0 = "olcum yok" sozlesmesi; gecersiz degerler metrigi bilinmiyor birakir.
	bHasExternalRenderThread = InRenderThreadMs > 0.0;
	ExternalRenderThreadMs = bHasExternalRenderThread ? InRenderThreadMs : 0.0;

	bHasExternalGpu = InGpuMs > 0.0;
	ExternalGpuMs = bHasExternalGpu ? InGpuMs : 0.0;

	bHasExternalDrawCalls = InDrawCalls > 0;
	ExternalDrawCalls = bHasExternalDrawCalls ? InDrawCalls : 0;

	bHasExternalTriangles = InTriangles > 0;
	ExternalTriangles = bHasExternalTriangles ? InTriangles : 0;

	bHasExternalVram = InVramMb > 0.0;
	ExternalVramMb = bHasExternalVram ? InVramMb : 0.0;
}

bool URCANPerformanceSubsystem::HasFrameTimeMeasurement() const
{
	return Monitor.HasFrameTime();
}

bool URCANPerformanceSubsystem::HasCpuMeasurement() const
{
	return Monitor.ValidCount(rgde::Metric::GameThread) > 0 ||
		Monitor.ValidCount(rgde::Metric::RenderThread) > 0;
}

bool URCANPerformanceSubsystem::HasGpuMeasurement() const
{
	return Monitor.ValidCount(rgde::Metric::Gpu) > 0;
}

float URCANPerformanceSubsystem::GetAverageFps() const
{
	return static_cast<float>(Monitor.AverageFps());
}

float URCANPerformanceSubsystem::GetAverageFrameTimeMs() const
{
	const rgde::MetricStats Stats = Monitor.FrameTimeStats();
	return Stats.bHasValue ? static_cast<float>(Stats.Average * 1000.0) : 0.0f;
}

float URCANPerformanceSubsystem::GetP95FrameTimeMs() const
{
	const rgde::MetricStats Stats = Monitor.FrameTimeStats();
	return Stats.bHasValue ? static_cast<float>(Stats.P95 * 1000.0) : 0.0f;
}

float URCANPerformanceSubsystem::GetAverageCpuMs() const
{
	const rgde::MetricStats Game = Monitor.StatsFor(rgde::Metric::GameThread);
	const rgde::MetricStats Render = Monitor.StatsFor(rgde::Metric::RenderThread);
	if (Game.bHasValue && Render.bHasValue)
	{
		return static_cast<float>(FMath::Max(Game.Average, Render.Average));
	}
	if (Game.bHasValue)
	{
		return static_cast<float>(Game.Average);
	}
	if (Render.bHasValue)
	{
		return static_cast<float>(Render.Average);
	}
	return 0.0f;
}

float URCANPerformanceSubsystem::GetAverageGpuMs() const
{
	const rgde::MetricStats Stats = Monitor.StatsFor(rgde::Metric::Gpu);
	return Stats.bHasValue ? static_cast<float>(Stats.Average) : 0.0f;
}

int32 URCANPerformanceSubsystem::GetBottleneck() const
{
	return static_cast<int32>(Monitor.ClassifyLatest());
}

TArray<FString> URCANPerformanceSubsystem::GetRecommendations() const
{
	TArray<FString> Result;
	for (const rgde::FString& Recommendation : Monitor.BuildRecommendations())
	{
		Result.Add(ToUeString(Recommendation));
	}
	return Result;
}

FString URCANPerformanceSubsystem::GetMeasurementStatus() const
{
	static const rgde::Metric AllMetrics[] = {
		rgde::Metric::FrameTime, rgde::Metric::GameThread, rgde::Metric::RenderThread,
		rgde::Metric::Gpu, rgde::Metric::DrawCalls, rgde::Metric::Triangles,
		rgde::Metric::Ram, rgde::Metric::Vram
	};

	FString Measured;
	FString Unknown;
	for (const rgde::Metric Value : AllMetrics)
	{
		if (Monitor.ValidCount(Value) > 0)
		{
			Measured += (Measured.IsEmpty() ? TEXT("") : TEXT(", ")) + MetricLabel(Value);
		}
		else
		{
			Unknown += (Unknown.IsEmpty() ? TEXT("") : TEXT(", ")) + MetricLabel(Value);
		}
	}

	return FString::Printf(TEXT("Olculen: %s\nBilinmiyor: %s"),
		Measured.IsEmpty() ? TEXT("-") : *Measured,
		Unknown.IsEmpty() ? TEXT("-") : *Unknown);
}
