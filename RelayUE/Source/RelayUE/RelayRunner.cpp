#include "RelayRunner.h"
#include "RelayCatalog.h"
#include "RelayCombat.h"
#include "RelayGameState.h"
#include "RelayGameMode.h"
#include "RelayController.h"
#include "RelaySettings.h"
#include "GameFramework/PlayerState.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"
#include "Misc/CommandLine.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"

ARelayRunner::ARelayRunner()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetNetUpdateFrequency(60);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	View = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPerson"));
	View->SetupAttachment(GetRootComponent());
	View->SetRelativeLocation(FVector(0, 0, 64));
	View->bUsePawnControlRotation = true;
	View->SetFieldOfView(103);
	Rifle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Carbine"));
	Rifle->SetupAttachment(View);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Rifle->SetRelativeLocation(FVector(43, 17, -15));
	Rifle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Rifle->SetCastShadow(false);
	const auto Panel = [&](FName Name, FVector At, FVector Size)
	{
		auto* GunPart = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		GunPart->SetupAttachment(Rifle);
		GunPart->SetStaticMesh(Box.Object);
		GunPart->SetMaterial(0, Paint.Object);
		GunPart->SetRelativeLocation(At);
		GunPart->SetRelativeScale3D(Size / 100.);
		GunPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GunPart->SetCastShadow(false);
		GunPart->SetOnlyOwnerSee(true);
	};
	Panel(TEXT("Receiver"), {0, 0, 0}, {42, 8, 9});
	Panel(TEXT("Shell"), {4, 0, 2}, {29, 9, 6});
	Panel(TEXT("Cap"), {-14, 0, 0}, {2, 9, 10});
	Panel(TEXT("Rail"), {1, 0, 5}, {33, 4, 1});
	Panel(TEXT("Stripe"), {6, -4.6, 2}, {19, .3, 1});
	Panel(TEXT("Barrel"), {25, 0, 0}, {14, 4, 4});
	Panel(TEXT("Muzzle"), {31, 0, 0}, {6, 6, 6});
	Panel(TEXT("SightL"), {-4, -2.9, 7.6}, {2, .5, 5});
	Panel(TEXT("SightR"), {-4, 2.9, 7.6}, {2, .5, 5});
	Panel(TEXT("SightTop"), {-4, 0, 10.1}, {2, 6.3, .5});
	Panel(TEXT("Cell"), {-6, 0, -6}, {7, 5, 9});
	const auto Armor = [&](FName Name, FVector At, FVector Size, bool Critical = false)
	{
		auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(GetRootComponent());
		Part->SetStaticMesh(Box.Object);
		Part->SetMaterial(0, Paint.Object);
		Part->SetOwnerNoSee(true);
		Part->SetRelativeLocation(At);
		Part->SetRelativeScale3D(Size / 100.);
		Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Part->SetCollisionResponseToAllChannels(ECR_Ignore);
		Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Part->SetGenerateOverlapEvents(false);
		Part->ComponentTags.Add(TEXT("Armor"));
		if (Critical) Part->ComponentTags.Add(TEXT("Critical"));
	};
	Armor("Torso", {0, 0, 6}, {49, 60, 78});
	Armor("Helmet", {0, 0, 66}, {40, 40, 42}, true);
	Armor("Visor", {20, 0, 67}, {3, 38, 10}, true);
	Armor("BootL", {0, -15, -60}, {36, 23, 54});
	Armor("BootR", {0, 15, -60}, {36, 23, 54});
	Armor("PauldronL", {0, -35, 24}, {45, 15, 34});
	Armor("PauldronR", {0, 35, 24}, {45, 15, 34});
	Armor("EnemyRifle", {41, 25, 24}, {52, 11, 13});
	auto* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 850;
	Move->MaxAcceleration = 9000;
	Move->BrakingDecelerationWalking = 6200;
	Move->AirControl = .68f;
	Move->JumpZVelocity = 690;
	Move->GravityScale = 1.65f;
}

const FRelayHeroDef& ARelayRunner::Def() const
{
	return FRelayCatalog::Hero(HeroId);
}

int32 ARelayRunner::MagSize() const
{
	return Def().Weapon.Magazine + MagBonus;
}

FVector ARelayRunner::SpawnPoint() const
{
	bool bSiege = false;
	if (UWorld* World = GetWorld())
	{
		if (ARelayMode* Mode = World->GetAuthGameMode<ARelayMode>()) bSiege = Mode->bSiege;
		else if (ARelayState* State = World->GetGameState<ARelayState>()) bSiege = State->bSiege;
		else bSiege = World->URL.HasOption(TEXT("siege"));
	}
	const float Y = bSiege ? (float(Slot) - 2.f) * 220.f : 0.f;
	return FVector(Team ? 3450.f : -3450.f, Y, 112.f);
}

