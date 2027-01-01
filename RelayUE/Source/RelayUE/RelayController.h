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
	TSharedPtr<class SWidget> Menu;
	TSharedPtr<class SEditableTextBox> AddressBox;
	FString Status;
	int32 Screen = 0; // 0 main, 1 multiplayer, 2 settings, 3 audio, 4 graphics, 5 controls
	bool bAwarded = false;
};
