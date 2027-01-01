#include "RelayMode.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"
#include "Misc/CommandLine.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "RelaySettings.h"

ARelayRunner::ARelayRunner()
{
    PrimaryActorTick.bCanEverTick=true;
    bReplicates=true;
    SetNetUpdateFrequency(60);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
    View=CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPerson"));
    View->SetupAttachment(GetRootComponent());
    View->SetRelativeLocation(FVector(0,0,64));
    View->bUsePawnControlRotation=true;
    View->SetFieldOfView(103);
    Rifle=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Carbine"));
    Rifle->SetupAttachment(View);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Rifle->SetRelativeLocation(FVector(43,17,-15));
    Rifle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rifle->SetCastShadow(false);
    const auto Panel=[&](FName Name,FVector At,FVector Size)
    {
        auto* GunPart=CreateDefaultSubobject<UStaticMeshComponent>(Name);
        GunPart->SetupAttachment(Rifle);
        GunPart->SetStaticMesh(Box.Object);
        GunPart->SetMaterial(0,Paint.Object);
        GunPart->SetRelativeLocation(At);
        GunPart->SetRelativeScale3D(Size/100.);
        GunPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        GunPart->SetCastShadow(false);
        GunPart->SetOnlyOwnerSee(true);
    };
    Panel(TEXT("Receiver"),{0,0,0},{42,8,9});
    Panel(TEXT("Shell"),{4,0,2},{29,9,6});
    Panel(TEXT("Cap"),{-14,0,0},{2,9,10});
    Panel(TEXT("Rail"),{1,0,5},{33,4,1});
    Panel(TEXT("Stripe"),{6,-4.6,2},{19,.3,1});
    Panel(TEXT("Barrel"),{25,0,0},{14,4,4});
    Panel(TEXT("Muzzle"),{31,0,0},{6,6,6});
    Panel(TEXT("SightL"),{-4,-2.9,7.6},{2,.5,5});
    Panel(TEXT("SightR"),{-4,2.9,7.6},{2,.5,5});
    Panel(TEXT("SightTop"),{-4,0,10.1},{2,6.3,.5});
    Panel(TEXT("Cell"),{-6,0,-6},{7,5,9});
    const auto Armor=[&](FName Name,FVector At,FVector Size,bool Critical=false)
    {
        auto* Part=CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(GetRootComponent());
        Part->SetStaticMesh(Box.Object);
        Part->SetMaterial(0,Paint.Object);
        Part->SetOwnerNoSee(true);
        Part->SetRelativeLocation(At);
        Part->SetRelativeScale3D(Size/100.);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);
        Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Part->SetGenerateOverlapEvents(false);
        Part->ComponentTags.Add(TEXT("Armor"));
        if(Critical) Part->ComponentTags.Add(TEXT("Critical"));
    };
    Armor("Torso",{0,0,6},{49,60,78});
    Armor("Helmet",{0,0,66},{40,40,42},true);
    Armor("Visor",{20,0,67},{3,38,10},true);
    Armor("BootL",{0,-15,-60},{36,23,54});
    Armor("BootR",{0,15,-60},{36,23,54});
    Armor("PauldronL",{0,-35,24},{45,15,34});
    Armor("PauldronR",{0,35,24},{45,15,34});
    Armor("EnemyRifle",{41,25,24},{52,11,13});
    auto* Move=GetCharacterMovement();
    Move->MaxWalkSpeed=850;
    Move->MaxAcceleration=9000;
    Move->BrakingDecelerationWalking=6200;
    Move->AirControl=.68f;
    Move->JumpZVelocity=690;
    Move->GravityScale=1.65f;
}