void ARelayRunner::ApplyLoadout()
{
	const FRelayTalentDef& Talent = FRelayCatalog::Talent(TalentId);
	DamageMul = Talent.DamageMul;
	CooldownMul = Talent.CooldownMul;
	SpeedMul = 1.f;
	HealMul = 1.f;
	MagBonus = 0;
	bReveal = false;
	bAntiHealShots = false;
	for (int32 I = 0; I < FRelayCatalog::CardCount(); ++I)
	{
		if ((CardMask & (1 << I)) == 0) continue;
		const FRelayCardDef& Card = FRelayCatalog::Card(I);
		SpeedMul *= Card.SpeedMul;
		HealMul *= Card.HealMul;
		MagBonus += Card.MagBonus;
	}
	float HealthBonus = 0.f;
	for (int32 I = 0; I < FRelayCatalog::ItemCount(); ++I)
	{
		if ((ItemMask & (1 << I)) == 0) continue;
		const FRelayItemDef& Item = FRelayCatalog::Item(I);
		HealthBonus += Item.HealthBonus;
		DamageMul *= Item.DamageMul;
		SpeedMul *= Item.SpeedMul;
		bAntiHealShots = bAntiHealShots || Item.bAntiHeal;
		bReveal = bReveal || Item.bReveal;
	}
	MaxHealth = Def().Health * Talent.HealthMul + HealthBonus;
	RefreshMoveSpeed();
}

void ARelayRunner::ApplyHero()
{
	const FRelayHeroDef& H = Def();
	ApplyLoadout();
	for (USceneComponent* Part : Rifle->GetAttachChildren())
	{
		auto* GunPart = Cast<UStaticMeshComponent>(Part);
		if (!GunPart) continue;
		auto* Mat = GunPart->CreateDynamicMaterialInstance(0);
		FLinearColor Tint(.026f, .045f, .075f);
		if (Part->GetFName() == TEXT("Shell")) Tint = H.Tint;
		if (Part->GetFName() == TEXT("Cap") || Part->GetFName() == TEXT("Stripe")) Tint = FLinearColor(.01f, .95f, .89f);
		if (Mat) Mat->SetVectorParameterValue(TEXT("Color"), Tint);
	}
	for (auto* Part : GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("Armor")))
	{
		auto* Piece = CastChecked<UStaticMeshComponent>(Part);
		const bool Dark = Piece->GetName().StartsWith("Boot") || Piece->GetFName() == "Helmet" || Piece->GetFName() == "EnemyRifle";
		if (Piece->GetFName() == "EnemyRifle") Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (auto* Mat = Piece->CreateDynamicMaterialInstance(0))
			Mat->SetVectorParameterValue("Color", Piece->GetFName() == "Visor" ? FLinearColor(1, .66f, .04f) : Dark ? FLinearColor(.06f, .09f, .15f) : H.Tint);
	}
}

void ARelayRunner::OnRep_Hero()
{
	ApplyHero();
}

void ARelayRunner::RefreshMoveSpeed()
{
	float Speed = Def().Speed * SpeedMul;
	if (SlowTime > 0.f) Speed *= .55f;
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void ARelayRunner::BeginPlay()
{
	Super::BeginPlay();
	ApplyHero();
	UE_LOG(LogTemp, Display, TEXT("%s spawned at %s"), Def().Name, *GetActorLocation().ToString());
}

void ARelayRunner::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAxis("Forward", this, &ARelayRunner::Forward);
	Input->BindAxis("Right", this, &ARelayRunner::Right);
	Input->BindAxis("Yaw", this, &ARelayRunner::LookX);
	Input->BindAxis("Pitch", this, &ARelayRunner::LookY);
	Input->BindAction<ACharacter>("Jump", IE_Pressed, this, &ACharacter::Jump);
	Input->BindAction<ACharacter>("Jump", IE_Released, this, &ACharacter::StopJumping);
	Input->BindAction("Fire", IE_Pressed, this, &ARelayRunner::Press);
	Input->BindAction("Fire", IE_Released, this, &ARelayRunner::Release);
	Input->BindAction("Aim", IE_Pressed, this, &ARelayRunner::StartAim);
	Input->BindAction("Aim", IE_Released, this, &ARelayRunner::StopAim);
	Input->BindAction("Dash", IE_Pressed, this, &ARelayRunner::Mobility);
	Input->BindAction("Reload", IE_Pressed, this, &ARelayRunner::Reload);
	Input->BindAction("Pulse", IE_Pressed, this, &ARelayRunner::Skill);
	Input->BindAction("Ultimate", IE_Pressed, this, &ARelayRunner::Ultimate);
	Input->BindKey(EKeys::Escape, IE_Pressed, this, &ARelayRunner::Leave);
	Input->BindAction("ResetRound", IE_Pressed, this, &ARelayRunner::RestartRound);
	Input->BindAction("LockHero", IE_Pressed, this, &ARelayRunner::LockHero);
	Input->BindAction("Hero1", IE_Pressed, this, &ARelayRunner::Hero1);
	Input->BindAction("Hero2", IE_Pressed, this, &ARelayRunner::Hero2);
	Input->BindAction("Hero3", IE_Pressed, this, &ARelayRunner::Hero3);
	Input->BindAction("Hero4", IE_Pressed, this, &ARelayRunner::Hero4);
	Input->BindAction("Hero5", IE_Pressed, this, &ARelayRunner::Hero5);
	Input->BindAction("Hero6", IE_Pressed, this, &ARelayRunner::Hero6);
	Input->BindAction("Hero7", IE_Pressed, this, &ARelayRunner::Hero7);
	Input->BindAction("Hero8", IE_Pressed, this, &ARelayRunner::Hero8);
	Input->BindAction("Shop", IE_Pressed, this, &ARelayRunner::ToggleShop);
	Input->BindAction("Scoreboard", IE_Pressed, this, &ARelayRunner::ShowScore);
	Input->BindAction("Scoreboard", IE_Released, this, &ARelayRunner::HideScore);
}

