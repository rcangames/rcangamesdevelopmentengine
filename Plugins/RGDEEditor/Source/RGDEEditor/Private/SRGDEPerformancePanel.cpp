// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Private/SRGDEPerformancePanel.cpp
#include "SRGDEPerformancePanel.h"

#include "RGDEStyle.h"
#include "RCANPerformanceSubsystem.h"

#include "Engine/Engine.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "RGDEPerformancePanel"

void SRGDEPerformancePanel::Construct(const FArguments& InArgs)
{
	const FSlateFontInfo HeaderFont = FCoreStyle::GetDefaultFontStyle("Bold", 14);
	const FSlateFontInfo MonoFont = FCoreStyle::GetDefaultFontStyle("Mono", 10);

	ChildSlot
	[
		SNew(SBorder)
		.BorderBackgroundColor(FRGDEStyle::GetPanelBorderColor())
		.Padding(1.0f)
		[
			SNew(SBorder)
			.BorderBackgroundColor(FRGDEStyle::GetPanelColor())
			.Padding(12.0f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 10.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("Title", "RCAN PERFORMANCE (RCPT)"))
					.Font(HeaderFont)
					.ColorAndOpacity(FRGDEStyle::GetAccentColor())
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(StatsText, STextBlock)
					.Font(MonoFont)
					.ColorAndOpacity(FRGDEStyle::GetTextColor())
					.Text(LOCTEXT("Waiting", "Olcum bekleniyor..."))
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 12.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("RecommendationsTitle", "ONERILER"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					.ColorAndOpacity(FRGDEStyle::GetAccentColor())
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 4.0f, 0.0f, 0.0f)
				[
					SAssignNew(RecommendationText, STextBlock)
					.Font(MonoFont)
					.AutoWrapText(true)
					.ColorAndOpacity(FRGDEStyle::GetTextColor())
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 12.0f, 0.0f, 0.0f)
				[
					SAssignNew(StatusText, STextBlock)
					.Font(MonoFont)
					.ColorAndOpacity(FRGDEStyle::Get().GetColor("RGDE.Color.TextDim"))
					.Text(LOCTEXT("Wiring", "Veri kaynagi: URCANPerformanceSubsystem"))
				]
			]
		]
	];

	Refresh();
}

URCANPerformanceSubsystem* SRGDEPerformancePanel::GetSubsystem() const
{
	return GEngine ? GEngine->GetEngineSubsystem<URCANPerformanceSubsystem>() : nullptr;
}

void SRGDEPerformancePanel::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	TimeSinceRefresh += static_cast<double>(DeltaTime);
	if (TimeSinceRefresh >= 0.25)
	{
		TimeSinceRefresh = 0.0;
		Refresh();
	}
}

void SRGDEPerformancePanel::Refresh()
{
	URCANPerformanceSubsystem* Subsystem = GetSubsystem();
	if (!Subsystem)
	{
		if (StatsText.IsValid())
		{
			StatsText->SetText(LOCTEXT("NoSubsystem", "RCPT alt sistemi bulunamadi (eklenti yuklu mu?)"));
		}
		return;
	}

	const int32 BottleneckIndex = Subsystem->GetBottleneck();
	static const TCHAR* BottleneckNames[] = { TEXT("Idle"), TEXT("Balanced"), TEXT("CPU Bound"), TEXT("GPU Bound"), TEXT("Bilinmiyor (olcum eksik)") };
	const TCHAR* BottleneckName = (BottleneckIndex >= 0 && BottleneckIndex < 5)
		? BottleneckNames[BottleneckIndex]
		: TEXT("Bilinmiyor");

	const rgde::PerformanceMonitor& Monitor = Subsystem->GetMonitor();
	const rgde::MetricStats FrameTime = Monitor.FrameTimeStats();
	const rgde::MetricStats Cpu = Monitor.StatsFor(rgde::Metric::GameThread);
	const rgde::MetricStats Gpu = Monitor.StatsFor(rgde::Metric::Gpu);
	const rgde::MetricStats Vram = Monitor.StatsFor(rgde::Metric::Vram);
	const rgde::FrameSample Mean = Monitor.Average();

	// Olculmemis metrik 0 olarak gosterilmez; "bilinmiyor" yazilir.
	auto FormatMs = [](const rgde::MetricStats& In)
	{
		return In.bHasValue ? FString::Printf(TEXT("%.2f ms"), In.Average) : FString(TEXT("bilinmiyor"));
	};

	if (StatsText.IsValid())
	{
		StatsText->SetText(FText::FromString(FString::Printf(
			TEXT("FPS          : %s\n")
			TEXT("Frame time   : %s\n")
			TEXT("P95 frame    : %s\n")
			TEXT("CPU          : %s\n")
			TEXT("GPU          : %s\n")
			TEXT("Draw calls   : %s\n")
			TEXT("Triangles    : %s\n")
			TEXT("VRAM         : %s\n")
			TEXT("RAM          : %s\n")
			TEXT("Bottleneck   : %s\n")
			TEXT("Samples      : %d"),
			FrameTime.bHasValue ? *FString::Printf(TEXT("%.1f"), Monitor.AverageFps()) : TEXT("bilinmiyor"),
			*FormatMs(FrameTime),
			FrameTime.bHasValue ? *FString::Printf(TEXT("%.2f ms"), FrameTime.P95 * 1000.0) : TEXT("bilinmiyor"),
			*FormatMs(Cpu),
			*FormatMs(Gpu),
			Mean.IsValid(rgde::Metric::DrawCalls) ? *FString::Printf(TEXT("%u"), Mean.DrawCalls) : TEXT("bilinmiyor"),
			Mean.IsValid(rgde::Metric::Triangles) ? *FString::Printf(TEXT("%llu"), static_cast<unsigned long long>(Mean.Triangles)) : TEXT("bilinmiyor"),
			*FormatMs(Vram),
			*FormatMs(Monitor.StatsFor(rgde::Metric::Ram)),
			BottleneckName,
			static_cast<int32>(Monitor.Num()))));
	}

	if (RecommendationText.IsValid())
	{
		FString Joined;
		for (const FString& Recommendation : Subsystem->GetRecommendations())
		{
			Joined += TEXT("- ") + Recommendation + TEXT("\n");
		}
		RecommendationText->SetText(FText::FromString(Joined));
	}

	if (StatusText.IsValid())
	{
		StatusText->SetText(FText::FromString(Subsystem->IsMonitoringEnabled()
			? Subsystem->GetMeasurementStatus()
			: FString(TEXT("Izleme kapali"))));
	}
}

#undef LOCTEXT_NAMESPACE
