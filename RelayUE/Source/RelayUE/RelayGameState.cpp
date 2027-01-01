#include "RelayGameState.h"
#include "RelayRunner.h"
#include "RelayGameMode.h"
#include "RelaySettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"

ARelayState::ARelayState()
{
	SetNetUpdateFrequency(20);
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ColorMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Cube = Box.Object;
	Paint = ColorMat.Object;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Drum(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cap(TEXT("/Engine/BasicShapes/Cone.Cone"));
	Cylinder = Drum.Object;
	Cone = Cap.Object;
}

AActor* ARelayState::Block(FVector Pos, FVector Size, FLinearColor Color, bool bMobile)
{
	auto* A = GetWorld()->SpawnActor<AStaticMeshActor>(Pos, FRotator::ZeroRotator);
	auto* Mesh = A->GetStaticMeshComponent();
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(Cube);
	Mesh->SetWorldScale3D(Size / 100.);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	if (Paint)
	{
		auto* M = UMaterialInstanceDynamic::Create(Paint, A);
		M->SetVectorParameterValue(TEXT("Color"), Color);
		Mesh->SetMaterial(0, M);
	}
	if (!bMobile) Mesh->SetMobility(EComponentMobility::Static);
	return A;
}

UStaticMeshComponent* ARelayState::Detail(AActor* Parent, UStaticMesh* Shape, FVector Offset, FVector Size, FLinearColor Tint)
{
	auto* Part = NewObject<UStaticMeshComponent>(Parent);
	Parent->AddInstanceComponent(Part);
	Part->SetupAttachment(Parent->GetRootComponent());
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetStaticMesh(Shape);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetRelativeLocation(Offset / Parent->GetActorScale3D());
	Part->SetRelativeScale3D(Size / 100. / Parent->GetActorScale3D());
	if (Paint)
	{
		auto* Mat = UMaterialInstanceDynamic::Create(Paint, Parent);
		Mat->SetVectorParameterValue(TEXT("Color"), Tint);
		Part->SetMaterial(0, Mat);
	}
	Part->RegisterComponent();
	return Part;
}

void ARelayState::Arena()
{
	const FLinearColor Clay(.76f, .32f, .14f), Slate(.075f, .135f, .19f), Ivory(.95f, .76f, .48f);
	const FLinearColor Teal(.02f, .62f, .64f), Amber(1, .55f, .045f);
	Block({0, 0, -55}, {8400, 5300, 100}, Ivory);
	Block({0, 0, -6}, {8300, 680, 12}, Slate);
	FRandomStream Rocks(31415);
	for (int32 I = 0; I < 50; ++I)
	{
		const FVector Out = FRotator(0, I * 7.2, 0).Vector();
		const double Radius = Rocks.FRandRange(7200.f, 18300.f);
		const double Height = Rocks.FRandRange(1050.f, 4400.f);
		auto* Spire = Block(Out * Radius, {1850, 1850, Height * 1.42}, I % 2 ? Clay : Ivory, true);
		Spire->SetActorEnableCollision(false);
		Spire->SetActorRotation(FRotator(Rocks.FRandRange(-16.f, 16.f), I * 37., 0));
		Spire->GetRootComponent()->SetMobility(EComponentMobility::Static);
	}
	for (int32 S : {-1, 1})
	{
		Block({0, S * 2600., 270}, {8400, 100, 560}, Clay);
		Block({S * 4150., 0, 270}, {100, 5300, 560}, Clay);
		Block({0, S * 313., 1}, {8050, 9, 2}, Amber);
		for (int32 Side : {-1, 1})
		{
			for (const FVector P : {FVector(1020, 660, 330), FVector(1720, 1470, 480), FVector(490, 1530, 240), FVector(2230, 780, 310)})
			{
				const FVector At(P.X * S, P.Y * Side, P.Z * .5 - 5);
				Block(At, {450, 420, P.Z}, Clay);
				Block(At + FVector(0, 0, P.Z * .5), {464, 434, 26}, Slate);
				Block(At + FVector(0, 0, P.Z * .32), {455, 425, 15}, Ivory);
			}
			const double X = S * 2800., Y = Side * 555.;
			Block({X, Y, 410}, {130, 130, 830}, Slate);
			Block({X - 70 * S, Y, 430}, {12, 56, 620}, S > 0 ? Clay : Teal);
			AActor* Tower = Block({S * 4560., Side * 1130., 650}, {640, 640, 1400}, Ivory);
			Detail(Tower, Cylinder, {0, 0, 820}, {755, 755, 280}, Ivory);
			Detail(Tower, Cylinder, {0, 0, 960}, {825, 825, 45}, Amber);
			Detail(Tower, Cone, {0, 0, 1200}, {855, 855, 455}, Teal);
			Detail(Tower, Cylinder, {0, 0, 1450}, {22, 22, 240}, Amber);
			for (int32 J = 0; J < 12; ++J)
			{
				const FRotator Facing(0, J * 30, 0);
				auto* Window = Detail(Tower, Cube, Facing.Vector() * 375 + FVector(0, 0, 820), {14, 72, 171}, Slate);
				Window->SetRelativeRotation(Facing);
			}
		}
		Block({S * 2800., 0, 840}, {145, 1270, 95}, Slate);
		for (int32 J = -8; J <= 8; ++J)
		{
			Block({S * 4150., J * 316., 600}, {112, 174, 118}, Ivory);
			Block({J * 445., S * 2600., 600}, {175, 112, 118}, Ivory);
		}
		for (int32 J = -11; J <= 11; ++J)
			Block({J * 340., S * 275., 2}, {136, 8, 3}, Ivory);
	}

	for (int I = 0; I < 2; ++I)
	{
		const double Y = I ? 1880. : -1880.;
		auto* Kit = Block({0, Y, 74}, {88, 88, 88}, FLinearColor(.01f, .78f, .42f), true);
		Kit->SetActorEnableCollision(false);
		Kits[I] = Kit;
		for (int D : {-1, 1})
		{
			Detail(Kit, Cube, {D * 45., 0, 0}, {4, 58, 16}, FLinearColor::White);
			Detail(Kit, Cube, {D * 45., 0, 0}, {4, 16, 58}, FLinearColor::White);
			Detail(Kit, Cube, {0, D * 45., 0}, {58, 4, 16}, FLinearColor::White);
			Detail(Kit, Cube, {0, D * 45., 0}, {16, 4, 58}, FLinearColor::White);
		}
		Block({0, Y, 0}, {208, 208, 10}, Teal);
		Block({0, Y + (I ? 400 : -400), 170}, {345, 130, 350}, Clay);
		Block({I ? 2850. : -2850., 0, 110}, {135, 455, 230}, Slate);
	}

	PointMark = Block({0, 0, 8}, {1000, 1000, 8}, FLinearColor(1.f, .72f, .12f), true);
	PointMark->SetActorEnableCollision(false);
	PayloadMark = Block({0, 0, 70}, {140, 140, 140}, Amber, true);
	PayloadMark->SetActorEnableCollision(false);
	UpdateSiegeVisuals();
}

void ARelayState::BeginPlay()
{
	Super::BeginPlay();
	bSolo = GetWorld() && GetWorld()->URL.HasOption(TEXT("solo"));
	bSiege = GetWorld() && GetWorld()->URL.HasOption(TEXT("siege"));
	if (ARelayMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ARelayMode>() : nullptr)
	{
		bSolo = Mode->bSolo;
		bSiege = Mode->bSiege;
	}
	UE_LOG(LogTemp, Display, TEXT("RELAY state solo %d siege %d url %s"), int(bSolo), int(bSiege), GetWorld() ? *GetWorld()->URL.ToString() : TEXT("none"));
	FRelaySettings::Get().ApplyAudio();
	Arena();
	auto* Light = GetWorld()->SpawnActor<ADirectionalLight>();
	auto* Sun = CastChecked<UDirectionalLightComponent>(Light->GetLightComponent());
	Sun->SetMobility(EComponentMobility::Movable);
	Light->SetActorRotation(FRotator(-48, -38, 0));
	Sun->SetIntensity(4.f); Sun->SetForwardShadingPriority(1);
	Sun->SetLightColor(FLinearColor(1.f, .84f, .66f));
	auto* Haze = GetWorld()->SpawnActor<AExponentialHeightFog>()->GetComponent();
	Haze->SetFogDensity(.035f);
	Haze->SetStartDistance(2200.f);
	auto* Sky = NewObject<USkyAtmosphereComponent>(Light);
	Sky->SetMobility(EComponentMobility::Movable);
	Light->AddInstanceComponent(Sky); Sky->RegisterComponent();
	auto* Fill = GetWorld()->SpawnActor<ADirectionalLight>();
	Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Fill->SetActorRotation(FRotator(-24, 142, 0));
	Fill->GetLightComponent()->SetCastShadows(false);
	Fill->GetLightComponent()->SetIntensity(1.6f);
	Fill->GetLightComponent()->SetLightColor(FLinearColor(.49f, .73f, 1.f));
}

void ARelayState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARelayState, Phase);
	DOREPLIFETIME(ARelayState, Seconds);
	DOREPLIFETIME(ARelayState, HostKills);
	DOREPLIFETIME(ARelayState, GuestKills);
	DOREPLIFETIME(ARelayState, Packs);
	DOREPLIFETIME(ARelayState, bSolo);
	DOREPLIFETIME(ARelayState, bSiege);
	DOREPLIFETIME(ARelayState, Capture);
	DOREPLIFETIME(ARelayState, Payload);
	DOREPLIFETIME(ARelayState, bContested);
	DOREPLIFETIME(ARelayState, bAttackersWon);
}

