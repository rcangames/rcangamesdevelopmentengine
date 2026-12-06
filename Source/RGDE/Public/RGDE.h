// RGDE - RCAN Games Development Engine
// Source/RGDE/Public/RGDE.h
#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

RGDE_API DECLARE_LOG_CATEGORY_EXTERN(LogRGDE, Log, All);

/**
 * RGDE oyun modulu.
 *
 * RCAN modulleri ayri eklentilerde yasar; bu modul yalnizca oyun tarafi
 * yasam dongusunu ve cekirdek (Engine/Core) ile ilk temasi yonetir.
 */
class FRGDEModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
