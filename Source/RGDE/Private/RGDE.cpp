// RGDE - RCAN Games Development Engine
// Source/RGDE/Private/RGDE.cpp
#include "RGDE.h"

#include "RCANCoreModule.h"

DEFINE_LOG_CATEGORY(LogRGDE);

void FRGDEModule::StartupModule()
{
	UE_LOG(LogRGDE, Log, TEXT("RGDE runtime module starting (RCAN %s)."), RCAN::GetVersionString());
}

void FRGDEModule::ShutdownModule()
{
	UE_LOG(LogRGDE, Log, TEXT("RGDE runtime module shut down."));
}

IMPLEMENT_PRIMARY_GAME_MODULE(FRGDEModule, RGDE, "RGDE");
