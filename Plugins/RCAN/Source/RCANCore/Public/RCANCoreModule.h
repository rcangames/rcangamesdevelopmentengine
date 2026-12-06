// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANCore/Public/RCANCoreModule.h
//
// Cekirdek ile UE5 arasindaki tek gecis noktasi. Tum RCAN modulleri bu modul
// uzerinden rgde:: cekirdegine erisir; cekirdek basligini dogrudan dahil eden
// her modul RCANCore'a bagimli olmalidir.
#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

RCANCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogRCAN, Log, All);

namespace RCAN
{
	// Eklenti surumu ("0.1.0").
	RCANCORE_API const TCHAR* GetVersionString();

	// Cekirdek modul katalogunun yukleme sirasini UE log'una yazar.
	// Basarisizlikta false doner (dongu / bilinmeyen bagimlilik).
	RCANCORE_API bool VerifyModuleCatalog();
}

class RCANCORE_API FRCANCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