void ARelayRunner::BeginPlay()
{
    Super::BeginPlay();
    for(USceneComponent* Part:Rifle->GetAttachChildren())
    {
        auto* GunPart=Cast<UStaticMeshComponent>(Part);
        if(!GunPart) continue;
        auto* Mat=GunPart->CreateDynamicMaterialInstance(0);
        FLinearColor Tint(.026f,.045f,.075f);
        if(Part->GetFName()==TEXT("Shell")) Tint=FLinearColor(.78f,.57f,.32f);
        if(Part->GetFName()==TEXT("Cap") || Part->GetFName()==TEXT("Stripe")) Tint=FLinearColor(.01f,.95f,.89f);
        if(Mat) Mat->SetVectorParameterValue(TEXT("Color"),Tint);
    }
    for(auto* Part:GetComponentsByTag(UStaticMeshComponent::StaticClass(),TEXT("Armor")))
    {
        auto* Piece=CastChecked<UStaticMeshComponent>(Part);
        bool Dark=Piece->GetName().StartsWith("Boot") || Piece->GetFName()=="Helmet" || Piece->GetFName()=="EnemyRifle";
        if(Piece->GetFName()=="EnemyRifle") Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(auto* Mat=Piece->CreateDynamicMaterialInstance(0))
            Mat->SetVectorParameterValue("Color",Piece->GetFName()=="Visor"?FLinearColor(1,.66f,.04f):Dark?FLinearColor(.06f,.09f,.15f):FLinearColor(.93f,.04f,.035f));
    }
    UE_LOG(LogTemp,Display,TEXT("Kite spawned at %s"),*GetActorLocation().ToString());
}

void ARelayRunner::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Forward",this,&ARelayRunner::Forward);
    Input->BindAxis("Right",this,&ARelayRunner::Right);
    Input->BindAxis("Yaw",this,&ARelayRunner::LookX);
    Input->BindAxis("Pitch",this,&ARelayRunner::LookY);
    Input->BindAction<ACharacter>("Jump",IE_Pressed,this,&ACharacter::Jump);
    Input->BindAction<ACharacter>("Jump",IE_Released,this,&ACharacter::StopJumping);
    Input->BindAction("Fire",IE_Pressed,this,&ARelayRunner::Press);
    Input->BindAction("Fire",IE_Released,this,&ARelayRunner::Release);
    Input->BindAction("Aim",IE_Pressed,this,&ARelayRunner::StartAim);
    Input->BindAction("Aim",IE_Released,this,&ARelayRunner::StopAim);
    Input->BindAction("Dash",IE_Pressed,this,&ARelayRunner::Dash);
    Input->BindAction("Reload",IE_Pressed,this,&ARelayRunner::Reload);
    Input->BindAction("Pulse",IE_Pressed,this,&ARelayRunner::Pulse);
    Input->BindKey(EKeys::Escape,IE_Pressed,this,&ARelayRunner::Leave);
    Input->BindAction("ResetRound",IE_Pressed,this,&ARelayRunner::RestartRound);
}

void ARelayRunner::Forward(float V){ if(InPlay()) AddMovementInput(GetActorForwardVector(),V); }
void ARelayRunner::Right(float V){ if(InPlay()) AddMovementInput(GetActorRightVector(),V); }
void ARelayRunner::LookX(float V){ AddControllerYawInput(.38f*FRelaySettings::Get().Sensitivity*V*(1-.4f*AimBlend)); }
void ARelayRunner::LookY(float V){ AddControllerPitchInput(.38f*FRelaySettings::Get().Sensitivity*(FRelaySettings::Get().bInvertY?-1.f:1.f)*V*(1-.4f*AimBlend)); }

void ARelayRunner::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARelayRunner,Ammo);
    DOREPLIFETIME(ARelayRunner,Kills);
    DOREPLIFETIME(ARelayRunner,Health);
    DOREPLIFETIME(ARelayRunner,DashCD);
    DOREPLIFETIME(ARelayRunner,PulseCD);
    DOREPLIFETIME(ARelayRunner,ReloadTime);
    DOREPLIFETIME(ARelayRunner,bGuest);
    DOREPLIFETIME(ARelayRunner,bBot);
    DOREPLIFETIME(ARelayRunner,bRegenerating);
    DOREPLIFETIME(ARelayRunner,PackFlash);
    DOREPLIFETIME(ARelayRunner,Protection);
}