void ARelayRunner::ToggleShop()
{
	if (InPlay()) bShopOpen = !bShopOpen;
}

void ARelayRunner::PickHero(int32 Id)
{
	if (!bHeroLocked) ServerSelectHero(uint8(Id), false);
}

void ARelayRunner::Forward(float V) { if (InPlay()) AddMovementInput(GetActorForwardVector(), V); }
void ARelayRunner::Right(float V) { if (InPlay()) AddMovementInput(GetActorRightVector(), V); }
void ARelayRunner::LookX(float V) { AddControllerYawInput(.38f * FRelaySettings::Get().Sensitivity * V * (1 - .4f * AimBlend)); }
void ARelayRunner::LookY(float V) { AddControllerPitchInput(.38f * FRelaySettings::Get().Sensitivity * (FRelaySettings::Get().bInvertY ? -1.f : 1.f) * V * (1 - .4f * AimBlend)); }

void ARelayRunner::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARelayRunner, HeroId);
	DOREPLIFETIME(ARelayRunner, bHeroLocked);
	DOREPLIFETIME(ARelayRunner, Team);
	DOREPLIFETIME(ARelayRunner, Slot);
	DOREPLIFETIME(ARelayRunner, TalentId);
	DOREPLIFETIME(ARelayRunner, CardMask);
	DOREPLIFETIME(ARelayRunner, ItemMask);
	DOREPLIFETIME(ARelayRunner, Ammo);
	DOREPLIFETIME(ARelayRunner, Kills);
	DOREPLIFETIME(ARelayRunner, Deaths);
	DOREPLIFETIME(ARelayRunner, Credits);
	DOREPLIFETIME(ARelayRunner, DamageMul);
	DOREPLIFETIME(ARelayRunner, SpeedMul);
	DOREPLIFETIME(ARelayRunner, CooldownMul);
	DOREPLIFETIME(ARelayRunner, HealMul);
	DOREPLIFETIME(ARelayRunner, MagBonus);
	DOREPLIFETIME(ARelayRunner, AntiHealTime);
	DOREPLIFETIME(ARelayRunner, bReveal);
	DOREPLIFETIME(ARelayRunner, bAntiHealShots);
	DOREPLIFETIME(ARelayRunner, Health);
	DOREPLIFETIME(ARelayRunner, MaxHealth);
	DOREPLIFETIME(ARelayRunner, MobilityCD);
	DOREPLIFETIME(ARelayRunner, SkillCD);
	DOREPLIFETIME(ARelayRunner, ReloadTime);
	DOREPLIFETIME(ARelayRunner, UltCharge);
	DOREPLIFETIME(ARelayRunner, Barrier);
	DOREPLIFETIME(ARelayRunner, BarrierTime);
	DOREPLIFETIME(ARelayRunner, SlowTime);
	DOREPLIFETIME(ARelayRunner, OverdriveTime);
	DOREPLIFETIME(ARelayRunner, bGuest);
	DOREPLIFETIME(ARelayRunner, bBot);
	DOREPLIFETIME(ARelayRunner, bRegenerating);
	DOREPLIFETIME(ARelayRunner, PackFlash);
	DOREPLIFETIME(ARelayRunner, Protection);
}

void ARelayRunner::Leave() { if (auto* PC = Cast<ARelayController>(GetController())) PC->Back(); }
void ARelayRunner::RestartRound() { ServerAction(5); }
bool ARelayRunner::InPlay() const
{
	auto* State = GetWorld()->GetGameState<ARelayState>();
	return State && State->Phase == 2;
}

void ARelayRunner::SetSide(bool Guest)
{
	SetTeam(Guest ? 1 : 0, 0);
}

void ARelayRunner::SetTeam(uint8 InTeam, uint8 InSlot)
{
	Team = InTeam;
	Slot = InSlot;
	bGuest = InTeam != 0;
	ResetFighter(true);
	UE_LOG(LogTemp, Display, TEXT("RELAY team %d slot %d at %s"), Team, Slot, *GetActorLocation().ToString());
}

void ARelayRunner::ResetFighter(bool NewMatch)
{
	const FRotator Face(0, Team ? 180 : 0, 0);
	SetActorLocationAndRotation(SpawnPoint(), Face, false, nullptr, ETeleportType::TeleportPhysics);
	if (auto* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetControlRotation(Face);
		PC->ClientSetRotation(Face, true);
	}
	GetCharacterMovement()->StopMovementImmediately();
	if (NewMatch)
	{
		Kills = 0;
		Deaths = 0;
		Credits = 400;
		UltCharge = 0;
		ItemMask = 0;
	}
	History.Reset();
	LastShotId = 0;
	ClientShotDelay = 0.f;
	ApplyHero();
	bTrigger = bRegenerating = false;
	bShopOpen = false;
	Health = MaxHealth;
	Ammo = MagSize();
	ShotDelay = ReloadTime = MobilityCD = SkillCD = PackFlash = 0;
	Barrier = BarrierTime = SlowTime = OverdriveTime = 0;
	Protection = NewMatch ? 0 : 2;
	LastCombat = GetWorld()->GetTimeSeconds();
	ForceNetUpdate();
}

