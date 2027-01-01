#pragma once

#include "CoreMinimal.h"

struct FRelaySettings
{
    float MasterVolume=1.f;
    bool bMuted=false;
    float Sensitivity=1.f;
    bool bInvertY=false;
    float FOV=103.f;
    int32 ResIndex=2;
    int32 WindowMode=2;
    int32 Quality=2;
    bool bVSync=false;
    bool bDisplayChosen=false;
    int32 XP=0;
    int32 Level=1;
    int32 Matches=0;
    int32 Wins=0;

    static FRelaySettings& Get();
    static FIntPoint Resolution(int32 Index);
    static int32 ResolutionCount();
    static const TCHAR* WindowLabel(int32 Mode);
    static const TCHAR* QualityLabel(int32 Level);

    void Load();
    void Save() const;
    void ApplyAudio() const;
    void ApplyGraphics() const;
    void ApplyAll() const;
    void RecordMatch(bool bWon);
};
