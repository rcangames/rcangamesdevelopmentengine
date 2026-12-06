// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Public/RGDEEditorModule.h
//
// RGDE editor modulu: temayi kurar, RCAN panellerini sekmeler olarak kaydeder
// ve Window menusune girisleri ekler.
#pragma once

#include "CoreMinimal.h"
#include "Framework/Docking/TabManager.h"
#include "Modules/ModuleInterface.h"

class SDockTab;
class FSpawnTabArgs;

class RGDEDITOR_API FRGDEEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FRGDEEditorModule& Get();
	static FName GetPerformanceTabId();
	static FName GetAssistantTabId();

private:
	TSharedRef<SDockTab> SpawnPerformanceTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnAssistantTab(const FSpawnTabArgs& Args);

	void RegisterMenuEntries();
	void OpenPerformanceTab();
	void OpenAssistantTab();
};
