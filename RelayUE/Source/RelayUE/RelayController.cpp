#include "RelayController.h"
#include "RelayRunner.h"
#include "RelayGameState.h"
#include "RelaySettings.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Camera/CameraActor.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ARelayController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;
	FRelaySettings::Get().ApplyAll();
	const bool Solo = GetWorld() && GetWorld()->URL.HasOption(TEXT("solo"));
	if (GetNetMode() == NM_Standalone && !Solo) { CleanupRoom(); OpenMenu(); }
	else
	{
		bEnableClickEvents = true;
		bShowMouseCursor = true;
		SetInputMode(FInputModeGameAndUI());
	}
}

void ARelayController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!IsLocalController() || Menu.IsValid()) return;
	auto* P = Cast<ARelayRunner>(GetPawn());
	auto* State = GetWorld() ? GetWorld()->GetGameState<ARelayState>() : nullptr;

	const bool Shop = P && P->bShopOpen && P->InPlay();
	const bool Overlay = Shop;
	bEnableClickEvents = Overlay;
	bShowMouseCursor = Overlay;
	if (Overlay) SetInputMode(FInputModeGameAndUI());
	else
	{
		SetInputMode(FInputModeGameOnly());
		bShowMouseCursor = false;
	}
	if (State && P && State->Phase == 3)
	{
		if (!bAwarded)
		{
			const bool Won = State->bSiege
				? State->bAttackersWon == !P->bGuest
				: (P->bGuest ? State->GuestKills : State->HostKills) > (P->bGuest ? State->HostKills : State->GuestKills);
			FRelaySettings::Get().RecordMatch(Won);
			bAwarded = true;
		}
	}
	else bAwarded = false;
}

void ARelayController::EndPlay(const EEndPlayReason::Type Reason)
{
	CloseMenu();
	Super::EndPlay(Reason);
}

void ARelayController::CloseMenu()
{
	if (Menu && GetWorld() && GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Menu.ToSharedRef());
	Menu.Reset(); AddressBox.Reset();
}

void ARelayController::Back()
{
	if (GetNetMode() != NM_Standalone || (GetWorld() && GetWorld()->URL.HasOption(TEXT("solo"))))
		{ Screen = 90; OpenMenu(); }
}

