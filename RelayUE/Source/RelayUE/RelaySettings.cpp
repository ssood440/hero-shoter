#include "RelaySettings.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/ConfigCacheIni.h"

static const FIntPoint RelayResolutions[]={
    {1280,720},{1600,900},{1920,1080},{2560,1440}
};

FRelaySettings& FRelaySettings::Get()
{
    static FRelaySettings Settings;
    static bool bLoaded=false;
    if(!bLoaded){ Settings.Load(); bLoaded=true; }
    return Settings;
}

FIntPoint FRelaySettings::Resolution(int32 Index)
{
    return RelayResolutions[FMath::Clamp(Index,0,ResolutionCount()-1)];
}

int32 FRelaySettings::ResolutionCount(){ return UE_ARRAY_COUNT(RelayResolutions); }

const TCHAR* FRelaySettings::WindowLabel(int32 Mode)
{
    return Mode==0?TEXT("FULLSCREEN"):Mode==1?TEXT("BORDERLESS"):TEXT("WINDOWED");
}

const TCHAR* FRelaySettings::QualityLabel(int32 Level)
{
    return Level<=0?TEXT("LOW"):Level==1?TEXT("MEDIUM"):Level==2?TEXT("HIGH"):TEXT("EPIC");
}

void FRelaySettings::Load()
{
    if(!GConfig) return;
    GConfig->GetFloat(TEXT("Relay"),TEXT("MasterVolume"),MasterVolume,GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Relay"),TEXT("Muted"),bMuted,GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Relay"),TEXT("Sensitivity"),Sensitivity,GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Relay"),TEXT("InvertY"),bInvertY,GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Relay"),TEXT("FOV"),FOV,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Relay"),TEXT("ResIndex"),ResIndex,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Relay"),TEXT("WindowMode"),WindowMode,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Relay"),TEXT("Quality"),Quality,GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Relay"),TEXT("VSync"),bVSync,GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Relay"),TEXT("DisplayChosen"),bDisplayChosen,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Relay"),TEXT("XP"),XP,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Relay"),TEXT("Level"),Level,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Relay"),TEXT("Matches"),Matches,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Relay"),TEXT("Wins"),Wins,GGameUserSettingsIni);
    XP=FMath::Max(0,XP);
    Matches=FMath::Max(0,Matches);
    Wins=FMath::Max(0,Wins);
    Level=FMath::Max(1,1+XP/500);
    MasterVolume=FMath::Clamp(MasterVolume,0.f,1.f);
    Sensitivity=FMath::Clamp(Sensitivity,.2f,2.5f);
    FOV=FMath::Clamp(FOV,70.f,110.f);
    ResIndex=FMath::Clamp(ResIndex,0,ResolutionCount()-1);
    WindowMode=FMath::Clamp(WindowMode,0,2);
    Quality=FMath::Clamp(Quality,0,3);
    if(!bDisplayChosen)
    {
        ResIndex=2; WindowMode=2; bDisplayChosen=true;
        Save();
    }
}

void FRelaySettings::Save() const
{
    if(!GConfig) return;
    GConfig->SetFloat(TEXT("Relay"),TEXT("MasterVolume"),MasterVolume,GGameUserSettingsIni);
    GConfig->SetBool(TEXT("Relay"),TEXT("Muted"),bMuted,GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("Relay"),TEXT("Sensitivity"),Sensitivity,GGameUserSettingsIni);
    GConfig->SetBool(TEXT("Relay"),TEXT("InvertY"),bInvertY,GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("Relay"),TEXT("FOV"),FOV,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Relay"),TEXT("ResIndex"),ResIndex,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Relay"),TEXT("WindowMode"),WindowMode,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Relay"),TEXT("Quality"),Quality,GGameUserSettingsIni);
    GConfig->SetBool(TEXT("Relay"),TEXT("VSync"),bVSync,GGameUserSettingsIni);
    GConfig->SetBool(TEXT("Relay"),TEXT("DisplayChosen"),bDisplayChosen,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Relay"),TEXT("XP"),XP,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Relay"),TEXT("Level"),Level,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Relay"),TEXT("Matches"),Matches,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Relay"),TEXT("Wins"),Wins,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void FRelaySettings::ApplyAudio() const
{
    if(!GEngine) return;
    if(FAudioDeviceHandle Device=GEngine->GetMainAudioDevice())
        Device->SetTransientPrimaryVolume(bMuted?0.f:MasterVolume);
}

void FRelaySettings::ApplyGraphics() const
{
    UGameUserSettings* User=GEngine?GEngine->GetGameUserSettings():nullptr;
    if(!User) return;
    const FIntPoint Size=Resolution(ResIndex);
    User->SetScreenResolution(Size);
    User->SetFullscreenMode(WindowMode==0?EWindowMode::Fullscreen:WindowMode==1?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
    User->SetOverallScalabilityLevel(Quality);
    User->SetVSyncEnabled(bVSync);
    User->ApplySettings(false);
    User->SaveSettings();
}

void FRelaySettings::ApplyAll() const
{
    ApplyAudio();
    ApplyGraphics();
}

void FRelaySettings::RecordMatch(bool bWon)
{
    ++Matches;
    if (bWon) ++Wins;
    XP += bWon ? 120 : 60;
    Level = 1 + XP / 500;
    Save();
}
