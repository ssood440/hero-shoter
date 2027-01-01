#include "RelayMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "AIController.h"
#include "RelaySettings.h"

ARelayMode::ARelayMode()
{
    DefaultPawnClass=ARelayRunner::StaticClass();
    HUDClass=ARelayHUD::StaticClass();
    GameStateClass=ARelayState::StaticClass();
    PlayerControllerClass=ARelayController::StaticClass();
}

void ARelayMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    bSolo=UGameplayStatics::HasOption(Options,TEXT("solo"));
}

void ARelayMode::SpawnBot()
{
    if(!bSolo || BotPawn.IsValid() || !GetWorld()) return;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ARelayRunner* Bot=GetWorld()->SpawnActor<ARelayRunner>(FVector(3450,0,112),FRotator(0,180,0),Params);
    if(!Bot) return;
    Bot->bBot=true;
    Bot->SetSide(true);
    Bot->bReady=true;
    if(AAIController* AI=GetWorld()->SpawnActor<AAIController>())
    {
        AI->Possess(Bot);
        AI->SetControlRotation(FRotator(0,180,0));
    }
    BotPawn=Bot;
    UE_LOG(LogTemp,Display,TEXT("DUEL bot ready"));
}

void ARelayMode::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
    Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
    if(GetNumPlayers()>=2) ErrorMessage=TEXT("Duel full");
}

void ARelayMode::RestartPlayer(AController* NewPlayer)
{
    const bool Guest=!NewPlayer->IsLocalController();
    const FRotator Face(0,Guest?180:0,0);
    RestartPlayerAtTransform(NewPlayer,FTransform(Face,FVector(Guest?3450:-3450,0,112)));
    if(auto* P=Cast<ARelayRunner>(NewPlayer->GetPawn())) P->SetSide(Guest);
    if(bSolo) SpawnBot();
}

void ARelayMode::Logout(AController* Exiting)
{
    Super::Logout(Exiting);
    if(auto* State=GetWorld()->GetGameState<ARelayState>()) State->ResetDuel();
}

ARelayState::ARelayState()
{
    SetNetUpdateFrequency(20);
    PrimaryActorTick.bCanEverTick=true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ColorMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Cube=Box.Object;
    Paint=ColorMat.Object;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Drum(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cap(TEXT("/Engine/BasicShapes/Cone.Cone"));
    Cylinder=Drum.Object;
    Cone=Cap.Object;
}

AActor* ARelayState::Block(FVector Pos,FVector Size,FLinearColor Color,bool bMobile)
{
    auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Pos,FRotator::ZeroRotator);
    auto* Mesh=A->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(Cube);
    Mesh->SetWorldScale3D(Size/100.);
    Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    if(Paint)
    {
        auto* M=UMaterialInstanceDynamic::Create(Paint,A);
        M->SetVectorParameterValue(TEXT("Color"),Color);
        Mesh->SetMaterial(0,M);
    }
    if(!bMobile) Mesh->SetMobility(EComponentMobility::Static);
    return A;
}

