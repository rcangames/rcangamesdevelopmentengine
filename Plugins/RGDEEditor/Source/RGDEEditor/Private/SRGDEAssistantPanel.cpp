// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Private/SRGDEAssistantPanel.cpp
#include "SRGDEAssistantPanel.h"

#include "RGDEStyle.h"
#include "RCANPerformanceSubsystem.h"

#include "Engine/Engine.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "RGDEAssistantPanel"

void SRGDEAssistantPanel::Construct(const FArguments& InArgs)
{
	const FSlateFontInfo HeaderFont = FCoreStyle::GetDefaultFontStyle("Bold", 14);
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 9);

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
				.Padding(0.0f, 0.0f, 0.0f, 4.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("Title", "RCAN AI ASSISTANT"))
					.Font(HeaderFont)
					.ColorAndOpacity(FRGDEStyle::GetAccentColor())
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 10.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("Policy",
						"Kullanici onayi olmadan proje dosyalari degistirilmez. "
						"Asagidaki oneriler mevcut olcumlerden uretilmistir."))
					.Font(BodyFont)
					.AutoWrapText(true)
					.ColorAndOpacity(FRGDEStyle::Get().GetColor("RGDE.Color.TextDim"))
				]

				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				[
					SAssignNew(SuggestionsBox, SVerticalBox)
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 10.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(0.0f, 0.0f, 6.0f, 0.0f)
					[
						SNew(SButton)
						.Text(LOCTEXT("Refresh", "Onerileri Yenile"))
						.OnClicked(FOnClicked::CreateSP(this, &SRGDEAssistantPanel::OnRefreshClicked))
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SButton)
						.Text(LOCTEXT("Apply", "Onayla ve Uygula"))
						.OnClicked(FOnClicked::CreateSP(this, &SRGDEAssistantPanel::OnApplyClicked))
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 8.0f, 0.0f, 0.0f)
				[
					SAssignNew(StatusText, STextBlock)
					.Font(BodyFont)
					.AutoWrapText(true)
					.ColorAndOpacity(FRGDEStyle::Get().GetColor("RGDE.Color.TextDim"))
					.Text(LOCTEXT("Idle", "Hazir."))
				]
			]
		]
	];

	RefreshSuggestions();
}

URCANPerformanceSubsystem* SRGDEAssistantPanel::GetSubsystem() const
{
	return GEngine ? GEngine->GetEngineSubsystem<URCANPerformanceSubsystem>() : nullptr;
}

void SRGDEAssistantPanel::SetStatus(const FString& Message)
{
	if (StatusText.IsValid())
	{
		StatusText->SetText(FText::FromString(Message));
	}
}

void SRGDEAssistantPanel::RefreshSuggestions()
{
	if (!SuggestionsBox.IsValid())
	{
		return;
	}

	SuggestionsBox->ClearChildren();
	SuggestionCheckBoxes.Reset();

	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 9);

	URCANPerformanceSubsystem* Subsystem = GetSubsystem();
	if (!Subsystem)
	{
		SuggestionsBox->AddSlot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Text(LOCTEXT("NoSubsystem", "RCPT alt sistemi bulunamadi; oneri uretilemiyor."))
			.Font(BodyFont)
			.ColorAndOpacity(FRGDEStyle::Get().GetColor("RGDE.Color.Warn"))
		];
		return;
	}

	const TArray<FString> Recommendations = Subsystem->GetRecommendations();
	if (Recommendations.Num() == 0)
	{
		SuggestionsBox->AddSlot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Text(LOCTEXT("NoSuggestions", "Oneri yok: olcumler hedef araliginda."))
			.Font(BodyFont)
			.ColorAndOpacity(FRGDEStyle::Get().GetColor("RGDE.Color.Good"))
		];
		return;
	}

	for (const FString& Recommendation : Recommendations)
	{
		TSharedPtr<SCheckBox> CheckBox;

		SuggestionsBox->AddSlot()
		.AutoHeight()
		.Padding(0.0f, 2.0f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Top)
			[
				SAssignNew(CheckBox, SCheckBox)
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Recommendation))
				.Font(BodyFont)
				.AutoWrapText(true)
				.ColorAndOpacity(FRGDEStyle::GetTextColor())
			]
		];

		SuggestionCheckBoxes.Add(CheckBox);
	}

	SetStatus(FString::Printf(TEXT("%d oneri listelendi."), Recommendations.Num()));
}

FReply SRGDEAssistantPanel::OnRefreshClicked()
{
	RefreshSuggestions();
	return FReply::Handled();
}

FReply SRGDEAssistantPanel::OnApplyClicked()
{
	int32 ApprovedCount = 0;
	for (const TSharedPtr<SCheckBox>& CheckBox : SuggestionCheckBoxes)
	{
		if (CheckBox.IsValid() && CheckBox->IsChecked())
		{
			++ApprovedCount;
		}
	}

	if (ApprovedCount == 0)
	{
		SetStatus(TEXT("Uygulamak icin en az bir oneri secin."));
		return FReply::Handled();
	}

	// Onay modeli calisiyor; uygulama isleyicisi (AI modeli + dosya yazma)
	// Asama 12'de baglanacak. Isleyici olmadigi icin hicbir dosya degismez.
	SetStatus(FString::Printf(
		TEXT("%d oneri onaylandi. Uygulama isleyicisi bagli degil (Asama 12); proje dosyalari degistirilmedi."),
		ApprovedCount));

	UE_LOG(LogTemp, Warning,
		TEXT("RGDE Assistant: %d proposal(s) approved, but no apply handler is registered (stage 12). No files were modified."),
		ApprovedCount);

	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
