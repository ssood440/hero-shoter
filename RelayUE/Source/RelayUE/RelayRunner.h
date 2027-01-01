#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RelayRunner.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class ARelayController;

UCLASS()
class RELAYUE_API ARelayRunner : public ACharacter
{
	GENERATED_BODY()
public:
	ARelayRunner();
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual void Tick(float Dt) override;

	void ResetFighter(bool bNewMatch);
	void SetSide(bool bSecond);
	void SetTeam(uint8 InTeam, uint8 InSlot);
	void ApplyHero();
	void ApplyLoadout();
	bool InPlay() const;
	bool IsAlive() const { return Health > 0.f; }
	int32 MagSize() const;
	FVector SpawnPoint() const;
	const struct FRelayHeroDef& Def() const;
	void RecordPose();
	bool SamplePose(float Time, FVector& OutLoc, FRotator& OutRot) const;
	float ServerNow() const;

	UPROPERTY(ReplicatedUsing=OnRep_Hero) uint8 HeroId = 0;
	UPROPERTY(Replicated) bool bHeroLocked = false;
	UPROPERTY(Replicated) bool bGuest = false;
	UPROPERTY(Replicated) uint8 Team = 0;
	UPROPERTY(Replicated) uint8 Slot = 0;
	UPROPERTY(Replicated) uint8 TalentId = 0;
	UPROPERTY(Replicated) uint8 CardMask = 0;
	UPROPERTY(Replicated) uint8 ItemMask = 0;
	UPROPERTY(Replicated) bool bBot = false;
	UPROPERTY(Replicated) bool bRegenerating = false;
	UPROPERTY(Replicated) float PackFlash = 0;
	UPROPERTY(Replicated) float Protection = 0;
	UPROPERTY(Replicated) int32 Ammo = 30;
	UPROPERTY(Replicated) int32 Kills = 0;
	UPROPERTY(Replicated) int32 Deaths = 0;
	UPROPERTY(Replicated) int32 Credits = 0;
	UPROPERTY(Replicated) float DamageMul = 1.f;
	UPROPERTY(Replicated) float SpeedMul = 1.f;
	UPROPERTY(Replicated) float CooldownMul = 1.f;
	UPROPERTY(Replicated) float HealMul = 1.f;
	UPROPERTY(Replicated) int32 MagBonus = 0;
	UPROPERTY(Replicated) float AntiHealTime = 0;
	UPROPERTY(Replicated) bool bReveal = false;
	UPROPERTY(Replicated) bool bAntiHealShots = false;
	UPROPERTY(Replicated) float Health = 400;
	UPROPERTY(Replicated) float MaxHealth = 400;
	UPROPERTY(Replicated) float MobilityCD = 0;
	UPROPERTY(Replicated) float SkillCD = 0;
	UPROPERTY(Replicated) float ReloadTime = 0;
	UPROPERTY(Replicated) float UltCharge = 0;
	UPROPERTY(Replicated) float Barrier = 0;
	UPROPERTY(Replicated) float BarrierTime = 0;
	UPROPERTY(Replicated) float SlowTime = 0;
	UPROPERTY(Replicated) float OverdriveTime = 0;

	bool bReady = false;
	float LastCombat = 0;
	float AimBlend = 0;
	float Confirm = 0, Hurt = 0;
	float LastDamage = 0, Feedback = 0, KillTime = 0, RespawnTime = 0;
	float TargetHP = 0;
	FVector Incoming = FVector::ZeroVector;
	bool bHead = false, bKillHead = false;
	bool bShopOpen = false;
	bool bScoreboard = false;
	TWeakObjectPtr<AActor> LastTarget;

	UFUNCTION() void OnRep_Hero();
	UFUNCTION(Server, Reliable) void ServerAction(uint8 Action);
	UFUNCTION(Server, Reliable) void ServerFire(uint16 ShotId, float ClientTime, FRotator Aim);
	UFUNCTION(Server, Reliable) void ServerSelectHero(uint8 Id, bool bLock);
	UFUNCTION(Server, Reliable) void ServerSelectTalent(uint8 Id);
	UFUNCTION(Server, Reliable) void ServerToggleCard(uint8 Id);
	UFUNCTION(Server, Reliable) void ServerBuyItem(uint8 Id);
	void BuyItem(uint8 Id);
	UFUNCTION(Client, Reliable) void ConfirmHit(ARelayRunner* Victim, float Amount, bool Critical, float Left);
	UFUNCTION(Client, Reliable) void TookHit(FVector Source, bool Died);
	UFUNCTION(NetMulticast, Unreliable) void Effects(FVector End, bool IsPulse);

	void FireShot(const FRotator& Aim, float ShotTime);
	void UseMobility();
	void UseSkill();
	void UseUltimate();

private:
	UPROPERTY() TObjectPtr<UCameraComponent> View;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Rifle;
	float ShotDelay = 0;
	bool bTrigger = false;
	bool bAimHeld = false;
	float AimTime = 0;
	float Kick = 0;
	float BotStrafe = 1.f;

	void StartAim() { bAimHeld = true; }
	void StopAim() { bAimHeld = false; }
	void Forward(float V);
	void Right(float V);
	void LookX(float V);
	void LookY(float V);
	void Press() { bTrigger = true; }
	void Release() { bTrigger = false; }
	void Mobility() { ServerAction(2); }
	void Skill() { ServerAction(3); }
	void Reload() { ServerAction(4); }
	void Ultimate() { ServerAction(7); }
	void LockHero() { ServerSelectHero(HeroId, true); }
	void ToggleShop();
	void ShowScore() { bScoreboard = true; }
	void HideScore() { bScoreboard = false; }
	void PickHero(int32 Id);
	void Hero1() { PickHero(0); }
	void Hero2() { PickHero(1); }
	void Hero3() { PickHero(2); }
	void Hero4() { PickHero(3); }
	void Hero5() { PickHero(4); }
	void Hero6() { PickHero(5); }
	void Hero7() { PickHero(6); }
	void Hero8() { PickHero(7); }
	void RestartRound();
	void Leave();
	void BotThink(float Dt);
	void ActivateAbility(const struct FRelayAbilityDef& Ability, float& Cooldown);
	bool TraceShot(const FVector& Dir, float ShotTime, FHitResult& Result, bool& bCritical);
	void RefreshMoveSpeed();
	void TryLocalFire();
	struct FRelayPose
	{
		float Time = 0.f;
		FVector Loc = FVector::ZeroVector;
		FRotator Rot = FRotator::ZeroRotator;
	};
	TArray<FRelayPose> History;
	uint16 LocalShotId = 0;
	uint16 LastShotId = 0;
	float ClientShotDelay = 0.f;
};
