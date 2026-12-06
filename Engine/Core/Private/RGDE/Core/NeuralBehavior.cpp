// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/NeuralBehavior.cpp
#include "RGDE/Core/NeuralBehavior.h"

namespace rgde
{
const char* ToString(NpcState State)
{
    switch (State)
    {
    case NpcState::Idle: return "Idle";
    case NpcState::Patrol: return "Patrol";
    case NpcState::Alert: return "Alert";
    case NpcState::Investigate: return "Investigate";
    case NpcState::Chase: return "Chase";
    case NpcState::Attack: return "Attack";
    case NpcState::Flee: return "Flee";
    }
    return "Unknown";
}

NpcState BehaviorBrain::Tick(double DeltaSeconds, const Stimulus& Input, float Health01)
{
    if (DeltaSeconds < 0.0)
    {
        DeltaSeconds = 0.0;
    }
    TimeSinceLastSeen += DeltaSeconds;

    if (Input.bVisible)
    {
        LastKnownDistance = Input.Distance;
        TimeSinceLastSeen = 0.0;
        if (!bWasVisible)
        {
            ++AlertCount;
        }
    }
    bWasVisible = Input.bVisible;

    // Dusuk saglik: kacinma her seyin onunde.
    if (Health01 <= Config.FleeHealthThreshold)
    {
        State = NpcState::Flee;
        return State;
    }

    const float Scale = Config.HysteresisScale > 0.0f ? Config.HysteresisScale : 1.0f;
    const bool bInCombat = State == NpcState::Chase || State == NpcState::Attack;

    if (Input.bVisible)
    {
        if (Input.Distance <= Config.AttackRadius)
        {
            State = NpcState::Attack;
            return State;
        }
        if (Input.Distance <= Config.ChaseRadius * (bInCombat ? Scale : 1.0f))
        {
            State = NpcState::Chase;
            return State;
        }
        if (Input.Distance <= Config.AlertRadius
            && (Input.Threat >= Config.ThreatAlertThreshold || bInCombat))
        {
            State = NpcState::Alert;
            return State;
        }
        State = Input.Threat >= Config.ThreatAlertThreshold ? NpcState::Alert : NpcState::Patrol;
        return State;
    }

    // Hedef gorunmuyor: hafiza penceresi boyunca son bilinen konuma gidilir.
    if (TimeSinceLastSeen <= Config.MemorySeconds && LastKnownDistance <= Config.InvestigateRadius * Scale)
    {
        State = NpcState::Investigate;
        return State;
    }
    if (Input.bHeardNoise)
    {
        State = NpcState::Investigate;
        return State;
    }
    if (bInCombat || State == NpcState::Alert)
    {
        // Hafiza doldu: muharebe durumundan cik.
        State = NpcState::Investigate;
        return State;
    }
    State = NpcState::Idle;
    return State;
}

void BehaviorBrain::Reset()
{
    State = NpcState::Idle;
    LastKnownDistance = 10000.0f;
    TimeSinceLastSeen = 1000.0;
    AlertCount = 0;
    bWasVisible = false;
}
} // namespace rgde
