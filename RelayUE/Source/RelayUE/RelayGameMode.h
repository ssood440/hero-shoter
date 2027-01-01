#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RelayGameMode.generated.h"

class ARelayRunner;
class AController;

USTRUCT()
struct FRelaySavedFighter
{
	GENERATED_BODY()
	uint8 HeroId = 0;
	uint8 TalentId = 0;
	uint8 CardMask = 0;
	uint8 ItemMask = 0;
	uint8 Team = 0;
	uint8 Slot = 0;
	int32 Credits = 0;
	int32 Kills = 0;
	int32 Deaths = 0;
	bool bHeroLocked = false;
};

UCLASS()
class RELAYUE_API ARelayMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ARelayMode();
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	void FillBots();
	uint8 ChooseTeam() const;
	uint8 TakeSlot(uint8 Team) const;
	int32 TeamCap() const { return bSiege ? 5 : 1; }
	int32 CountTeam(uint8 Team) const;
	int32 CountHumans(uint8 Team) const;
	void DropBot(uint8 Team);
	FString SaveKey(AController* Who) const;
	bool bSolo = false;
	bool bSiege = false;
	TMap<FString, FRelaySavedFighter> Saved;
};
