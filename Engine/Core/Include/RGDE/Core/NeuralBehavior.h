// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/NeuralBehavior.h
//
// RCAN Neural Intelligence (RCNI) cekirdegi: deterministik NPC davranis durum
// makinesi. Histerezis (durum titremesini onleme), gorsel hafiza ve "son
// gorulen konum" hafizasi iceren bir karar modeli sunar.
//
// Bu bir ogrenme modeli degil, dogrulanabilir kural motorudur; RCNI'nin UE
// modulu bu beyni Behavior Tree gorevleri ile besler.
#pragma once

#include "RGDE/Core/Types.h"

namespace rgde
{
enum class NpcState
{
    Idle,
    Patrol,
    Alert,
    Investigate,
    Chase,
    Attack,
    Flee
};

const char* ToString(NpcState State);

struct Stimulus
{
    float Threat = 0.0f;        // 0..1 algilanan tehdit
    float Distance = 10000.0f;  // hedefe mesafe (cm)
    bool bVisible = false;      // hedef goruluyor mu
    bool bHeardNoise = false;   // ses/duyum alindi mi
};

struct BrainConfig
{
    float AlertRadius = 1800.0f;
    float InvestigateRadius = 1200.0f;
    float ChaseRadius = 800.0f;
    float AttackRadius = 140.0f;
    float FleeHealthThreshold = 0.25f;
    float ThreatAlertThreshold = 0.35f;
    float MemorySeconds = 6.0f;      // hedef kaybolduktan sonra hatirlama
    float HysteresisScale = 1.2f;    // durum gecislerinde esik genislemesi
};

class BehaviorBrain
{
public:
    BehaviorBrain() = default;
    explicit BehaviorBrain(const BrainConfig& Config) : Config(Config) {}

    // Kareyi isler ve yeni durumu dondurur. Deterministik: ayni girdi dizisi
    // ayni cikti dizisini uretir.
    NpcState Tick(double DeltaSeconds, const Stimulus& Input, float Health01);

    NpcState GetState() const { return State; }
    void SetConfig(const BrainConfig& In) { Config = In; }
    const BrainConfig& GetConfig() const { return Config; }

    // Hafiza: hedefin son gorulen mesafesi ve o zamandan bu yana gecen sure.
    float GetLastKnownDistance() const { return LastKnownDistance; }
    double GetTimeSinceLastSeen() const { return TimeSinceLastSeen; }
    int32_t GetAlertCount() const { return AlertCount; }

    void Reset();

private:
    BrainConfig Config;
    NpcState State = NpcState::Idle;
    float LastKnownDistance = 10000.0f;
    double TimeSinceLastSeen = 1000.0;
    int32_t AlertCount = 0;
    bool bWasVisible = false;
};
} // namespace rgde
