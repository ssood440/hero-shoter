#include "RelayCombat.h"
#include "RelayRunner.h"
#include "RelayGameState.h"
#include "RelayCatalog.h"
#include "Engine/World.h"
#include "EngineUtils.h"

bool RelayCombat::SameTeam(const ARelayRunner* A, const ARelayRunner* B)
{
	return A && B && A->Team == B->Team;
}

void RelayCombat::ChargeUltimate(ARelayRunner* Who, float Amount)
{
	if (!Who || Amount <= 0.f) return;
	Who->UltCharge = FMath::Clamp(Who->UltCharge + Amount, 0.f, 100.f);
}

void RelayCombat::Heal(ARelayRunner* Source, ARelayRunner* Target, float Amount)
{
	if (!Source || !Target || Amount <= 0.f || !Target->InPlay() || Target->Health <= 0.f) return;
	Amount *= Target->HealMul;
	if (Target->AntiHealTime > 0.f) Amount *= 0.25f;
	Target->Health = FMath::Min(Target->MaxHealth, Target->Health + Amount);
	Target->PackFlash = FMath::Max(Target->PackFlash, 0.35f);
	ChargeUltimate(Source, Amount * 0.08f);
	Target->ForceNetUpdate();
}

void RelayCombat::Damage(ARelayRunner* Source, ARelayRunner* Victim, float Amount, bool bCritical)
{
	if (!Source || !Victim || Victim == Source || Amount <= 0.f) return;
	if (SameTeam(Source, Victim) || Victim->Protection > 0.f || !Victim->InPlay() || Victim->Health <= 0.f) return;

	if (Victim->Barrier > 0.f)
	{
		const float Absorbed = FMath::Min(Victim->Barrier, Amount);
		Victim->Barrier -= Absorbed;
		Amount -= Absorbed;
	}
	if (Amount <= 0.f)
	{
		Victim->ForceNetUpdate();
		return;
	}

	const float Now = Source->GetWorld()->GetTimeSeconds();
	Source->LastCombat = Victim->LastCombat = Now;
	Source->bRegenerating = Victim->bRegenerating = false;
	Victim->Health = FMath::Max(0.f, Victim->Health - Amount);
	if (Source->bAntiHealShots) Victim->AntiHealTime = 1.6f;
	ChargeUltimate(Source, Amount * 0.12f);
	ChargeUltimate(Victim, Amount * 0.05f);
	Source->ConfirmHit(Victim, Amount, bCritical, Victim->Health);
	Victim->TookHit(Source->GetActorLocation(), Victim->Health <= 0.f);
	UE_LOG(LogTemp, Display, TEXT("RELAY hit %.0f left %.0f"), Amount, Victim->Health);
	if (Victim->Health > 0.f) return;

	ARelayState* State = Source->GetWorld()->GetGameState<ARelayState>();
	++Source->Kills;
	++Victim->Deaths;
	Source->Credits += 100;
	ChargeUltimate(Source, 8.f);
	if (State)
	{
		if (Source->Team) ++State->GuestKills;
		else ++State->HostKills;
		const int32 TeamScore = Source->Team ? State->GuestKills : State->HostKills;
		if (!State->bSiege && TeamScore >= 5) State->EndMatch(Source->Team == 0);
		else Victim->ResetFighter(false);
	}
	else Victim->ResetFighter(false);
}
