// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCNI/Private/RCANBehaviorComponent.cpp
#include "RCANBehaviorComponent.h"

#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
	ERCANBehaviorState ToUeState(rgde::NpcState State)
	{
		switch (State)
		{
		case rgde::NpcState::Idle: return ERCANBehaviorState::Idle;
		case rgde::NpcState::Patrol: return ERCANBehaviorState::Patrol;
		case rgde::NpcState::Alert: return ERCANBehaviorState::Alert;
		case rgde::NpcState::Investigate: return ERCANBehaviorState::Investigate;
		case rgde::NpcState::Chase: return ERCANBehaviorState::Chase;
		case rgde::NpcState::Attack: return ERCANBehaviorState::Attack;
		case rgde::NpcState::Flee: return ERCANBehaviorState::Flee;
		}
		return ERCANBehaviorState::Idle;
	}
}

URCANBehaviorComponent::URCANBehaviorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void URCANBehaviorComponent::ResetBrain()
{
	Brain.Reset();
	CurrentState = ERCANBehaviorState::Idle;
	DistanceToTarget = 10000.0f;
	bTargetVisible = false;
}

bool URCANBehaviorComponent::ComputeLineOfSight(float& OutDistance) const
{
	const AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World || !Target)
	{
		OutDistance = 10000.0f;
		return false;
	}

	const FVector EyeLocation = Owner->GetActorLocation() + FVector(0.0f, 0.0f, 64.0f);
	const FVector TargetLocation = Target->GetActorLocation();
	OutDistance = static_cast<float>(FVector::Dist(EyeLocation, TargetLocation));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(RCANBehaviorLineOfSight), false, Owner);
	Params.AddIgnoredActor(Target);

	FHitResult Hit;
	const bool bBlocked = World->LineTraceSingleByChannel(
		Hit, EyeLocation, TargetLocation, ECC_Visibility, Params);

	return !bBlocked;
}

void URCANBehaviorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	rgde::Stimulus Stimulus;

	float Distance = 10000.0f;
	bTargetVisible = Target != nullptr && ComputeLineOfSight(Distance);
	DistanceToTarget = Distance;

	Stimulus.Distance = Distance;
	Stimulus.bVisible = bTargetVisible;
	// Tehdit: gorunurluk ve mesafeye bagli basit dogrusal model.
	Stimulus.Threat = bTargetVisible
		? FMath::Clamp(1.0f - (Distance / FMath::Max(1.0f, AlertRadius)), 0.0f, 1.0f)
		: 0.0f;

	Brain.SetConfig([](float Alert, float Chase, float Attack, float Memory) {
		rgde::BrainConfig Config;
		Config.AlertRadius = Alert;
		Config.ChaseRadius = Chase;
		Config.AttackRadius = Attack;
		Config.MemorySeconds = Memory;
		return Config;
	}(AlertRadius, ChaseRadius, AttackRadius, MemorySeconds));

	const rgde::NpcState NewState = Brain.Tick(DeltaTime, Stimulus, Health);
	CurrentState = ToUeState(NewState);
}