void ARelayRunner::ServerSelectHero_Implementation(uint8 Id, bool bLock)
{
	auto* State = GetWorld()->GetGameState<ARelayState>();
	if (!State || State->Phase > 2 || bHeroLocked) return;
	HeroId = uint8(FRelayCatalog::ClampId(Id));
	ApplyHero();
	Health = MaxHealth;
	Ammo = MagSize();
	if (bLock) bHeroLocked = true;
	ForceNetUpdate();
	UE_LOG(LogTemp, Display, TEXT("RELAY hero %s lock %d"), Def().Name, int(bHeroLocked));
}

void ARelayRunner::ServerSelectTalent_Implementation(uint8 Id)
{
	auto* State = GetWorld()->GetGameState<ARelayState>();
	if (!State || State->Phase > 2 || bHeroLocked) return;
	TalentId = uint8(FMath::Clamp(int32(Id), 0, FRelayCatalog::TalentCount() - 1));
	ApplyLoadout();
	Health = MaxHealth;
	ForceNetUpdate();
}

void ARelayRunner::ServerToggleCard_Implementation(uint8 Id)
{
	auto* State = GetWorld()->GetGameState<ARelayState>();
	if (!State || State->Phase > 2 || bHeroLocked || Id >= FRelayCatalog::CardCount()) return;
	CardMask ^= uint8(1 << Id);
	ApplyLoadout();
	Health = MaxHealth;
	Ammo = MagSize();
	ForceNetUpdate();
}

void ARelayRunner::BuyItem(uint8 Id)
{
	if (!InPlay() || Id >= FRelayCatalog::ItemCount()) return;
	if (ItemMask & (1 << Id)) return;
	const FRelayItemDef& Item = FRelayCatalog::Item(Id);
	if (Credits < Item.Cost) return;
	Credits -= Item.Cost;
	ItemMask |= uint8(1 << Id);
	const float Ratio = MaxHealth > 0.f ? Health / MaxHealth : 1.f;
	ApplyLoadout();
	Health = FMath::Min(MaxHealth, MaxHealth * Ratio + Item.HealthBonus);
	Ammo = FMath::Min(Ammo, MagSize());
	ForceNetUpdate();
}

void ARelayRunner::ServerBuyItem_Implementation(uint8 Id)
{
	BuyItem(Id);
}

void ARelayRunner::ServerAction_Implementation(uint8 Action)
{
	auto* State = GetWorld()->GetGameState<ARelayState>();
	if (!State) return;
	if (Action == 6) { bReady = true; return; }
	if (Action == 0) { bTrigger = false; return; }
	if (Action == 5 && State->Phase == 3 && Team == 0) { State->ResetMatch(); return; }
	if (!InPlay() || !bHeroLocked) return;
	if (Action == 1) bTrigger = true;
	if (Action == 2) UseMobility();
	if (Action == 3) UseSkill();
	if (Action == 4 && Ammo < MagSize() && ReloadTime <= 0) ReloadTime = Def().Weapon.Reload;
	if (Action == 7) UseUltimate();
}

