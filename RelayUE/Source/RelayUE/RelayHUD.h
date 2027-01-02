#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RelayHUD.generated.h"

UCLASS()
class RELAYUE_API ARelayHUD : public AHUD
{
	GENERATED_BODY()
	FString HostAddress;
    double SampleStart = 0;
    int32 SampleFrames = 0;
    int32 DisplayFPS = 0;
	UPROPERTY(Transient) TObjectPtr<UFont> DisplayFont;
public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;
};