void ARelayRunner::Leave(){ if(auto* PC=Cast<ARelayController>(GetController())) PC->Back(); }
void ARelayRunner::RestartRound(){ ServerAction(5); }
void ARelayRunner::Dash(){ ServerAction(2); }
void ARelayRunner::Pulse(){ ServerAction(3); }
void ARelayRunner::Reload(){ ServerAction(4); }
bool ARelayRunner::InPlay() const
{
    auto* State=GetWorld()->GetGameState<ARelayState>();
    return State && State->Phase==2;
}

void ARelayRunner::SetSide(bool Guest)
{
    bGuest=Guest;
    ResetFighter(true);
}

void ARelayRunner::ResetFighter(bool NewMatch)
{
    const FRotator Face(0,bGuest?180:0,0);
    SetActorLocationAndRotation(FVector(bGuest?3450:-3450,0,112),Face,false,nullptr,ETeleportType::TeleportPhysics);
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->SetControlRotation(Face);
        PC->ClientSetRotation(Face,true);
    }
    GetCharacterMovement()->StopMovementImmediately();
    if(NewMatch) Kills=0;
    bTrigger=bRegenerating=false;
    Health=400; Ammo=30; ShotDelay=ReloadTime=DashCD=PulseCD=PackFlash=0;
    Protection=NewMatch?0:2;
    LastCombat=GetWorld()->GetTimeSeconds();
    ForceNetUpdate();
}

void ARelayRunner::ServerAction_Implementation(uint8 Action)
{
    auto* State=GetWorld()->GetGameState<ARelayState>();
    if(!State) return;

    if(Action==6){ bReady=true; return; }
    if(Action==0){ bTrigger=false; return; }
    if(Action==5 && State->Phase==3 && !bGuest){ State->ResetDuel(); return; }
    if(!InPlay()) return;
    if(Action==1) bTrigger=true;
    if(Action==2) DoDash();
    if(Action==3) DoPulse();
    if(Action==4 && Ammo<30 && ReloadTime<=0) ReloadTime=1.12f;
}

void ARelayRunner::DoDash()
{
    if(DashCD>0) return;
    DashCD=3;
    FVector Dir=GetVelocity().GetSafeNormal2D();
    if(Dir.IsNearlyZero()) Dir=GetActorForwardVector();
    AddActorWorldOffset(Dir*540,true);
    ForceNetUpdate();
}

