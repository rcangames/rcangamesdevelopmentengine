// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Public/RGDEEditorSettings.h
//
// Editor tercihleri. Config/DefaultEditor.ini icindeki
// [/Script/RGDEEditor.RGDEEditorSettings] bolumunden okunur.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"

#include "RGDEEditorSettings.generated.h"

UCLASS(Config = Editor, DefaultConfig, meta = (DisplayName = "RGDE Editor"))
class RGDEDITOR_API URGDEEditorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	URGDEEditorSettings();

	virtual FName GetCategoryName() const override;

	// Koyu metalik RCAN temasini uygula.
	UPROPERTY(Config, EditAnywhere, Category = "Appearance")
	bool bUseDarkMetallicTheme = true;

	// RCAN vurgu rengi (varsayilan: metalik amber).
	UPROPERTY(Config, EditAnywhere, Category = "Appearance")
	FLinearColor AccentColor = FLinearColor(0.85f, 0.52f, 0.10f, 1.0f);
};