void ARelayState::ResetMatch()
{
	Phase = 0;
	Seconds = bSiege ? Objective.Seconds : 300;
	HostKills = GuestKills = 0;
	Cool[0] = Cool[1] = 0;
	Packs = 3;
	Objective = {};
	Capture = Payload = 0;
	bContested = bAttackersWon = false;
	for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		if (It->GetController()) It->ResetFighter(true);
	ForceNetUpdate();
}

void ARelayState::EndMatch(bool bAttackers)
{
	Phase = 3;
	bAttackersWon = bAttackers;
	ForceNetUpdate();
	UE_LOG(LogTemp, Display, TEXT("RELAY result siege %d attackWin %d score %d - %d"), int(bSiege), int(bAttackersWon), HostKills, GuestKills);
}

void ARelayState::UpdateSiegeVisuals()
{
	const bool Show = bSiege;
	if (PointMark.IsValid()) PointMark->SetActorHiddenInGame(!Show);
	if (PayloadMark.IsValid())
	{
		PayloadMark->SetActorHiddenInGame(!Show);
		PayloadMark->SetActorLocation(FVector(Payload, 0, 70));
	}
}

void ARelayState::Gather(TArray<ARelayRunner*>& Out) const
{
	Out.Reset();
	for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		if (It->GetController()) Out.Add(*It);
}