void ARelayRunner::DoPulse()
{
    if(PulseCD>0) return;
    PulseCD=7; Protection=0;
    Effects(GetActorLocation(),true);
    for(TActorIterator<ARelayRunner> It(GetWorld());It;++It)
    {
        if(*It==this || GetDistanceTo(*It)>950) continue;
        FHitResult Result;
        GetWorld()->LineTraceSingleByChannel(Result,GetActorLocation(),It->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
        if(Result.GetActor()==*It) Strike(*It,95,false);
    }
}

void ARelayRunner::Effects_Implementation(FVector End,bool IsPulse)
{
    if(IsPulse) DrawDebugSphere(GetWorld(),End,950,24,FColor::Cyan,false,.22f,0,3);
    else
    {
        Kick=.09f;
        const FVector Start=IsLocallyControlled()?Rifle->GetComponentLocation()+View->GetForwardVector()*25:GetActorLocation()+GetActorForwardVector()*65+FVector(0,0,24);
        DrawDebugLine(GetWorld(),Start,End,FColor::Orange,false,.045f,0,1.5f);
    }
}

void ARelayRunner::ConfirmHit_Implementation(ARelayRunner* Victim,float Amount,bool Critical,float Left)
{
    Confirm=.19f; Feedback=.62f; bHead=Critical; LastDamage=Amount;
    TargetHP=Left; LastTarget=Victim;
    if(Left<=0){ KillTime=1.25f; bKillHead=Critical; }
}
void ARelayRunner::TookHit_Implementation(FVector Source,bool Died)
{
    Incoming=(Source-GetActorLocation()).GetSafeNormal2D();
    Hurt=.48f;
    if(Died)
    {
        RespawnTime=1.6f;
        Hurt=Confirm=Feedback=KillTime=0;
        StopAim();
    }
}

void ARelayRunner::Strike(ARelayRunner* Victim,float Damage,bool Critical)
{
    if(!Victim || Victim==this || Victim->Protection>0 || !InPlay()) return;
    LastCombat=Victim->LastCombat=GetWorld()->GetTimeSeconds();
    bRegenerating=Victim->bRegenerating=false;
    Victim->Health=FMath::Max(0.f,Victim->Health-Damage);
    ConfirmHit(Victim,Damage,Critical,Victim->Health);
    Victim->TookHit(GetActorLocation(),Victim->Health<=0);
    UE_LOG(LogTemp,Display,TEXT("DUEL hit %.0f left %.0f"),Damage,Victim->Health);
    if(Victim->Health>0) return;
    auto* State=GetWorld()->GetGameState<ARelayState>();
    ++Kills;
    if(bGuest) State->GuestKills=Kills; else State->HostKills=Kills;
    if(Kills>=5) State->EndDuel();
    else Victim->ResetFighter(false);
}

void ARelayRunner::FireShot()
{
    if(!Ammo){ ReloadTime=1.12f; return; }
    --Ammo; ShotDelay+=.09f; Protection=0;
    const FVector Start=GetActorLocation()+FVector(0,0,64);
    FVector End=Start+GetBaseAimRotation().Vector()*12000;
    FHitResult Result;
    if(GetWorld()->LineTraceSingleByChannel(Result,Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))
    {
        End=Result.ImpactPoint;
        const bool Critical=Result.GetComponent() && Result.GetComponent()->ComponentHasTag(TEXT("Critical"));
        Strike(Cast<ARelayRunner>(Result.GetActor()),Critical?52:26,Critical);
    }
    Effects(End,false);
}

void ARelayRunner::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* State=GetWorld()->GetGameState<ARelayState>();
    if(!State) return;
#if !UE_BUILD_SHIPPING
    if(IsLocallyControlled() && FParse::Param(FCommandLine::Get(),TEXT("DuelCheck")))
    {
        static int Last=-1;
        const int Now=FMath::CeilToInt(State->Seconds);
        if(Now!=Last)
        {
            Last=Now;
            UE_LOG(LogTemp,Display,TEXT("CHECK phase %d time %d guest %d hp %.1f ammo %d kits %d regen %d score %d:%d"),State->Phase,Now,int(bGuest),Health,Ammo,State->Packs,int(bRegenerating),State->HostKills,State->GuestKills);
            if(State->Phase==2)
            {
                if(Now==299 || Now==290) Press();
                if(Now==298 && !bGuest || Now==289) Release();
                if(Now==297) if(auto* PC=Cast<APlayerController>(GetController())) PC->ConsoleCommand(TEXT("Shot showui"));
            }
        }
    }
#endif
    if(bBot && HasAuthority()) BotThink(Dt);
    if(IsLocallyControlled() && !bReady && (GetNetMode()!=NM_Standalone || (State && State->bSolo)))
    {
        ServerAction(6);
        bReady=true;
    }
    if(!InPlay())
    {
        GetCharacterMovement()->StopMovementImmediately();
        return;
    }
    if(HasAuthority())
    {
        for(float* Timer:{&DashCD,&PulseCD,&Protection,&PackFlash}) *Timer=FMath::Max(0.f,*Timer-Dt);
        if(ReloadTime>0)
        {
            ReloadTime=FMath::Max(0.f,ReloadTime-Dt);
            if(ReloadTime<=0) Ammo=30;
        }
        ShotDelay=FMath::Max(-Dt,ShotDelay-Dt);
        if(bTrigger && ReloadTime<=0 && ShotDelay<=0) FireShot();
        else if(!bTrigger || ReloadTime>0) ShotDelay=FMath::Max(0.f,ShotDelay);
        bRegenerating=Health<400 && GetWorld()->GetTimeSeconds()-LastCombat>=5;
        if(bRegenerating) Health=FMath::Min(400.f,Health+40*Dt);
    }
    if(!IsLocallyControlled()) return;
    for(float* T : {&Confirm,&Hurt,&Kick,&Feedback,&KillTime,&RespawnTime}) *T=FMath::Max(0.f,*T-Dt);
    const bool bAim=bAimHeld && ReloadTime<=0 && DashCD<2.8f;
    AimTime=FMath::Clamp(AimTime+Dt*(bAim?1.f/.18f:-1.f/.14f),0.f,1.f);
    AimBlend=FMath::SmoothStep(0.f,1.f,AimTime);
    const float DashKick=10.f*FMath::Square(FMath::Clamp((DashCD-2.8f)/.2f,0.f,1.f));
    const float HipFov=FRelaySettings::Get().FOV;
    View->SetFieldOfView(FMath::Lerp(HipFov,FMath::Max(62.f,HipFov-29.f),AimBlend)+DashKick);
    const float Lift=FMath::Sin(PI*FMath::Clamp(ReloadTime/1.12f,0.f,1.f));
    const float Speed=FMath::Clamp(float(GetVelocity().Size2D()/850.),0.f,1.f);
    const float Step=GetWorld()->GetTimeSeconds()*10.f;
    const FVector Hip(43-32*Kick,17+.45f*Speed*FMath::Sin(Step),-15-7*Lift+.32f*Speed*FMath::Cos(2*Step));
    // Center the optic between rail and hood. Recoil travels along the sight axis.
    Rifle->SetRelativeLocation(FMath::Lerp(Hip,FVector(34-12*Kick,0,-7.7),AimBlend));
    Rifle->SetRelativeRotation(FRotator(Kick*29*(1-AimBlend)-16*Lift,0,-35*Lift));
}

