#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RelayController.generated.h"

UCLASS()
class RELAYUE_API ARelayController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float DeltaTime) override;
	void OpenMenu();
	void QueueMenu();
	void CloseMenu();
	void SelectMenu(int Action);
	void Back();
    void CleanupRoom();
    void AwaitRoomCleanup(int32 Action, FString Code, int32 Checks);
    bool bOnlineBusy = false;
    void OnlineRoom(int32 Action, FString Code);
    void LoginForRoom(int32 Action, FString Code, int32 RetriesLeft);
    void RoomReady(int32 Action, FString Code);
    void FindRoom(FString Code, int32 Attempt);
    void RoomError(FString Message);
	TSharedPtr<class SWidget> Menu;
	TSharedPtr<class SEditableTextBox> AddressBox;
	FString Status;
	int32 Screen = 0; // 0 main, 1 multiplayer, 2 settings, 3 audio, 4 graphics, 5 controls
	bool bAwarded = false;
};