void ARelayRunner::ActivateAbility(const FRelayAbilityDef& Ability, float& Cooldown)
{
	if (Cooldown > 0.f) return;
	Cooldown = Ability.Cooldown * CooldownMul;
	Protection = 0;
	const FVector Here = GetActorLocation();

	switch (Ability.Kind)
	{
	case ERelayAbilityKind::Dash:
	{
		FVector Dir = GetVelocity().GetSafeNormal2D();
		if (Dir.IsNearlyZero()) Dir = GetActorForwardVector();
		AddActorWorldOffset(Dir * Ability.Power, true);
		break;
	}
	case ERelayAbilityKind::Teleport:
	{
		FVector Dest = Here + GetBaseAimRotation().Vector().GetSafeNormal2D() * Ability.Power;
		Dest.Z = Here.Z;
		FHitResult Hit;
		GetWorld()->SweepSingleByChannel(Hit, Here, Dest, FQuat::Identity, ECC_WorldStatic, GetCapsuleComponent()->GetCollisionShape(), FCollisionQueryParams(NAME_None, false, this));
		SetActorLocation(Hit.bBlockingHit ? Hit.Location : Dest, false, nullptr, ETeleportType::TeleportPhysics);
		break;
	}
	case ERelayAbilityKind::PulseDamage:
		Effects(Here, true);
		for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		{
			if (*It == this || GetDistanceTo(*It) > Ability.Radius) continue;
			FHitResult Result;
			GetWorld()->LineTraceSingleByChannel(Result, Here, It->GetActorLocation(), ECC_Visibility, FCollisionQueryParams(NAME_None, false, this));
			if (Result.GetActor() == *It) RelayCombat::Damage(this, *It, Ability.Power, false);
		}
		break;
	case ERelayAbilityKind::PulseHeal:
	case ERelayAbilityKind::NovaHeal:
		Effects(Here, true);
		RelayCombat::Heal(this, this, Ability.Power);
		for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		{
			if (*It == this || GetDistanceTo(*It) > Ability.Radius) continue;
			if (RelayCombat::SameTeam(this, *It)) RelayCombat::Heal(this, *It, Ability.Power);
		}
		break;
	case ERelayAbilityKind::Barrier:
	case ERelayAbilityKind::Bastion:
		Barrier = Ability.Power;
		BarrierTime = Ability.Duration;
		break;
	case ERelayAbilityKind::SlowPulse:
		Effects(Here, true);
		for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		{
			if (*It == this || GetDistanceTo(*It) > Ability.Radius || RelayCombat::SameTeam(this, *It)) continue;
			It->SlowTime = FMath::Max(It->SlowTime, Ability.Duration);
		}
		break;
	case ERelayAbilityKind::Overdrive:
		OverdriveTime = Ability.Duration;
		break;
	case ERelayAbilityKind::Railshot:
	{
		FHitResult Result;
		bool Critical = false;
		const FVector Dir = GetBaseAimRotation().Vector();
		float Ping = 0.f;
		if (APlayerState* PS = GetPlayerState()) Ping = FMath::Clamp(PS->ExactPing * 0.001f, 0.f, 0.25f);
		if (TraceShot(Dir, GetWorld()->GetTimeSeconds() - Ping, Result, Critical))
		{
			RelayCombat::Damage(this, Cast<ARelayRunner>(Result.GetActor()), Critical ? Ability.Power * 1.5f : Ability.Power, Critical);
			Effects(Result.ImpactPoint, false);
		}
		else Effects(Here + Dir * 12000.f, false);
		break;
	}
	case ERelayAbilityKind::BlinkStrike:
	{
		ARelayRunner* Best = nullptr;
		float BestDist = Ability.Radius;
		for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		{
			if (*It == this || RelayCombat::SameTeam(this, *It) || It->Health <= 0.f) continue;
			const float Dist = GetDistanceTo(*It);
			if (Dist < BestDist) { Best = *It; BestDist = Dist; }
		}
		if (Best)
		{
			FVector Dest = Best->GetActorLocation() - (Best->GetActorLocation() - Here).GetSafeNormal2D() * 180.f;
			Dest.Z = Here.Z;
			SetActorLocation(Dest, true, nullptr, ETeleportType::TeleportPhysics);
			RelayCombat::Damage(this, Best, Ability.Power, false);
		}
		break;
	}
	}
	ForceNetUpdate();
}

void ARelayRunner::UseMobility() { ActivateAbility(Def().Mobility, MobilityCD); }
void ARelayRunner::UseSkill() { ActivateAbility(Def().Skill, SkillCD); }

void ARelayRunner::UseUltimate()
{
	if (UltCharge < 100.f) return;
	UltCharge = 0.f;
	float Dummy = 0.f;
	ActivateAbility(Def().Ultimate, Dummy);
}

float ARelayRunner::ServerNow() const
{
	if (const AGameStateBase* State = GetWorld() ? GetWorld()->GetGameState() : nullptr)
		return State->GetServerWorldTimeSeconds();
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

void ARelayRunner::RecordPose()
{
	FRelayPose Pose;
	Pose.Time = GetWorld()->GetTimeSeconds();
	Pose.Loc = GetActorLocation();
	Pose.Rot = GetActorRotation();
	History.Add(Pose);
	while (History.Num() > 2 && Pose.Time - History[0].Time > 1.f)
		History.RemoveAt(0);
}

bool ARelayRunner::SamplePose(float Time, FVector& OutLoc, FRotator& OutRot) const
{
	if (History.Num() == 0)
	{
		OutLoc = GetActorLocation();
		OutRot = GetActorRotation();
		return false;
	}
	if (Time <= History[0].Time)
	{
		OutLoc = History[0].Loc;
		OutRot = History[0].Rot;
		return true;
	}
	if (Time >= History.Last().Time)
	{
		OutLoc = History.Last().Loc;
		OutRot = History.Last().Rot;
		return true;
	}
	for (int32 I = 1; I < History.Num(); ++I)
	{
		if (History[I].Time < Time) continue;
		const FRelayPose& A = History[I - 1];
		const FRelayPose& B = History[I];
		const float Span = FMath::Max(0.0001f, B.Time - A.Time);
		const float Alpha = FMath::Clamp((Time - A.Time) / Span, 0.f, 1.f);
		OutLoc = FMath::Lerp(A.Loc, B.Loc, Alpha);
		OutRot = FMath::Lerp(A.Rot, B.Rot, Alpha);
		return true;
	}
	OutLoc = History.Last().Loc;
	OutRot = History.Last().Rot;
	return true;
}

static bool RayObb(const FVector& Start, const FVector& Dir, float Range, const FVector& Center, const FQuat& Rot, const FVector& Extent, float& OutT)
{
	const FVector LocalStart = Rot.UnrotateVector(Start - Center);
	const FVector LocalDir = Rot.UnrotateVector(Dir);
	float TMin = 0.f;
	float TMax = Range;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		const float S = LocalStart[Axis];
		const float D = LocalDir[Axis];
		const float E = Extent[Axis];
		if (FMath::Abs(D) < KINDA_SMALL_NUMBER)
		{
			if (S < -E || S > E) return false;
			continue;
		}
		float T1 = (-E - S) / D;
		float T2 = (E - S) / D;
		if (T1 > T2) Swap(T1, T2);
		TMin = FMath::Max(TMin, T1);
		TMax = FMath::Min(TMax, T2);
		if (TMin > TMax) return false;
	}
	OutT = TMin;
	return true;
}

