#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "RelayObjective.h"
#include "RelayGameState.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;

UCLASS()
class RELAYUE_API ARelayState : public AGameStateBase
{
	GENERATED_BODY()
public:
	ARelayState();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

	UPROPERTY(Replicated) int32 Phase = 0; // 0 select/wait, 1 countdown, 2 live, 3 result
	UPROPERTY(Replicated) float Seconds = 300;
	UPROPERTY(Replicated) int32 HostKills = 0;
	UPROPERTY(Replicated) int32 GuestKills = 0;
	UPROPERTY(Replicated) int32 Packs = 3;
	UPROPERTY(Replicated) bool bSolo = false;
	UPROPERTY(Replicated) bool bSiege = false;
	UPROPERTY(Replicated) float Capture = 0;
	UPROPERTY(Replicated) float Payload = 0;
	UPROPERTY(Replicated) bool bContested = false;
	UPROPERTY(Replicated) bool bAttackersWon = false;

	void ResetMatch();
	void EndMatch(bool bAttackers = false);
	void Arena();
	bool IsSiege() const { return bSiege; }
	void Gather(TArray<class ARelayRunner*>& Out) const;
	bool SidesReady(const TArray<class ARelayRunner*>& Fighters) const;

private:
	float Cool[2] = {};
	FRelayObjective Objective;
	TWeakObjectPtr<AActor> Kits[2];
	TWeakObjectPtr<AActor> PointMark;
	TWeakObjectPtr<AActor> PayloadMark;
	UPROPERTY() TObjectPtr<UStaticMesh> Cube;
	UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
	UPROPERTY() TObjectPtr<UStaticMesh> Cone;
	UPROPERTY() TObjectPtr<UMaterialInterface> Paint;

	AActor* Block(FVector Pos, FVector Size, FLinearColor Color, bool bMobile = false);
	UStaticMeshComponent* Detail(AActor* Parent, UStaticMesh* Shape, FVector Offset, FVector Size, FLinearColor Tint);
	void TickDuel(float Dt, const TArray<class ARelayRunner*>& Fighters);
	void TickSiege(float Dt, const TArray<class ARelayRunner*>& Fighters);
	void TickPacks(float Dt, const TArray<class ARelayRunner*>& Fighters);
	void UpdateSiegeVisuals();
};
