// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/Private/RGDEEditorModule.cpp
#include "RGDEEditorModule.h"

#include "RGDEStyle.h"
#include "SRGDEAssistantPanel.h"
#include "SRGDEPerformancePanel.h"

#include "Framework/Docking/TabManager.h"
#include "Modules/ModuleManager.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "RGDEEditor"

namespace
{
	const FName PerformanceTabId("RGDEPerformance");
	const FName AssistantTabId("RGDEAssistant");
}

FRGDEEditorModule& FRGDEEditorModule::Get()
{
	return FModuleManager::Get().LoadModuleChecked<FRGDEEditorModule>("RGDEEditor");
}

FName FRGDEEditorModule::GetPerformanceTabId()
{
	return PerformanceTabId;
}

FName FRGDEEditorModule::GetAssistantTabId()
{
	return AssistantTabId;
}

void FRGDEEditorModule::StartupModule()
{
	FRGDEStyle::Initialize();

	FGlobalTabmanager::Get()
		->RegisterNomadTabSpawner(PerformanceTabId,
			FOnSpawnTab::CreateRaw(this, &FRGDEEditorModule::SpawnPerformanceTab))
		.SetDisplayName(LOCTEXT("PerformanceTabTitle", "RCAN Performance"))
		.SetTooltipText(LOCTEXT("PerformanceTabTooltip", "RCPT olcumleri, darbogaz ve oneriler"))
		.SetMenuType(ETabSpawnerMenuType::Hidden);

	FGlobalTabmanager::Get()
		->RegisterNomadTabSpawner(AssistantTabId,
			FOnSpawnTab::CreateRaw(this, &FRGDEEditorModule::SpawnAssistantTab))
		.SetDisplayName(LOCTEXT("AssistantTabTitle", "RCAN AI Assistant"))
		.SetTooltipText(LOCTEXT("AssistantTabTooltip", "Onay kapili optimizasyon ve kod onerileri"))
		.SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FRGDEEditorModule::RegisterMenuEntries));
}

void FRGDEEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);

	if (FModuleManager::Get().IsModuleLoaded("RGDEEditor"))
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(PerformanceTabId);
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(AssistantTabId);
	}

	FRGDEStyle::Shutdown();
}

void FRGDEEditorModule::RegisterMenuEntries()
{
	UToolMenus* ToolMenus = UToolMenus::Get();
	if (!ToolMenus)
	{
		return;
	}

	UToolMenu* WindowMenu = ToolMenus->ExtendMenu("LevelEditor.MainMenu.Window");
	if (!WindowMenu)
	{
		return;
	}

	FToolMenuSection& Section = WindowMenu->FindOrAddSection("WindowLayout");

	Section.AddMenuEntry("RGDE.OpenPerformance",
		LOCTEXT("OpenPerformance", "RCAN Performance Monitor"),
		LOCTEXT("OpenPerformanceTooltip", "Gercek zamanli RCPT olcumlerini acar."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FRGDEEditorModule::OpenPerformanceTab)));

	Section.AddMenuEntry("RGDE.OpenAssistant",
		LOCTEXT("OpenAssistant", "RCAN AI Assistant"),
		LOCTEXT("OpenAssistantTooltip", "Onay kapili oneri panelini acar."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FRGDEEditorModule::OpenAssistantTab)));
}

void FRGDEEditorModule::OpenPerformanceTab()
{
	FGlobalTabmanager::Get()->TryInvokeTab(FTabId(PerformanceTabId));
}

void FRGDEEditorModule::OpenAssistantTab()
{
	FGlobalTabmanager::Get()->TryInvokeTab(FTabId(AssistantTabId));
}

TSharedRef<SDockTab> FRGDEEditorModule::SpawnPerformanceTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SRGDEPerformancePanel)
		];
}

TSharedRef<SDockTab> FRGDEEditorModule::SpawnAssistantTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SRGDEAssistantPanel)
		];
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FRGDEEditorModule, RGDEEditor)