bool ARelayRunner::TraceShot(const FVector& Dir, float ShotTime, FHitResult& Result, bool& bCritical)
{
	bCritical = false;
	FVector Origin = GetActorLocation();
	FRotator PoseRot = GetActorRotation();
	SamplePose(ShotTime, Origin, PoseRot);
	const FVector Start = Origin + FVector(0, 0, 64);
	const FVector Unit = Dir.GetSafeNormal();
	const float Range = Def().Weapon.Range;
	const FVector End = Start + Unit * Range;

	FCollisionQueryParams Params(NAME_None, false, this);
	for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		Params.AddIgnoredActor(*It);

	const bool bWorldHit = GetWorld()->LineTraceSingleByChannel(Result, Start, End, ECC_Visibility, Params);
	float BestT = bWorldHit ? Result.Distance : Range;
	ARelayRunner* BestVictim = nullptr;
	bool bBestCrit = false;
	FVector BestPoint = bWorldHit ? Result.ImpactPoint : End;

	struct FRelayHitBox { FVector Offset; FVector Extent; bool bHead; };
	static const FRelayHitBox Boxes[] = {
		{ FVector(0, 0, 6), FVector(24.5f, 30.f, 39.f), false },
		{ FVector(0, 0, 66), FVector(20.f, 20.f, 21.f), true },
		{ FVector(20, 0, 67), FVector(1.5f, 19.f, 5.f), true },
		{ FVector(0, -15, -60), FVector(18.f, 11.5f, 27.f), false },
		{ FVector(0, 15, -60), FVector(18.f, 11.5f, 27.f), false },
		{ FVector(0, -35, 24), FVector(22.5f, 7.5f, 17.f), false },
		{ FVector(0, 35, 24), FVector(22.5f, 7.5f, 17.f), false },
	};

	for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
	{
		ARelayRunner* Other = *It;
		if (Other == this || Other->Health <= 0.f) continue;
		FVector Loc;
		FRotator Rot;
		Other->SamplePose(ShotTime, Loc, Rot);
		const FQuat Quat = Rot.Quaternion();
		for (const FRelayHitBox& Box : Boxes)
		{
			float T = 0.f;
			const FVector Center = Loc + Quat.RotateVector(Box.Offset);
			if (!RayObb(Start, Unit, BestT, Center, Quat, Box.Extent, T)) continue;
			if (T >= BestT) continue;
			BestT = T;
			BestVictim = Other;
			bBestCrit = Box.bHead;
			BestPoint = Start + Unit * T;
		}
	}

	if (BestVictim)
	{
		Result = FHitResult(BestVictim, nullptr, BestPoint, -Unit);
		Result.Distance = BestT;
		Result.bBlockingHit = true;
		bCritical = bBestCrit;
		return true;
	}
	return bWorldHit;
}

void ARelayRunner::Effects_Implementation(FVector End, bool IsPulse)
{
	if (IsPulse) DrawDebugSphere(GetWorld(), End, 950, 24, FColor::Cyan, false, .22f, 0, 3);
	else
	{
		Kick = .09f;
		const FVector Start = IsLocallyControlled() ? Rifle->GetComponentLocation() + View->GetForwardVector() * 25 : GetActorLocation() + GetActorForwardVector() * 65 + FVector(0, 0, 24);
		DrawDebugLine(GetWorld(), Start, End, FColor::Orange, false, .045f, 0, 1.5f);
	}
}

void ARelayRunner::ConfirmHit_Implementation(ARelayRunner* Victim, float Amount, bool Critical, float Left)
{
	Confirm = .19f; Feedback = .62f; bHead = Critical; LastDamage = Amount;
	TargetHP = Left; LastTarget = Victim;
	if (Left <= 0) { KillTime = 1.25f; bKillHead = Critical; }
}

void ARelayRunner::TookHit_Implementation(FVector Source, bool Died)
{
	Incoming = (Source - GetActorLocation()).GetSafeNormal2D();
	Hurt = .48f;
	if (Died)
	{
		RespawnTime = 1.6f;
		Hurt = Confirm = Feedback = KillTime = 0;
		StopAim();
	}
}

void ARelayRunner::FireShot(const FRotator& AimRot, float ShotTime)
{
	const FRelayWeaponDef& W = Def().Weapon;
	if (!Ammo) { ReloadTime = W.Reload; return; }
	--Ammo;
	ShotDelay += W.Interval * (OverdriveTime > 0.f ? .55f : 1.f);
	Protection = 0;
	const FVector Aim = AimRot.Vector();
	const int32 Pellets = FMath::Max(1, W.Pellets);
	FVector LastEnd = GetActorLocation() + Aim * W.Range;
	for (int32 I = 0; I < Pellets; ++I)
	{
		FVector Dir = Aim;
		if (W.Spread > 0.f)
		{
			Dir += FVector(FMath::FRandRange(-W.Spread, W.Spread), FMath::FRandRange(-W.Spread, W.Spread), FMath::FRandRange(-W.Spread, W.Spread));
			Dir.Normalize();
		}
		FHitResult Result;
		bool Critical = false;
		if (TraceShot(Dir, ShotTime, Result, Critical))
		{
			LastEnd = Result.ImpactPoint;
			ARelayRunner* Other = Cast<ARelayRunner>(Result.GetActor());
			if (W.Kind == ERelayFireKind::Support && Other && RelayCombat::SameTeam(this, Other))
				RelayCombat::Heal(this, Other, W.Heal);
			else
			{
				const float Damage = (Critical ? W.Damage * W.HeadMultiplier : W.Damage) * DamageMul;
				RelayCombat::Damage(this, Other, Damage, Critical);
			}
		}
		else LastEnd = GetActorLocation() + FVector(0, 0, 64) + Dir * W.Range;
	}
	Effects(LastEnd, false);
}