void ARelayRunner::BotThink(float Dt)
{
    if(!InPlay()){ bTrigger=false; return; }
    ARelayRunner* Enemy=nullptr;
    for(TActorIterator<ARelayRunner> It(GetWorld());It;++It)
        if(*It!=this && It->GetController()){ Enemy=*It; break; }
    if(!Enemy){ bTrigger=false; return; }

    const FVector Here=GetActorLocation();
    FVector Goal=Enemy->GetActorLocation();
    if(Health<190.f)
    {
        const FVector KitA(0,-1880,110),KitB(0,1880,110);
        Goal=FVector::DistSquared(Here,KitA)<FVector::DistSquared(Here,KitB)?KitA:KitB;
    }
    FVector To=Goal-Here;
    const float Dist=To.Size2D();
    const FVector Forward=To.GetSafeNormal2D();
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
    if(FMath::FRand()<Dt*.7f) BotStrafe=-BotStrafe;
    if(Health<190.f) AddMovementInput(Forward,1.f);
    else if(Dist>1600.f) AddMovementInput(Forward,1.f);
    else if(Dist<700.f) AddMovementInput(-Forward,.7f);
    AddMovementInput(Right,BotStrafe*.85f);

    const FVector AimAt=Enemy->GetActorLocation()+FVector(0,0,52);
    FRotator Aim=(AimAt-Here).Rotation();
    const float T=GetWorld()->GetTimeSeconds();
    Aim.Yaw+=FMath::Sin(T*1.35f)*5.5f;
    Aim.Pitch+=FMath::Sin(T*1.9f)*2.2f;
    if(AController* C=GetController()) C->SetControlRotation(Aim);
    SetActorRotation(FRotator(0,Aim.Yaw,0));

    FHitResult Sight;
    const FVector Eye=Here+FVector(0,0,64);
    GetWorld()->LineTraceSingleByChannel(Sight,Eye,Enemy->GetActorLocation()+FVector(0,0,52),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
    const bool See=Sight.GetActor()==Enemy;
    if(Ammo<=4 && ReloadTime<=0) ReloadTime=1.12f;
    bTrigger=See && Dist<5200.f && ReloadTime<=0 && Ammo>0 && Protection<=0;
    if(See && Dist<900.f && PulseCD<=0) DoPulse();
    if(DashCD<=0 && Dist>1800.f && FMath::FRand()<Dt*1.4f) DoDash();
}



