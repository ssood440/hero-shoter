#include "RelayGameMode.h"
#include "RelayRunner.h"
#include "RelayGameState.h"
#include "RelayHUD.h"
#include "RelayController.h"
#include "RelayCatalog.h"
#include "Kismet/GameplayStatics.h"
#include "AIController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"

ARelayMode::ARelayMode()
{
	DefaultPawnClass = ARelayRunner::StaticClass();
	HUDClass = ARelayHUD::StaticClass();
	GameStateClass = ARelayState::StaticClass();
	PlayerControllerClass = ARelayController::StaticClass();
}

void ARelayMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	bSolo = UGameplayStatics::HasOption(Options, TEXT("solo"));
	bSiege = UGameplayStatics::HasOption(Options, TEXT("siege"));
}

FString ARelayMode::SaveKey(AController* Who) const
{
	if (!Who) return FString();
	if (APlayerState* PS = Who->PlayerState)
	{
		if (PS->GetUniqueId().IsValid()) return PS->GetUniqueId()->ToString();
		if (!PS->GetPlayerName().IsEmpty()) return PS->GetPlayerName();
	}
	return Who->GetName();
}

int32 ARelayMode::CountTeam(uint8 Team) const
{
	int32 Count = 0;
	if (!GetWorld()) return 0;
	for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		if (It->GetController() && It->Team == Team) ++Count;
	return Count;
}

int32 ARelayMode::CountHumans(uint8 Team) const
{
	int32 Count = 0;
	if (!GetWorld()) return 0;
	for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		if (It->GetController() && !It->bBot && It->Team == Team) ++Count;
	return Count;
}

uint8 ARelayMode::TakeSlot(uint8 Team) const
{
	TArray<bool> Used;
	Used.Init(false, TeamCap());
	if (GetWorld())
	{
		for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		{
			if (!It->GetController() || It->Team != Team) continue;
			if (Used.IsValidIndex(It->Slot)) Used[It->Slot] = true;
		}
	}
	for (int32 Slot = 0; Slot < Used.Num(); ++Slot)
		if (!Used[Slot]) return uint8(Slot);
	return 0;
}

void ARelayMode::DropBot(uint8 Team)
{
	if (!GetWorld()) return;
	for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
	{
		if (!It->bBot || It->Team != Team) continue;
		if (AController* AI = It->GetController())
		{
			AI->UnPossess();
			AI->Destroy();
		}
		It->Destroy();
		return;
	}
}

uint8 ARelayMode::ChooseTeam() const
{
	if (!bSiege) return CountHumans(0) == 0 ? 0 : 1;
	return CountHumans(0) <= CountHumans(1) ? 0 : 1;
}

void ARelayMode::FillBots()
{
	if (!GetWorld()) return;
	const bool bFill = bSolo || bSiege || GetNetMode() == NM_DedicatedServer;
	if (!bFill) return;
	const int32 Cap = TeamCap();
	for (uint8 Team = 0; Team < 2; ++Team)
	{
		while (CountTeam(Team) < Cap)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const uint8 Slot = TakeSlot(Team);
			const float Y = bSiege ? (float(Slot) - 2.f) * 220.f : 0.f;
			ARelayRunner* Bot = GetWorld()->SpawnActor<ARelayRunner>(FVector(Team ? 3450 : -3450, Y, 112), FRotator(0, Team ? 180 : 0, 0), Params);
			if (!Bot) break;
			Bot->bBot = true;
			Bot->SetTeam(Team, Slot);
			const uint8 Pick = uint8(FMath::Rand() % FRelayCatalog::Count());
			Bot->HeroId = Pick;
			Bot->TalentId = uint8(FMath::Rand() % FRelayCatalog::TalentCount());
			Bot->CardMask = uint8(FMath::Rand() % 8);
			Bot->ApplyHero();
			Bot->bHeroLocked = true;
			Bot->bReady = true;
			if (AAIController* AI = GetWorld()->SpawnActor<AAIController>())
			{
				AI->Possess(Bot);
				AI->SetControlRotation(FRotator(0, Team ? 180 : 0, 0));
			}
			UE_LOG(LogTemp, Display, TEXT("RELAY bot team %d as %s"), Team, FRelayCatalog::Hero(Pick).Name);
		}
	}
}

void ARelayMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	if (GetNumPlayers() >= TeamCap() * 2) ErrorMessage = TEXT("Match full");
}

void ARelayMode::RestartPlayer(AController* NewPlayer)
{
	const FString Key = SaveKey(NewPlayer);
	FRelaySavedFighter* Old = Saved.Find(Key);
	uint8 Team = Old ? Old->Team : ChooseTeam();
	if (CountTeam(Team) >= TeamCap()) DropBot(Team);
	if (CountTeam(Team) >= TeamCap()) Team = Team ? 0 : 1;
	if (CountTeam(Team) >= TeamCap()) DropBot(Team);
	const uint8 Slot = TakeSlot(Team);
	const FRotator Face(0, Team ? 180 : 0, 0);
	const float Y = bSiege ? (float(Slot) - 2.f) * 220.f : 0.f;
	RestartPlayerAtTransform(NewPlayer, FTransform(Face, FVector(Team ? 3450 : -3450, Y, 112)));
	if (auto* P = Cast<ARelayRunner>(NewPlayer->GetPawn()))
	{
		P->SetTeam(Team, Slot);
		if (Old)
		{
			P->HeroId = Old->HeroId;
			P->TalentId = Old->TalentId;
			P->CardMask = Old->CardMask;
			P->ItemMask = Old->ItemMask;
			P->Credits = Old->Credits;
			P->Kills = Old->Kills;
			P->Deaths = Old->Deaths;
			P->bHeroLocked = Old->bHeroLocked;
			P->ApplyHero();
			P->Health = P->MaxHealth;
			UE_LOG(LogTemp, Display, TEXT("RELAY restored %s"), *Key);
		}
	}
	FillBots();
}

void ARelayMode::Logout(AController* Exiting)
{
	if (auto* P = Cast<ARelayRunner>(Exiting ? Exiting->GetPawn() : nullptr))
	{
		FRelaySavedFighter Save;
		Save.HeroId = P->HeroId;
		Save.TalentId = P->TalentId;
		Save.CardMask = P->CardMask;
		Save.ItemMask = P->ItemMask;
		Save.Team = P->Team;
		Save.Slot = P->Slot;
		Save.Credits = P->Credits;
		Save.Kills = P->Kills;
		Save.Deaths = P->Deaths;
		Save.bHeroLocked = P->bHeroLocked;
		Saved.Add(SaveKey(Exiting), Save);
	}
	Super::Logout(Exiting);
	if (auto* State = GetWorld()->GetGameState<ARelayState>())
	{
		if (!bSiege) State->ResetMatch();
		else FillBots();
	}
}
