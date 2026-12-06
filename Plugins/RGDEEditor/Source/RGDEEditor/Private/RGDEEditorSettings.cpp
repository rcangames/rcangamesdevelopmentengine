// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Private/RGDEEditorSettings.cpp
#include "RGDEEditorSettings.h"

URGDEEditorSettings::URGDEEditorSettings()
{
	CategoryName = TEXT("Plugins");
	SectionName = TEXT("RGDE Editor");
}

FName URGDEEditorSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}
