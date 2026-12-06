// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Public/SRGDEAssistantPanel.h
//
// RCAN AI Assistant paneli - onay kapisi.
//
// Bu surumde panel onerileri RCPT olcumlerinden uretir ve kullanici onayi
// toplar. Onerileri proje dosyalarina uygulayan isleyici (model cagrisi +
// dosya yazma) Asama 12'de baglanacaktir; isleyici yoksa panel bunu acikca
// bildirir ve hicbir dosya degistirmez.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SCheckBox;
class STextBlock;
class SVerticalBox;
class URCANPerformanceSubsystem;

class RGDEDITOR_API SRGDEAssistantPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRGDEAssistantPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	URCANPerformanceSubsystem* GetSubsystem() const;
	void RefreshSuggestions();
	FReply OnApplyClicked();
	FReply OnRefreshClicked();
	void SetStatus(const FString& Message);

	TSharedPtr<SVerticalBox> SuggestionsBox;
	TSharedPtr<STextBlock> StatusText;
	TArray<TSharedPtr<SCheckBox>> SuggestionCheckBoxes;
};
