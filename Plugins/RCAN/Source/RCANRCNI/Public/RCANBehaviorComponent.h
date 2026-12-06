// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCNI/Public/RCANBehaviorComponent.h
//
// RCNI (RCAN Neural Intelligence) davranis bileseni. Cekirdekteki
// rgde::BehaviorBrain'i aktore baglar: gorus/duyum girdileri her karede
// toplanir, durum makinesi calisir ve sonuc Blueprint'e acilir.
//
// Bu bilesen kararvericidir; animasyon ve hasar uygulamasi oyun tarafindadir.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "RGDE/Core/NeuralBehavior.h"

#include "RCANBehaviorComponent.generated.h"

UENUM(BlueprintType)
enum class ERCANBehaviorState : uint8
{
	Idle,
	Patrol,
	Alert,
	Investigate,
	Chase,
	Attack,
	Flee
};

UCLASS(ClassGroup = (RCAN), meta = (BlueprintSpawnableComponent, DisplayName = "RCAN Behavior"))
class RCANRCNI_API URCANBehaviorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URCANBehaviorComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RCAN|AI")
	TObjectPtr<AActor> Target;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RCAN|AI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Health = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RCAN|AI")
	float AlertRadius = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RCAN|AI")
	float ChaseRadius = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RCAN|AI")
	float AttackRadius = 140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RCAN|AI")
	float MemorySeconds = 6.0f;

	UPROPERTY(BlueprintReadOnly, Category = "RCAN|AI")
	ERCANBehaviorState CurrentState = ERCANBehaviorState::Idle;

	UPROPERTY(BlueprintReadOnly, Category = "RCAN|AI")
	float DistanceToTarget = 10000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "RCAN|AI")
	bool bTargetVisible = false;

	UFUNCTION(BlueprintCallable, Category = "RCAN|AI")
	void ResetBrain();

private:
	// Gorus kontrolu: goz noktasindan hedefe giden hattin kesilip kesilmedigi.
	bool ComputeLineOfSight(float& OutDistance) const;

	rgde::BehaviorBrain Brain;
};