void ARelayRunner::ServerFire_Implementation(uint16 ShotId, float ClientTime, FRotator Aim)
{
	if (!InPlay() || !bHeroLocked || Health <= 0.f) return;
	if (ShotId <= LastShotId) return;
	LastShotId = ShotId;
	if (ReloadTime > 0.f || ShotDelay > 0.02f) return;
	if (Aim.ContainsNaN()) return;
	const float Now = GetWorld()->GetTimeSeconds();
	const float Age = ServerNow() - ClientTime;
	if (Age > 0.35f || Age < -0.08f)
	{
		UE_LOG(LogTemp, Display, TEXT("RELAY reject shot age %.3f"), Age);
		return;
	}
	const float ShotTime = Now - FMath::Clamp(Age, 0.f, 0.25f);
	FireShot(Aim, ShotTime);
}

void ARelayRunner::TryLocalFire()
{
	if (!IsLocallyControlled() || bBot || !bTrigger || !InPlay() || !bHeroLocked) return;
	if (ReloadTime > 0.f || ClientShotDelay > 0.f || Ammo <= 0) return;
	++LocalShotId;
	ServerFire(LocalShotId, ServerNow(), GetControlRotation());
	ClientShotDelay += Def().Weapon.Interval * (OverdriveTime > 0.f ? .55f : 1.f);
}

void ARelayRunner::Tick(float Dt)
{
	Super::Tick(Dt);
	auto* State = GetWorld()->GetGameState<ARelayState>();
	if (!State) return;
#if !UE_BUILD_SHIPPING
	if (IsLocallyControlled() && FParse::Param(FCommandLine::Get(), TEXT("DuelCheck")))
	{
		static int Last = -1;
		const int Now = FMath::CeilToInt(State->Seconds);
		if (Now != Last)
		{
			Last = Now;
			UE_LOG(LogTemp, Display, TEXT("CHECK phase %d time %d guest %d hp %.1f ammo %d kits %d regen %d score %d:%d"), State->Phase, Now, int(bGuest), Health, Ammo, State->Packs, int(bRegenerating), State->HostKills, State->GuestKills);
			if (State->Phase == 2)
			{
				if (Now == 299 || Now == 290) Press();
				if ((Now == 298 && !bGuest) || Now == 289) Release();
				if (Now == 297) if (auto* PC = Cast<APlayerController>(GetController())) PC->ConsoleCommand(TEXT("Shot showui"));
			}
		}
	}
#endif
	if (bBot && HasAuthority()) BotThink(Dt);
	if (IsLocallyControlled() && !bHeroLocked && FParse::Param(FCommandLine::Get(), TEXT("DuelCheck")))
		ServerSelectHero(0, true);
	if (IsLocallyControlled() && bHeroLocked && !bReady && (GetNetMode() != NM_Standalone || State->bSolo))
	{
		ServerAction(6);
		bReady = true;
	}
	if (HasAuthority())
	{
		RecordPose();
		for (float* Timer : { &MobilityCD, &SkillCD, &Protection, &PackFlash, &BarrierTime, &SlowTime, &OverdriveTime, &AntiHealTime })
			*Timer = FMath::Max(0.f, *Timer - Dt);
		if (BarrierTime <= 0.f) Barrier = 0.f;
		if (InPlay()) UltCharge = FMath::Min(100.f, UltCharge + 1.6f * Dt);
		RefreshMoveSpeed();
		if (ReloadTime > 0)
		{
			ReloadTime = FMath::Max(0.f, ReloadTime - Dt);
			if (ReloadTime <= 0) Ammo = MagSize();
		}
		ShotDelay = FMath::Max(-Dt, ShotDelay - Dt);
		if (bBot && InPlay() && bTrigger && ReloadTime <= 0 && ShotDelay <= 0) FireShot(GetBaseAimRotation(), GetWorld()->GetTimeSeconds());
		else if (!bTrigger || ReloadTime > 0) ShotDelay = FMath::Max(0.f, ShotDelay);
		bRegenerating = Health > 0.f && Health < MaxHealth && GetWorld()->GetTimeSeconds() - LastCombat >= 5;
		if (bRegenerating) Health = FMath::Min(MaxHealth, Health + 40 * Dt * HealMul);
	}
	if (!InPlay())
	{
		GetCharacterMovement()->StopMovementImmediately();
		return;
	}
	if (!IsLocallyControlled()) return;
	ClientShotDelay = FMath::Max(0.f, ClientShotDelay - Dt);
	TryLocalFire();
	for (float* T : { &Confirm, &Hurt, &Kick, &Feedback, &KillTime, &RespawnTime }) *T = FMath::Max(0.f, *T - Dt);
	const bool bAim = bAimHeld && ReloadTime <= 0;
	AimTime = FMath::Clamp(AimTime + Dt * (bAim ? 1.f / .18f : -1.f / .14f), 0.f, 1.f);
	AimBlend = FMath::SmoothStep(0.f, 1.f, AimTime);
	const float DashKick = 10.f * FMath::Square(FMath::Clamp((MobilityCD - FMath::Max(0.f, Def().Mobility.Cooldown - .2f)) / .2f, 0.f, 1.f));
	const float HipFov = FRelaySettings::Get().FOV;
	View->SetFieldOfView(FMath::Lerp(HipFov, FMath::Max(62.f, HipFov - 29.f), AimBlend) + DashKick);
	const float ReloadSpan = FMath::Max(.01f, Def().Weapon.Reload);
	const float Lift = FMath::Sin(PI * FMath::Clamp(ReloadTime / ReloadSpan, 0.f, 1.f));
	const float Speed = FMath::Clamp(float(GetVelocity().Size2D() / FMath::Max(1.f, Def().Speed)), 0.f, 1.f);
	const float Step = GetWorld()->GetTimeSeconds() * 10.f;
	const FVector Hip(43 - 32 * Kick, 17 + .45f * Speed * FMath::Sin(Step), -15 - 7 * Lift + .32f * Speed * FMath::Cos(2 * Step));
	Rifle->SetRelativeLocation(FMath::Lerp(Hip, FVector(34 - 12 * Kick, 0, -7.7), AimBlend));
	Rifle->SetRelativeRotation(FRotator(Kick * 29 * (1 - AimBlend) - 16 * Lift, 0, -35 * Lift));
}