void ARelayController::OpenMenu()
{
	if (!GetWorld() || !GetWorld()->GetGameViewport()) return;
	CloseMenu();
	if (Screen == 0 && !Cast<ACameraActor>(GetViewTarget()))
	{
		if (auto* Overview = GetWorld()->SpawnActor<ACameraActor>(FVector(-3180, -1830, 1150), FRotator(-17, 24, 0)))
			SetViewTarget(Overview);
	}
	bShowMouseCursor = true;
	SetInputMode(FInputModeUIOnly());
	const FLinearColor Mint(.025f, 1, .78f), Ink(.006f, .018f, .037f), Ice(.65f, .84f, .95f);
	const auto Label = [](const TCHAR* Name, int Size, FLinearColor Tint)
	{
		return SNew(STextBlock).Text(FText::FromString(Name)).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ColorAndOpacity(Tint);
	};
	auto Button = [&](const TCHAR* Name, int Action, bool Accent = false)
	{
		return SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(14, 10))
			.ButtonColorAndOpacity(Accent ? Mint : Ice)
			.OnClicked_Lambda([this, Action]() { SelectMenu(Action); return FReply::Handled(); })[Label(Name, 13, FLinearColor::White)];
	};
	auto Row = [&](const FString& Name, int Down, int Up)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Name)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(Ice)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)[SNew(SButton).ContentPadding(FMargin(10, 6)).OnClicked_Lambda([this, Down]() { SelectMenu(Down); return FReply::Handled(); })[Label(TEXT("-"), 13, FLinearColor::White)]]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)[SNew(SButton).ContentPadding(FMargin(10, 6)).OnClicked_Lambda([this, Up]() { SelectMenu(Up); return FReply::Handled(); })[Label(TEXT("+"), 13, FLinearColor::White)]];
	};
	auto Cycle = [&](const FString& Name, int Action)
	{
		return SNew(SButton).HAlign(HAlign_Fill).ContentPadding(FMargin(12, 9))
			.ButtonColorAndOpacity(Ice)
			.OnClicked_Lambda([this, Action]() { SelectMenu(Action); return FReply::Handled(); })
			[SNew(STextBlock).Text(FText::FromString(Name)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(FLinearColor::White)];
	};

	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	if (Screen == 90)
    {
        Body->AddSlot().AutoHeight()[Label(TEXT("MATCH MENU"), 26, Mint)];
        Body->AddSlot().AutoHeight().Padding(0,12)[Label(GetNetMode()==NM_ListenServer ? TEXT("Leaving ends the match for everyone.") : TEXT("The match continues while this menu is open."), 12, Ice)];
        Body->AddSlot().AutoHeight()[Button(TEXT("RESUME"), 91, true)];
        Body->AddSlot().AutoHeight().Padding(0,8)[Button(TEXT("LEAVE MATCH"),92)];
    }
    else if (Screen == 0)
	{
		const FRelaySettings& Progress = FRelaySettings::Get();
		Body->AddSlot().AutoHeight()[Label(TEXT("RELAY    /    SUNBREAK"), 13, Mint)];
		Body->AddSlot().AutoHeight().Padding(0, 6)[Label(TEXT("CARBINE"), 36, FLinearColor::White)];
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[Label(TEXT("DUEL     /     5v5 SIEGE     /     ONLINE"), 12, Ice)];
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 18)[Label(*FString::Printf(TEXT("LEVEL %d     XP %d     MATCHES %d     WINS %d"), Progress.Level, Progress.XP, Progress.Matches, Progress.Wins), 12, Ice)];
		Body->AddSlot().AutoHeight()[Button(TEXT("SOLO DUEL"), 4, true)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Button(TEXT("SOLO SIEGE  5v5"), 23)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Button(TEXT("MULTIPLAYER"), 5)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Button(TEXT("SETTINGS"), 6)];
		Body->AddSlot().AutoHeight().Padding(0, 16, 0, 0)[Button(TEXT("QUIT"), 3)];
	}
	else if (Screen == 1)
	{
		Body->AddSlot().AutoHeight()[Label(TEXT("MULTIPLAYER"), 13, Mint)];
		Body->AddSlot().AutoHeight().Padding(0, 6, 0, 18)[Label(TEXT("LAN"), 32, FLinearColor::White)];
		Body->AddSlot().AutoHeight().Padding(0,5)[Button(TEXT("ONLINE ROOMS"), 80)];
        Body->AddSlot().AutoHeight()[Button(TEXT("HOST DUEL"), 1, true)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Button(TEXT("HOST SIEGE  5v5"), 24)];
		Body->AddSlot().AutoHeight().Padding(0, 22, 0, 8)[Label(TEXT("JOIN BY IP     /     UDP 7777"), 11, Ice)];
		Body->AddSlot().AutoHeight()[SAssignNew(AddressBox, SEditableTextBox).HintText(FText::FromString(TEXT("Host IPv4 address"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).Padding(9)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Button(TEXT("JOIN MATCH"), 2)];
		Body->AddSlot().AutoHeight()[SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Status); }).ColorAndOpacity(Mint).AutoWrapText(true)];
		Body->AddSlot().AutoHeight().Padding(0, 16, 0, 0)[Button(TEXT("BACK"), 7)];
	}
	else if (Screen == 80)
    {
        Body->AddSlot().AutoHeight()[Label(TEXT("ONLINE ROOMS v4"), 26, Mint)];
        Body->AddSlot().AutoHeight().Padding(0,10)[SAssignNew(AddressBox, SEditableTextBox).HintText(FText::FromString(TEXT("Shared code (8-16 letters or digits)"))).Padding(9)];
        Body->AddSlot().AutoHeight()[Button(TEXT("CREATE DUEL"),81)];
        Body->AddSlot().AutoHeight().Padding(0,8)[Button(TEXT("CREATE SIEGE"),82)];
        Body->AddSlot().AutoHeight()[Button(TEXT("JOIN ROOM"),83,true)];
        Body->AddSlot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){return FText::FromString(Status);}).ColorAndOpacity(Mint).AutoWrapText(true)];
        Body->AddSlot().AutoHeight()[Button(TEXT("BACK"),5)];
    }
    else if (Screen == 2)
	{
		Body->AddSlot().AutoHeight()[Label(TEXT("SETTINGS"), 13, Mint)];
		Body->AddSlot().AutoHeight().Padding(0, 6, 0, 18)[Label(TEXT("OPTIONS"), 32, FLinearColor::White)];
		Body->AddSlot().AutoHeight()[Button(TEXT("AUDIO"), 8, true)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Button(TEXT("GRAPHICS"), 9)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Button(TEXT("CONTROLS"), 10)];
		Body->AddSlot().AutoHeight().Padding(0, 16, 0, 0)[Button(TEXT("BACK"), 7)];
	}
	else if (Screen == 3)
	{
		const FRelaySettings& S = FRelaySettings::Get();
		Body->AddSlot().AutoHeight()[Label(TEXT("SETTINGS"), 13, Mint)];
		Body->AddSlot().AutoHeight().Padding(0, 6, 0, 18)[Label(TEXT("AUDIO"), 32, FLinearColor::White)];
		Body->AddSlot().AutoHeight().Padding(0, 4)[Row(FString::Printf(TEXT("MASTER VOLUME     %d%%"), FMath::RoundToInt(S.MasterVolume * 100.f)), 11, 12)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Cycle(S.bMuted ? TEXT("MUTE     ON") : TEXT("MUTE     OFF"), 13)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Label(TEXT("Volume applies to game audio."), 11, Ice)];
		Body->AddSlot().AutoHeight().Padding(0, 16, 0, 0)[Button(TEXT("BACK"), 6)];
	}
	else if (Screen == 4)
	{
		const FRelaySettings& S = FRelaySettings::Get();
		const FIntPoint Size = FRelaySettings::Resolution(S.ResIndex);
		Body->AddSlot().AutoHeight()[Label(TEXT("SETTINGS"), 13, Mint)];
		Body->AddSlot().AutoHeight().Padding(0, 6, 0, 18)[Label(TEXT("GRAPHICS"), 32, FLinearColor::White)];
		Body->AddSlot().AutoHeight().Padding(0, 4)[Cycle(FString::Printf(TEXT("RESOLUTION     %d x %d"), Size.X, Size.Y), 14)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Cycle(FString::Printf(TEXT("WINDOW     %s"), FRelaySettings::WindowLabel(S.WindowMode)), 15)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Cycle(FString::Printf(TEXT("QUALITY     %s"), FRelaySettings::QualityLabel(S.Quality)), 16)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Cycle(S.bVSync ? TEXT("VSYNC     ON") : TEXT("VSYNC     OFF"), 17)];
		Body->AddSlot().AutoHeight().Padding(0, 16, 0, 0)[Button(TEXT("BACK"), 6)];
	}
	else
	{
		const FRelaySettings& S = FRelaySettings::Get();
		Body->AddSlot().AutoHeight()[Label(TEXT("SETTINGS"), 13, Mint)];
		Body->AddSlot().AutoHeight().Padding(0, 6, 0, 18)[Label(TEXT("CONTROLS"), 32, FLinearColor::White)];
		Body->AddSlot().AutoHeight().Padding(0, 4)[Row(FString::Printf(TEXT("SENSITIVITY     %.2f"), S.Sensitivity), 18, 19)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Cycle(S.bInvertY ? TEXT("INVERT Y     ON") : TEXT("INVERT Y     OFF"), 20)];
		Body->AddSlot().AutoHeight().Padding(0, 8)[Row(FString::Printf(TEXT("FIELD OF VIEW     %d"), FMath::RoundToInt(S.FOV)), 21, 22)];
		Body->AddSlot().AutoHeight().Padding(0, 16, 0, 0)[Button(TEXT("BACK"), 6)];
	}

	Menu = SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(.004f, .012f, .025f, .65f))
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		[SNew(SBox).WidthOverride(468)
		[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink).Padding(30)
		[Body]]];
	GetWorld()->GetGameViewport()->AddViewportWidgetContent(Menu.ToSharedRef(), 50);
	UE_LOG(LogTemp, Display, TEXT("RELAY menu ready screen %d"), Screen);
