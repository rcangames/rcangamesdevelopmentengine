// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Private/RGDEStyle.cpp
#include "RGDEStyle.h"

#include "RGDEEditorSettings.h"
#include "Styling/SlateStyleRegistry.h"

TSharedPtr<FSlateStyleSet> FRGDEStyle::StyleSet = nullptr;

FName FRGDEStyle::GetStyleSetName()
{
	static const FName Name("RGDEStyle");
	return Name;
}

void FRGDEStyle::Initialize()
{
	if (StyleSet.IsValid())
	{
		return;
	}

	const URGDEEditorSettings* Settings = GetDefault<URGDEEditorSettings>();
	const FLinearColor Accent = Settings
		? Settings->AccentColor
		: FLinearColor(0.85f, 0.52f, 0.10f, 1.0f);

	StyleSet = MakeShared<FSlateStyleSet>(GetStyleSetName());

	// Koyu metalik palet: neredeyse siyah zemin, celik grisi paneller,
	// amber vurgu.
	StyleSet->Set("RGDE.Color.Background", FLinearColor(0.026f, 0.028f, 0.033f, 1.0f));
	StyleSet->Set("RGDE.Color.Panel", FLinearColor(0.070f, 0.076f, 0.086f, 1.0f));
	StyleSet->Set("RGDE.Color.PanelBorder", FLinearColor(0.150f, 0.160f, 0.180f, 1.0f));
	StyleSet->Set("RGDE.Color.Outline", FLinearColor(0.055f, 0.058f, 0.066f, 1.0f));
	StyleSet->Set("RGDE.Color.Accent", Accent);
	StyleSet->Set("RGDE.Color.AccentDim", Accent.CopyWithNewOpacity(0.45f));
	StyleSet->Set("RGDE.Color.Text", FLinearColor(0.855f, 0.870f, 0.890f, 1.0f));
	StyleSet->Set("RGDE.Color.TextDim", FLinearColor(0.520f, 0.540f, 0.580f, 1.0f));
	StyleSet->Set("RGDE.Color.Good", FLinearColor(0.360f, 0.780f, 0.420f, 1.0f));
	StyleSet->Set("RGDE.Color.Warn", FLinearColor(0.950f, 0.720f, 0.240f, 1.0f));
	StyleSet->Set("RGDE.Color.Error", FLinearColor(0.900f, 0.320f, 0.280f, 1.0f));

	FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
}

void FRGDEStyle::Shutdown()
{
	if (StyleSet.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
		StyleSet.Reset();
	}
}

const ISlateStyle& FRGDEStyle::Get()
{
	check(StyleSet.IsValid());
	return *StyleSet;
}

FLinearColor FRGDEStyle::GetAccentColor()
{
	return Get().GetColor("RGDE.Color.Accent").GetSpecifiedColor();
}

FLinearColor FRGDEStyle::GetPanelColor()
{
	return Get().GetColor("RGDE.Color.Panel").GetSpecifiedColor();
}

FLinearColor FRGDEStyle::GetPanelBorderColor()
{
	return Get().GetColor("RGDE.Color.PanelBorder").GetSpecifiedColor();
}

FLinearColor FRGDEStyle::GetTextColor()
{
	return Get().GetColor("RGDE.Color.Text").GetSpecifiedColor();
}