bool ARelayState::SidesReady(const TArray<ARelayRunner*>& Fighters) const
{
	bool Team0 = false, Team1 = false;
	for (ARelayRunner* P : Fighters)
	{
		if (!P || !P->bHeroLocked || !P->bReady) return false;
		if (P->Team) Team1 = true;
		else Team0 = true;
	}
	return Team0 && Team1;
}

void ARelayState::TickPacks(float Dt, const TArray<ARelayRunner*>& Fighters)
{
	for (int I = 0; I < 2; ++I)
	{
		if (!Kits[I].IsValid()) continue;
		Cool[I] = FMath::Max(Cool[I] - Dt, 0.f);
		if (Cool[I] > 0) continue;
		Packs |= 1 << I;
		for (ARelayRunner* P : Fighters)
		{
			if (!P || P->Health >= P->MaxHealth || Kits[I]->GetDistanceTo(P) > 145) continue;
			P->Health = FMath::Min(P->MaxHealth, P->Health + 140.f * P->HealMul);
			P->PackFlash = 1.25f;
			Cool[I] = 18; Packs &= ~(1 << I);
			UE_LOG(LogTemp, Display, TEXT("RELAY kit %d health %.0f"), I, P->Health);
			break;
		}
	}
}

void ARelayState::TickDuel(float Dt, const TArray<ARelayRunner*>& Fighters)
{
	Seconds = FMath::Max(0.f, Seconds - Dt);
	if (Seconds <= 0) { EndMatch(HostKills > GuestKills); return; }
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("DuelCheck")) && Fighters.Num() >= 2)
	{
		if (Seconds > 299.9f)
		{
			Fighters[0]->SetActorLocation(FVector(-610, 0, 95));
			Fighters[1]->SetActorLocation(FVector(610, 0, 95));
		}
		if (Seconds < 292 && Seconds > 291.85f && Packs == 3)
			for (int I = 0; I < 2; ++I)
			{
				Fighters[I]->Health = 200;
				Fighters[I]->SetActorLocation(FVector(0, I ? 1880 : -1880, 110));
			}
	}