#if !UE_BUILD_SHIPPING
	if (Screen == 0 && FParse::Param(FCommandLine::Get(), TEXT("DuelCheck")))
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const bool Host = FParse::Param(FCommandLine::Get(), TEXT("TestHost"));
			SelectMenu(5);
			FTimerHandle JoinHandle;
			GetWorldTimerManager().SetTimer(JoinHandle, FTimerDelegate::CreateWeakLambda(this, [this, Host]()
			{
				if (AddressBox) AddressBox->SetText(FText::FromString(TEXT("127.0.0.1")));
				UE_LOG(LogTemp, Display, TEXT("CHECK duel %s"), Host ? TEXT("host") : TEXT("join"));
				SelectMenu(Host ? 1 : 2);
			}), 0.12f, false);
		}), 1.f, false);
	}
#endif
}

void ARelayController::SelectMenu(int Action)
{
	FRelaySettings& S = FRelaySettings::Get();
	if (Action == 91 || Action == 92)
    {
        CloseMenu();
        bShowMouseCursor = false;
        SetInputMode(FInputModeGameOnly());
        if (Action == 92) UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true);
        return;
    }
    if (Action == 80) { Screen=80; Status.Reset(); QueueMenu(); return; }
    if (Action >= 81 && Action <= 83 && AddressBox.IsValid()) { OnlineRoom(Action, AddressBox->GetText().ToString().TrimStartAndEnd().ToUpper()); return; }
    if (Action == 1)
	{
		Status = TEXT("Starting host...");
		UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"), true, TEXT("listen?bUseIPSockets"));
		return;
	}
	if (Action == 2)
	{
		FString IP = AddressBox.IsValid() ? AddressBox->GetText().ToString().TrimStartAndEnd() : FString();
#if !UE_BUILD_SHIPPING
		if (IP.IsEmpty() && FParse::Param(FCommandLine::Get(), TEXT("DuelCheck")))
			IP = TEXT("127.0.0.1");
#endif
		TArray<FString> Fields;
		IP.ParseIntoArray(Fields, TEXT("."), false);
		bool Valid = Fields.Num() == 4;
		for (const FString& Field : Fields)
			Valid = Valid && Field.Len() >= 1 && Field.Len() <= 3 && !Field.StartsWith(TEXT("-"))
				&& Field.IsNumeric() && FCString::Atoi(*Field) <= 255 && FString::FromInt(FCString::Atoi(*Field)) == Field;
		if (!Valid) { Status = TEXT("Enter an IPv4 address like 192.168.1.15"); return; }
		Status = TEXT("Connecting... Check the IP if this times out.");
		ClientTravel(IP + TEXT(":7777"), TRAVEL_Absolute);
		return;
	}
	if (Action == 3) { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); return; }
	if (Action == 4) { UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"), true, TEXT("solo")); return; }
	if (Action == 5) { Screen = 1; Status.Reset(); QueueMenu(); return; }
	if (Action == 6) { Screen = 2; QueueMenu(); return; }
	if (Action == 7) { Screen = 0; Status.Reset(); QueueMenu(); return; }
	if (Action == 8) { Screen = 3; QueueMenu(); return; }
	if (Action == 9) { Screen = 4; QueueMenu(); return; }
	if (Action == 10) { Screen = 5; QueueMenu(); return; }
	if (Action == 23) { UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"), true, TEXT("solo?siege")); return; }
	if (Action == 24)
	{
		Status = TEXT("Starting siege host...");
		UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"), true, TEXT("listen?siege?bUseIPSockets"));
		return;
	}
	if (Action == 11) S.MasterVolume = FMath::Clamp(S.MasterVolume - .1f, 0.f, 1.f);
	if (Action == 12) S.MasterVolume = FMath::Clamp(S.MasterVolume + .1f, 0.f, 1.f);
	if (Action == 13) S.bMuted = !S.bMuted;
	if (Action == 14) S.ResIndex = (S.ResIndex + 1) % FRelaySettings::ResolutionCount();
	if (Action == 15) S.WindowMode = (S.WindowMode + 1) % 3;
	if (Action == 16) S.Quality = (S.Quality + 1) % 4;
	if (Action == 17) S.bVSync = !S.bVSync;
	if (Action == 18) S.Sensitivity = FMath::Clamp(S.Sensitivity - .1f, .2f, 2.5f);
	if (Action == 19) S.Sensitivity = FMath::Clamp(S.Sensitivity + .1f, .2f, 2.5f);
	if (Action == 20) S.bInvertY = !S.bInvertY;
	if (Action == 21) S.FOV = FMath::Clamp(S.FOV - 5.f, 70.f, 110.f);
	if (Action == 22) S.FOV = FMath::Clamp(S.FOV + 5.f, 70.f, 110.f);
	if (Action >= 11 && Action <= 22)
	{
		S.bDisplayChosen = true;
		S.Save();
		if (Action <= 13) S.ApplyAudio();
		else if (Action <= 17) S.ApplyGraphics();
		QueueMenu();
	}
}

void ARelayController::QueueMenu()
{
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, this, &ARelayController::OpenMenu, .05f, false);
}
