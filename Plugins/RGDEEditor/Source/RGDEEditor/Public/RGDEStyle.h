// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Public/RGDEStyle.h
//
// RCAN editor temasi: koyu metalik palet. Renkler tek yerden yonetilir;
// paneller ve gelecekteki tum RGDE arayuzleri bu stiller uzerinden renk alir.
#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateStyle.h"

class RGDEDITOR_API FRGDEStyle
{
public:
	static void Initialize();
	static void Shutdown();

	static const ISlateStyle& Get();
	static FName GetStyleSetName();

	static FLinearColor GetAccentColor();
	static FLinearColor GetPanelColor();
	static FLinearColor GetPanelBorderColor();
	static FLinearColor GetTextColor();

private:
	static TSharedPtr<FSlateStyleSet> StyleSet;
};
