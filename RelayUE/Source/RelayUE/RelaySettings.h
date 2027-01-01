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
};