void ARelayRunner::BotThink(float Dt)
{
	if (!InPlay() || !bHeroLocked) { bTrigger = false; return; }
	ARelayRunner* Enemy = nullptr;
	float Best = TNumericLimits<float>::Max();
	for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
	{
		if (*It == this || !It->GetController() || RelayCombat::SameTeam(this, *It) || It->Health <= 0.f) continue;
		const float DistTo = GetDistanceTo(*It);
		if (DistTo < Best) { Best = DistTo; Enemy = *It; }
	}
	if (!Enemy) { bTrigger = false; return; }
	if (Credits >= 200 && ItemMask == 0 && FMath::FRand() < Dt * .4f) BuyItem(0);

	const FVector Here = GetActorLocation();
	FVector Goal = Enemy->GetActorLocation();
	if (auto* State = GetWorld()->GetGameState<ARelayState>())
	{
		if (State->bSiege) Goal = FVector(State->Payload, 0, 110);
	}
	if (Health < MaxHealth * .45f)
	{
		const FVector KitA(0, -1880, 110), KitB(0, 1880, 110);
		if (Health < MaxHealth * .4f) Goal = FVector::DistSquared(Here, KitA) < FVector::DistSquared(Here, KitB) ? KitA : KitB;
	}
	FVector To = Goal - Here;
	const float Dist = To.Size2D();
	const FVector Forward = To.GetSafeNormal2D();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
	if (FMath::FRand() < Dt * .7f) BotStrafe = -BotStrafe;
	if (Health < MaxHealth * .4f) AddMovementInput(Forward, 1.f);
	else if (Dist > 1600.f) AddMovementInput(Forward, 1.f);
	else if (Dist < 700.f) AddMovementInput(-Forward, .7f);
	AddMovementInput(Right, BotStrafe * .85f);

	const FVector AimAt = Enemy->GetActorLocation() + FVector(0, 0, 52);
	FRotator Aim = (AimAt - Here).Rotation();
	const float T = GetWorld()->GetTimeSeconds();
	Aim.Yaw += FMath::Sin(T * 1.35f) * 5.5f;
	Aim.Pitch += FMath::Sin(T * 1.9f) * 2.2f;
	if (AController* C = GetController()) C->SetControlRotation(Aim);
	SetActorRotation(FRotator(0, Aim.Yaw, 0));

	FHitResult Sight;
	const FVector Eye = Here + FVector(0, 0, 64);
	GetWorld()->LineTraceSingleByChannel(Sight, Eye, Enemy->GetActorLocation() + FVector(0, 0, 52), ECC_Visibility, FCollisionQueryParams(NAME_None, false, this));
	const bool See = Sight.GetActor() == Enemy;
	if (Ammo <= FMath::Max(2, MagSize() / 5) && ReloadTime <= 0) ReloadTime = Def().Weapon.Reload;
	bTrigger = See && Dist < 5200.f && ReloadTime <= 0 && Ammo > 0 && Protection <= 0;
	if (Health < MaxHealth * .55f && Def().Skill.Kind == ERelayAbilityKind::PulseHeal && SkillCD <= 0) UseSkill();
	else if (Health < MaxHealth * .5f && (Def().Skill.Kind == ERelayAbilityKind::Barrier) && SkillCD <= 0) UseSkill();
	else if (See && Dist < 900.f && SkillCD <= 0) UseSkill();
	if (UltCharge >= 100.f) UseUltimate();
	if (MobilityCD <= 0 && Dist > 1800.f && FMath::FRand() < Dt * 1.4f) UseMobility();
}
