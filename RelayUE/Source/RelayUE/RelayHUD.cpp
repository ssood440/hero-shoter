#include "RelayMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void ARelayHUD::BeginPlay()
{
    Super::BeginPlay();
    bool All=false;
    if(auto* Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
        HostAddress=Net->GetLocalHostAddr(*GLog,All)->ToString(false);
    if(auto* Base=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto.Roboto")))
    {
        DisplayFont=DuplicateObject<UFont>(Base,this);
        DisplayFont->LegacyFontSize=32;
        DisplayFont->LegacyFontName=TEXT("Bold");
    }
}

void ARelayHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* P=Cast<ARelayRunner>(GetOwningPawn());
    auto* M=GetWorld()->GetGameState<ARelayState>();
    if(!P || !M || !Canvas) return;
    if(GetNetMode()==NM_Standalone && !M->bSolo) return;

    // Design in 1280 x 720 units and anchor to the live viewport.
    const float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(S<=0) return;
    const float W=Canvas->SizeX/S,H=Canvas->SizeY/S,X=W/2,Y=H/2,B=H-30;
    using C=FLinearColor;
    const C Navy(.004f,.012f,.029f,.92f),Steel(.035f,.081f,.123f),Ice(.56f,.78f,.9f),
        Mint(.025f,1,.78f),Gold(1,.57f,.045f),Red(1,.067f,.09f),White=C::White;
    auto Line=[&](float A,float D,float E,float F,C Tint,float Thick=2)
    {
        DrawLine(A*S,D*S,E*S,F*S,Tint,Thick*S);
    };
    auto Rect=[&](float A,float D,float Width,float Height,C Tint)
    {
        if(Width>0 && Height>0) DrawRect(Tint,A*S,D*S,Width*S,Height*S);
    };
    auto Tri=[&](float A,float D,float E,float F,float G,float J,C Tint)
    {
        FCanvasUVTri T{};
        T.V0_Pos=FVector2D(A*S,D*S);
        T.V1_Pos=FVector2D(E*S,F*S);
        T.V2_Pos=FVector2D(G*S,J*S);
        T.V0_Color=T.V1_Color=T.V2_Color=Tint;
        Canvas->K2_DrawTriangle(nullptr,{T});
    };
    auto Text=[&](FString Str,float A,float D,float Size,C Tint,float Align=.5f)
    {
        UFont* Font=DisplayFont?DisplayFont.Get():GEngine->GetLargeFont();
        float TW=0,TH=0;
        GetTextSize(Str,TW,TH,Font,1);
        const float K=S*Size/FMath::Max(TH,1.f);
        DrawText(Str,Tint,A*S-TW*K*Align,D*S-TH*K*.5f,Font,K);
    };
    const bool bLow=P->Health<=120;
    const C Life=bLow?Red:Mint;
    if(bLow || P->Hurt>0)
    {
        const float Glow=FMath::Max(P->Hurt*1.6f,bLow?.29f+.1f*FMath::Sin(GetWorld()->GetTimeSeconds()*6):0.f);
        for(int I=0;I<16;++I)
        {
            const C Rim(1,.007f,.012f,Glow*FMath::Square(1-I/16.f));
            Rect(I*4,0,4,H,Rim); Rect(W-4-I*4,0,4,H,Rim);
            Rect(0,I*2,W,2,Rim); Rect(0,H-2-I*2,W,2,Rim);
        }
    }

    // Pilot crest, health and eliminations.
    Rect(32,B-78,308,78,Navy);
    Tri(340,B-78,364,B-78,340,B,Navy);
    Rect(32,B-78,4,78,Life);
    for(int D:{-1,1})
    {
        Tri(74+D*25,B-55,74+D*4,B-45,74+D*4,B-31,Life);
        Tri(74+D*19,B-37,74+D*4,B-28,74,B-15,White);
    }
    Tri(74,B-66,68,B-52,80,B-52,White);
    Text(TEXT("KITE"),113,B-56,20,White,0);
    Text(FString::FromInt(FMath::CeilToInt(P->Health)),265,B-56,34,Life,1);
    Text(TEXT("/ 400"),274,B-54,17,Ice,0);
    for(int I=0;I<10;++I)
    {
        Rect(114+I*22,B-30,20,15,Steel);
        Rect(114+I*22,B-30,20*FMath::Clamp(P->Health/40-I,0.f,1.f),15,Life);
    }
    Rect(32,B-105,113,24,Navy);
    Text(FString::Printf(TEXT("%02d   ELIMS"),P->Kills),88,B-93,15,White);
    if(bLow) Text(TEXT("LOW HEALTH"),X,Y+115,19,Red);

    // Ability icons and recharge bars.
    auto Ability=[&](float A,float CD,float Max,bool Dash)
    {
        const C Accent=CD>0?Ice:Mint;
        Rect(A-45,B-83,90,83,Navy);
        Rect(A-45,B-83,90,4,Steel);
        Rect(A-45,B-83,90*(1-CD/Max),4,Accent);
        if(CD>0) Text(FString::Printf(TEXT("%.1f"),CD),A,B-54,28,White);
        else if(Dash)
        {
            for(int J:{-12,1})
            {
                Line(A+J,B-66,A+J+11,B-55,Mint,5);
                Line(A+J+11,B-55,A+J,B-44,Mint,5);
            }
        }
        else
        {
            for(int D:{-1,1})
            {
                Line(A+D*6,B-55,A+D*11,B-65,Mint,3);
                Line(A+D*6,B-55,A+D*11,B-45,Mint,3);
                Line(A+D*14,B-55,A+D*19,B-65,Mint,3);
                Line(A+D*14,B-55,A+D*19,B-45,Mint,3);
            }
            Rect(A-2,B-70,4,30,White);
        }
        Text(Dash?TEXT("DASH"):TEXT("PULSE"),A,B-29,14,White);
        Rect(A-24,B-17,48,20,Accent);
        Text(Dash?TEXT("SHIFT"):TEXT("E"),A,B-7,14,Navy);
    };
    Ability(X-52,P->DashCD,3,true);
    Ability(X+52,P->PulseCD,7,false);

    // Magazine and reload state.
    const float R=W-32;
    const bool Reloading=P->ReloadTime>0;
    const C AmmoColor=P->Ammo<=6?Gold:White;
    Rect(R-260,B-78,260,78,Navy);
    Tri(R-284,B-78,R-260,B-78,R-260,B,Navy);
    Rect(R-4,B-78,4,78,AmmoColor);
    Text(TEXT("CARBINE"),R-246,B-56,17,White,0);
    Text(Reloading?TEXT("RELOADING"):P->Ammo<=6?TEXT("[ R ]  RELOAD"):TEXT("FULL AUTO"),R-246,B-35,14,Reloading||P->Ammo<=6?Gold:Ice,0);
    Text(FString::Printf(TEXT("%02d"),P->Ammo),R-74,B-48,44,AmmoColor,1);
    Text(TEXT("/ 30"),R-66,B-43,20,Ice,0);
    for(int I=0;I<30;++I) Rect(R-246+I*7.6f,B-17,5.6f,8,I<P->Ammo?AmmoColor:Steel);
    if(Reloading)
    {
        Rect(X-55,Y+52,110,6,Navy);
        Rect(X-55,Y+52,110*(1-P->ReloadTime/1.12f),6,Gold);
    }

    const int Mine=P->bGuest?M->GuestKills:M->HostKills;
    const int Theirs=P->bGuest?M->HostKills:M->GuestKills;
    const int Seconds=FMath::CeilToInt(M->Seconds);
    Rect(X-180,18,360,48,Navy);
    Tri(X-196,18,X-180,18,X-180,66,Navy);
    Tri(X+196,18,X+180,18,X+180,66,Navy);
    Text(FString::Printf(TEXT("YOU    %d"),Mine),X-116,40,20,Mint);
    Text(FString::Printf(TEXT("%d:%02d"),Seconds/60,Seconds%60),X,40,28,Seconds<=20?Red:White);
    Text(FString::Printf(TEXT("%d    RIVAL"),Theirs),X+118,40,20,Red);
    Rect(X-180,62,180,4,Mint); 
    Rect(X,62,180,4,Red);
    if(P->PackFlash>0 || P->bRegenerating || P->Protection>0)
    {
        Rect(155,B-105,185,24,Navy);
        Text(P->Protection>0?TEXT("PROTECTED"):P->PackFlash>0?TEXT("HEALTH PACK"):TEXT("+ REGENERATING"),247,B-93,15,Mint);
    }
    if(M->Phase!=2)
    {
        Rect(X-285,Y-80,570,160,Navy);
        Text(M->Phase==0?TEXT("WAITING FOR RIVAL"):M->Phase==1?FString::Printf(TEXT("READY   %d"),Seconds):FString(Mine>Theirs?TEXT("VICTORY"):Mine==Theirs?TEXT("DRAW"):TEXT("DEFEAT")),X,Y-38,34,Mint);
        Text(M->Phase==0?(M->bSolo?FString(TEXT("Preparing bot duel...")):P->bGuest?TEXT("Connecting to host..."):FString::Printf(TEXT("Host IP     %s     /     UDP 7777"),*HostAddress)):M->Phase==1?FString(TEXT("FIRST TO FIVE")):FString((P->bGuest && !M->bSolo)?TEXT("Waiting for host rematch"):TEXT("[ T ]   REMATCH")),X,Y+4,20,White);
        Text(TEXT("[ ESC ]   LEAVE MATCH"),X,Y+47,16,Ice);
        return;
    }
    if(P->Hurt>0)
    {
        const float A=FVector::DotProduct(P->Incoming,P->GetActorRightVector());
        const float D=-FVector::DotProduct(P->Incoming,P->GetActorForwardVector());
        Tri(X+A*90,Y+D*90,X+A*73-D*18,Y+D*73+A*18,X+A*73+D*18,Y+D*73-A*18,C(1,.018f,.025f,FMath::Min(1.f,P->Hurt*5)));
    }
    if(P->AimBlend<.85f) for(int D:{-1,1})
    {
        Line(X+4*D,Y,X+12*D,Y,Navy,4);
        Line(X,Y+4*D,X,Y+12*D,Navy,4);
        Line(X+5*D,Y,X+11*D,Y,White);
        Line(X,Y+5*D,X,Y+11*D,White);
    }
    if(P->AimBlend>=.85f)
    {
        Rect(X-2.5f,Y-2.5f,5,5,Navy);
        Rect(X-1.5f,Y-1.5f,3,3,Mint);
    }
    else Rect(X-1,Y-1,2,2,White);
    const C Impact=P->bHead?Gold:White;
    if(P->Confirm>0)
    {
        const float L=15+P->Confirm*19;
        for(int A:{-1,1}) for(int D:{-1,1})
        {
            Line(X+A*8,Y+D*8,X+A*L,Y+D*L,Navy,5);
            Line(X+A*8,Y+D*8,X+A*L,Y+D*L,Impact,3);
        }
    }
    if(P->Feedback>0)
    {
        const float Top=Y-29-(.62f-P->Feedback)*42;
        Rect(X+29,Top-13,P->bHead?132:43,26,Navy);
        Text(FString::Printf(TEXT("%.0f"),P->LastDamage),X+50,Top,21,Impact);
        if(P->bHead) Text(TEXT("HEADSHOT"),X+113,Top,14,Gold);
        if(P->TargetHP>0 && P->LastTarget.IsValid())
        {
            FVector2D Screen;
            if(GetOwningPlayerController()->ProjectWorldLocationToScreen(P->LastTarget->GetActorLocation()+FVector(0,0,129),Screen,true))
            {
                const float Left=Screen.X/S-32,BarY=Screen.Y/S;
                Rect(Left-1,BarY-1,66,7,Navy);
                Rect(Left,BarY,64*P->TargetHP/400,5,Red);
            }
        }
    }
    if(P->KillTime>0 || P->RespawnTime>0)
    {
        Rect(X-128,Y+72,256,30,Navy);
        Text(P->RespawnTime>0?TEXT("RESPAWNED"):P->bKillHead?TEXT("HEADSHOT   /   ELIMINATED"):TEXT("ELIMINATED"),X,Y+87,17,P->bKillHead && P->RespawnTime<=0?Gold:Mint);
    }
}