UStaticMeshComponent* ARelayState::Detail(AActor* Parent, UStaticMesh* Shape, FVector Offset, FVector Size, FLinearColor Tint)
{
    auto* Part=NewObject<UStaticMeshComponent>(Parent);
    Parent->AddInstanceComponent(Part);
    Part->SetupAttachment(Parent->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetStaticMesh(Shape);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeLocation(Offset/Parent->GetActorScale3D());
    Part->SetRelativeScale3D(Size/100./Parent->GetActorScale3D());
    if(Paint)
    {
        auto* Mat=UMaterialInstanceDynamic::Create(Paint,Parent);
        Mat->SetVectorParameterValue(TEXT("Color"),Tint);
        Part->SetMaterial(0,Mat);
    }
    Part->RegisterComponent();
    return Part;
}

void ARelayState::Arena()
{
    const FLinearColor Clay(.76f,.32f,.14f),Slate(.075f,.135f,.19f),Ivory(.95f,.76f,.48f);
    const FLinearColor Teal(.02f,.62f,.64f),Amber(1,.55f,.045f);
    Block({0,0,-55},{8400,5300,100},Ivory);
    Block({0,0,-6},{8300,680,12},Slate);
    FRandomStream Rocks(31415);
    for(int32 I=0; I<50; ++I)
    {
        const FVector Out=FRotator(0,I*7.2,0).Vector();
        const double Radius=Rocks.FRandRange(7200.f,18300.f);
        const double Height=Rocks.FRandRange(1050.f,4400.f);
        auto* Spire=Block(Out*Radius,{1850,1850,Height*1.42},I%2?Clay:Ivory,true);
        Spire->SetActorEnableCollision(false);
        Spire->SetActorRotation(FRotator(Rocks.FRandRange(-16.f,16.f),I*37.,0));
        Spire->GetRootComponent()->SetMobility(EComponentMobility::Static);
    }
    for(int32 S : {-1,1})
    {
        Block({0,S*2600.,270},{8400,100,560},Clay);
        Block({S*4150.,0,270},{100,5300,560},Clay);
        Block({0,S*313.,1},{8050,9,2},Amber);
        for(int32 Side : {-1,1})
        {
            for(const FVector P : {FVector(1020,660,330),FVector(1720,1470,480),FVector(490,1530,240),FVector(2230,780,310)})
            {
                const FVector At(P.X*S,P.Y*Side,P.Z*.5-5);
                Block(At,{450,420,P.Z},Clay);
                Block(At+FVector(0,0,P.Z*.5),{464,434,26},Slate);
                Block(At+FVector(0,0,P.Z*.32),{455,425,15},Ivory);
            }
            const double X=S*2800.,Y=Side*555.;
            Block({X,Y,410},{130,130,830},Slate);
            Block({X-70*S,Y,430},{12,56,620},S>0?Clay:Teal);
            AActor* Tower=Block({S*4560.,Side*1130.,650},{640,640,1400},Ivory);
            Detail(Tower,Cylinder,{0,0,820},{755,755,280},Ivory);
            Detail(Tower,Cylinder,{0,0,960},{825,825,45},Amber);
            Detail(Tower,Cone,{0,0,1200},{855,855,455},Teal);
            Detail(Tower,Cylinder,{0,0,1450},{22,22,240},Amber);
            for(int32 J=0;J<12;++J)
            {
                const FRotator Facing(0,J*30,0);
                auto* Window=Detail(Tower,Cube,Facing.Vector()*375+FVector(0,0,820),{14,72,171},Slate);
                Window->SetRelativeRotation(Facing);
            }
        }
        Block({S*2800.,0,840},{145,1270,95},Slate);
        for(int32 J=-8;J<=8;++J)
        {
            Block({S*4150.,J*316.,600},{112,174,118},Ivory);
            Block({J*445.,S*2600.,600},{175,112,118},Ivory);
        }
        for(int32 J=-11;J<=11;++J)
            Block({J*340.,S*275.,2},{136,8,3},Ivory);
    }

    for(int I=0;I<2;++I)
    {
        const double Y=I?1880.:-1880.;
        auto* Kit=Block({0,Y,74},{88,88,88},FLinearColor(.01f,.78f,.42f),true);
        Kit->SetActorEnableCollision(false);
        Kits[I]=Kit;
        for(int D:{-1,1})
        {
            Detail(Kit,Cube,{D*45.,0,0},{4,58,16},FLinearColor::White);
            Detail(Kit,Cube,{D*45.,0,0},{4,16,58},FLinearColor::White);
            Detail(Kit,Cube,{0,D*45.,0},{58,4,16},FLinearColor::White);
            Detail(Kit,Cube,{0,D*45.,0},{16,4,58},FLinearColor::White);
        }
        Block({0,Y,0},{208,208,10},Teal);
        Block({0,Y+(I?400:-400),170},{345,130,350},Clay);
        Block({I?2850.:-2850.,0,110},{135,455,230},Slate);
    }
}

void ARelayState::BeginPlay()
{
    Super::BeginPlay();
    bSolo=GetWorld() && GetWorld()->URL.HasOption(TEXT("solo"));
    FRelaySettings::Get().ApplyAudio();
    Arena();
    auto* Light=GetWorld()->SpawnActor<ADirectionalLight>();
    auto* Sun=CastChecked<UDirectionalLightComponent>(Light->GetLightComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    Light->SetActorRotation(FRotator(-48,-38,0));
    Sun->SetIntensity(4.f); Sun->SetForwardShadingPriority(1);
    Sun->SetLightColor(FLinearColor(1.f,.84f,.66f));
    auto* Haze=GetWorld()->SpawnActor<AExponentialHeightFog>()->GetComponent();
    Haze->SetFogDensity(.035f);
    Haze->SetStartDistance(2200.f);
    auto* Sky=NewObject<USkyAtmosphereComponent>(Light);
    Sky->SetMobility(EComponentMobility::Movable);
    Light->AddInstanceComponent(Sky); Sky->RegisterComponent();
    auto* Fill=GetWorld()->SpawnActor<ADirectionalLight>();
    Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Fill->SetActorRotation(FRotator(-24,142,0));
    Fill->GetLightComponent()->SetCastShadows(false);
    Fill->GetLightComponent()->SetIntensity(1.6f);
    Fill->GetLightComponent()->SetLightColor(FLinearColor(.49f,.73f,1.f));
}


void ARelayState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARelayState,Phase);
    DOREPLIFETIME(ARelayState,Seconds);
    DOREPLIFETIME(ARelayState,HostKills);
    DOREPLIFETIME(ARelayState,GuestKills);
    DOREPLIFETIME(ARelayState,Packs);
    DOREPLIFETIME(ARelayState,bSolo);
}

