// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Public/SRGDEPerformancePanel.h
//
// RCPT performans paneli: FPS, kare suresi, P95, darbogaz sinifi ve oneriler.
// Veri kaynagi URCANPerformanceSubsystem'dir (cekirdek rgde::PerformanceMonitor).
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class STextBlock;
class URCANPerformanceSubsystem;

class RGDEDITOR_API SRGDEPerformancePanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRGDEPerformancePanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	URCANPerformanceSubsystem* GetSubsystem() const;
	void Refresh();

	TSharedPtr<STextBlock> StatsText;
	TSharedPtr<STextBlock> RecommendationText;
	TSharedPtr<STextBlock> StatusText;

	double TimeSinceRefresh = 0.0;
};