#endif
	TickPacks(Dt, Fighters);
}

void ARelayState::TickSiege(float Dt, const TArray<ARelayRunner*>& Fighters)
{
	bool Attack = false, Defend = false;
	const FVector Point = FVector(Capture >= 100.f ? Payload : 0.f, 0.f, 110.f);
	for (ARelayRunner* P : Fighters)
	{
		if (!P || P->Health <= 0.f) continue;
		if (FVector::Dist2D(P->GetActorLocation(), Point) > FRelayObjective::RadiusCm) continue;
		if (P->Team) Defend = true;
		else Attack = true;
	}
	Objective.Advance(Dt, Attack, Defend);
	Capture = Objective.Capture;
	Payload = Objective.Distance;
	bContested = Objective.bContested;
	Seconds = Objective.Seconds;
	UpdateSiegeVisuals();
	if (Objective.Won()) { EndMatch(true); return; }
	if (Objective.Finished()) { EndMatch(false); return; }
	TickPacks(Dt, Fighters);
}

void ARelayState::Tick(float Dt)
{
	Super::Tick(Dt);
	for (int I = 0; I < 2; ++I)
		if (Kits[I].IsValid()) Kits[I]->SetActorHiddenInGame(!(Packs & (1 << I)));
	UpdateSiegeVisuals();
	if (!HasAuthority() || Phase == 3) return;
	if (GetNetMode() == NM_Standalone && !bSolo) return;

	TArray<ARelayRunner*> Fighters;
	Gather(Fighters);
	if (!SidesReady(Fighters) && Phase == 0)
	{
		Seconds = bSiege ? 180.f : 300.f;
		return;
	}
	bool Team0 = false, Team1 = false;
	for (ARelayRunner* P : Fighters)
	{
		if (P->Team) Team1 = true;
		else Team0 = true;
	}
	if (!Team0 || !Team1)
	{
		if (Phase != 0) ResetMatch();
		return;
	}

	if (Phase == 0)
	{
		if (SidesReady(Fighters))
		{
			Phase = 1;
			Seconds = 3;
			UE_LOG(LogTemp, Display, TEXT("RELAY teams locked"));
		}
		return;
	}

	if (Phase == 1)
	{
		Seconds = FMath::Max(0.f, Seconds - Dt);
		if (Seconds <= 0)
		{
			Seconds = bSiege ? 180.f : 300.f;
			Phase = 2;
			Objective = {};
			if (bSiege) Objective.Seconds = 180.f;
			UE_LOG(LogTemp, Display, TEXT("RELAY live"));
		}
		return;
	}

	if (bSiege) TickSiege(Dt, Fighters);
	else TickDuel(Dt, Fighters);
}
