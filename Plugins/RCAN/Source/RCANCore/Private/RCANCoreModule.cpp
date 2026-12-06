// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANCore/Private/RCANCoreModule.cpp
#include "RCANCoreModule.h"

#include "RGDE/Core/ModuleCatalog.h"
#include "RGDE/Core/ModuleRegistry.h"

DEFINE_LOG_CATEGORY(LogRCAN);

namespace RCAN
{
	const TCHAR* GetVersionString()
	{
		return TEXT("0.1.0");
	}

	bool VerifyModuleCatalog()
	{
		std::vector<rgde::ModuleDescriptor> Catalog = rgde::BuildDefaultModuleCatalog();

		rgde::ModuleRegistry Registry;
		rgde::FString Error;
		if (!rgde::PopulateRegistry(Registry, Catalog, Error))
		{
			UE_LOG(LogRCAN, Error, TEXT("ModuleCatalog: %s"), UTF8_TO_TCHAR(Error.c_str()));
			return false;
		}

		const std::vector<rgde::FString> Order = Registry.ResolveLoadOrder(Error);
		if (Order.empty())
		{
			UE_LOG(LogRCAN, Error, TEXT("ModuleCatalog resolution failed: %s"), UTF8_TO_TCHAR(Error.c_str()));
			return false;
		}

		UE_LOG(LogRCAN, Log, TEXT("RGDE module catalog resolved (%d modules):"), static_cast<int32>(Order.size()));
		for (size_t Index = 0; Index < Order.size(); ++Index)
		{
			const rgde::ModuleDescriptor* Descriptor = Registry.Find(Order[Index]);
			UE_LOG(LogRCAN, Log, TEXT("  %2d. %-28s [%s]"), static_cast<int>(Index + 1),
				UTF8_TO_TCHAR(Order[Index].c_str()),
				Descriptor ? UTF8_TO_TCHAR(rgde::ToString(Descriptor->Phase)) : TEXT("?"));
		}
		return true;
	}
}

void FRCANCoreModule::StartupModule()
{
	RCAN::VerifyModuleCatalog();
}

void FRCANCoreModule::ShutdownModule()
{
}
