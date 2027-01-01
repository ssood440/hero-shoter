#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "RelayMode.generated.h"

class UCameraComponent;
class UStaticMeshComponent;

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
    bool InPlay() const;
    UPROPERTY(Replicated) bool bGuest=false;
    UPROPERTY(Replicated) bool bBot=false;
    UPROPERTY(Replicated) bool bRegenerating=false;
    UPROPERTY(Replicated) float PackFlash=0;
    UPROPERTY(Replicated) float Protection=0;
    bool bReady=false;
    float LastCombat=0;
    UFUNCTION(Server,Reliable) void ServerAction(uint8 Action);
    UFUNCTION(Client,Reliable) void ConfirmHit(ARelayRunner* Victim,float Amount,bool Critical,float Left);
    UFUNCTION(Client,Reliable) void TookHit(FVector Source,bool Died);
    UFUNCTION(NetMulticast,Unreliable) void Effects(FVector End,bool IsPulse);
    void Strike(ARelayRunner* Victim,float Damage,bool Critical);
    void FireShot();
    void DoPulse();
    void DoDash();
    FVector Incoming=FVector::ZeroVector;
    bool bHead=false, bKillHead=false;
    float LastDamage=0, Feedback=0, KillTime=0, RespawnTime=0;
    TWeakObjectPtr<AActor> LastTarget;
    float TargetHP=0;
    UPROPERTY(Replicated) int32 Ammo=30;
    UPROPERTY(Replicated) int32 Kills=0;
    float AimBlend=0;
    UPROPERTY(Replicated) float Health=400;
    UPROPERTY(Replicated) float DashCD=0;
    UPROPERTY(Replicated) float PulseCD=0;
    UPROPERTY(Replicated) float ReloadTime=0;
    float Confirm=0, Hurt=0;
private:
    UPROPERTY() TObjectPtr<UCameraComponent> View;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rifle;
    float ShotDelay=0;
    bool bTrigger=false;
    bool bAimHeld=false;
    float AimTime=0;
    void StartAim() { bAimHeld=true; }
    void StopAim() { bAimHeld=false; }
    void Forward(float V);
    void Right(float V);
    void LookX(float V);
    void LookY(float V);
    void Press() { ServerAction(1); }
    void Release() { ServerAction(0); }
    void Dash();
    void Pulse();
    void Reload();
    void RestartRound();
    void Leave();
    void BotThink(float Dt);
    float Kick=0;
    float BotStrafe=1.f;
};

UCLASS()
class RELAYUE_API ARelayMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARelayMode();
    virtual void InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage) override;
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    void SpawnBot();
    bool bSolo=false;
    TWeakObjectPtr<ARelayRunner> BotPawn;
};

UCLASS()
class RELAYUE_API ARelayController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void OpenMenu();
    void QueueMenu();
    void CloseMenu();
    void SelectMenu(int Action);
    void Back();
    TSharedPtr<class SWidget> Menu;
    TSharedPtr<class SEditableTextBox> AddressBox;
    FString Status;
    int32 Screen=0; // 0 main, 1 multiplayer, 2 settings, 3 audio, 4 graphics, 5 controls
};

UCLASS()
class RELAYUE_API ARelayState : public AGameStateBase
{
    GENERATED_BODY()
public:
    ARelayState();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    UPROPERTY(Replicated) int32 Phase=0; // Waiting, countdown, live, result
    UPROPERTY(Replicated) float Seconds=300;
    UPROPERTY(Replicated) int32 HostKills=0;
    UPROPERTY(Replicated) int32 GuestKills=0;
    UPROPERTY(Replicated) int32 Packs=3;
    UPROPERTY(Replicated) bool bSolo=false;
    void ResetDuel();
    void EndDuel();
    void Arena();
private:
    float Cool[2]={};
    TWeakObjectPtr<AActor> Kits[2];
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UStaticMesh> Cone;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;

    AActor* Block(FVector Pos,FVector Size,FLinearColor Color,bool bMobile=false);
    UStaticMeshComponent* Detail(AActor* Parent, UStaticMesh* Shape, FVector Offset, FVector Size, FLinearColor Tint);

};

UCLASS()
class RELAYUE_API ARelayHUD : public AHUD
{
    GENERATED_BODY()
    FString HostAddress;
    UPROPERTY(Transient) TObjectPtr<UFont> DisplayFont;
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
};