void ARelayState::ResetDuel()
{
    Phase=0; Seconds=300; HostKills=GuestKills=0;
    Cool[0]=Cool[1]=0; Packs=3;
    for(TActorIterator<ARelayRunner> It(GetWorld());It;++It)
        if(It->GetController()) It->ResetFighter(true);
    ForceNetUpdate();
}
void ARelayState::EndDuel()
{
    Phase=3;
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("DUEL result %d - %d"),HostKills,GuestKills);
}

void ARelayState::Tick(float Dt)
{
    Super::Tick(Dt);
    for(int I=0;I<2;++I)
        if(Kits[I].IsValid()) Kits[I]->SetActorHiddenInGame(!(Packs&(1<<I)));
    if(!HasAuthority() || Phase==3) return;
    if(GetNetMode()==NM_Standalone && !bSolo) return;
    ARelayRunner* Pair[2]={};
    for(TActorIterator<ARelayRunner> It(GetWorld());It;++It)
        if(It->GetController() && It->bReady) Pair[It->bGuest?1:0]=*It;
    if(!Pair[0] || !Pair[1])
    {
        if(Phase!=0) ResetDuel();
        return;
    }
    if(Phase==0)
    {
        Phase=1; Seconds=3;
        UE_LOG(LogTemp,Display,TEXT("DUEL both players ready"));
        return;
    }
    Seconds=FMath::Max(0.f,Seconds-Dt);
    if(Phase==1)
    {
        if(Seconds<=0)
        {
            Seconds=300; Phase=2;
            UE_LOG(LogTemp,Display,TEXT("DUEL live"));
        }
        return;
    }
    if(Seconds<=0){ EndDuel(); return; }
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("DuelCheck")))
    {
        if(Seconds>299.9f)
        {
            Pair[0]->SetActorLocation(FVector(-610,0,95));
            Pair[1]->SetActorLocation(FVector(610,0,95));
        }
        if(Seconds<292 && Seconds>291.85f && Packs==3)
            for(int I=0;I<2;++I)
            {
                Pair[I]->Health=200;
                Pair[I]->SetActorLocation(FVector(0,I?1880:-1880,110));
            }
    }
#endif
    for(int I=0;I<2;++I)
    {
        if(!Kits[I].IsValid()) continue;
        Cool[I]=FMath::Max(Cool[I]-Dt,0.f);
        if(Cool[I]>0) continue;
        Packs|=1<<I;
        for(auto* P:Pair)
        {
            if(P->Health>=400 || Kits[I]->GetDistanceTo(P)>145) continue;
            P->Health=FMath::Min(400.f,P->Health+140);
            P->PackFlash=1.25f;
            Cool[I]=18; Packs&=~(1<<I);
            UE_LOG(LogTemp,Display,TEXT("DUEL kit %d health %.0f"),I,P->Health);
            break;
        }
    }
}



