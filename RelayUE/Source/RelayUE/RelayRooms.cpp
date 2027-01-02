#include "RelayController.h"
#include "TimerManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "EOSSettings.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    // An EOS lobby ID survives even if custom settings are missing from search.
    // Length separates codes that are prefixes of other codes. Max 54 characters.
    FString SunbreakLobbyPrefix(const FString& Code)
    {
        return FString::Printf(TEXT("sb02%02d%s"), Code.Len(), *Code.ToLower());
    }
}

void ARelayController::RoomError(FString Message)
{
    bOnlineBusy = false;
    Status = MoveTemp(Message);
}

void ARelayController::OnlineRoom(int32 Action, FString Code)
{
    if (bOnlineBusy) return;
    if (Code.Len()<8 || Code.Len()>16) return RoomError(TEXT("Use 8-16 letters or digits."));
    for (TCHAR C : Code)
        if (!(C >= 'A' && C <= 'Z') && !(C >= '0' && C <= '9'))
            return RoomError(TEXT("Use A-Z and 0-9 only."));
    auto* Config = GetMutableDefault<UEOSSettings>();
    if (Config->Artifacts.IsEmpty()) return RoomError(TEXT("Missing Epic settings."));
    auto& Artifact = Config->Artifacts[0];
#if UE_BUILD_SHIPPING
    // Private test package only. This is an extractable, untrusted GameClient credential.
    if (Artifact.ClientSecret.IsEmpty())
    {
        FFileHelper::LoadFileToString(Artifact.ClientSecret,
            *FPaths::Combine(FPlatformProcess::BaseDir(), TEXT("SunbreakWindows.client")));
        Artifact.ClientSecret.TrimStartAndEndInline();
    }
#endif
    if (Artifact.ClientSecret.IsEmpty())
        Artifact.ClientSecret = FPlatformMisc::GetEnvironmentVariable(TEXT("SUNBREAK_EOS_CLIENT_SECRET"));
    if (Artifact.ClientSecret.IsEmpty()) return RoomError(TEXT("Online rooms unavailable in this build. LAN and solo are available."));
    bOnlineBusy = true;
    LoginForRoom(Action, Code, 2);
}

void ARelayController::LoginForRoom(int32 Action, FString Code, int32 RetriesLeft)
{
    auto* OSS = IOnlineSubsystem::Get(TEXT("EOS"));
    auto Identity = OSS ? OSS->GetIdentityInterface() : nullptr;
    if (!Identity) return RoomError(TEXT("Epic services unavailable."));
    if (Identity->GetLoginStatus(0)==ELoginStatus::LoggedIn) return RoomReady(Action,Code);
    Status = TEXT("Checking Epic session. If prompted, sign in in your browser and return here.");
    auto Handle = MakeShared<FDelegateHandle>();
    *Handle = Identity->AddOnLoginCompleteDelegate_Handle(0,FOnLoginCompleteDelegate::CreateWeakLambda(this,
        [this,Action,Code,Handle,RetriesLeft](int32 User,bool Ok,const FUniqueNetId&,const FString& Error)
        {
            // Unbinding destroys the lambda and its captured FString immediately.
            // Keep the callback alive until all captures have been consumed.
            FDelegateHandle Completed = *Handle;
            ON_SCOPE_EXIT { IOnlineSubsystem::Get(TEXT("EOS"))->GetIdentityInterface()->ClearOnLoginCompleteDelegate_Handle(User,Completed); };
            if (Ok) RoomReady(Action,Code);
            else if (Error.Contains(TEXT("EOS_NoConnection")))
            {
                if (!RetriesLeft)
                    return RoomError(TEXT("Cannot reach Epic. Check your connection and try again."));
                Status = TEXT("Lost connection to Epic. Retrying...");
                FTimerHandle Retry;
                GetWorldTimerManager().SetTimer(Retry, FTimerDelegate::CreateWeakLambda(this,
                    [this,Action,Code,RetriesLeft]()
                    {
                        if (Screen == 80 && Menu.IsValid()) LoginForRoom(Action,Code,RetriesLeft-1);
                        else bOnlineBusy = false;
                    }), RetriesLeft == 2 ? 2.f : 5.f, false);
            }
            else RoomError(TEXT("Sign-in failed. Check Epic app and tester access."));
        }));
    // EOS tries its stored session first, then Account Portal with the overlay disabled.
    if (!Identity->AutoLogin(0))
    {
        Identity->ClearOnLoginCompleteDelegate_Handle(0,*Handle);
        RoomError(TEXT("Epic login could not start."));
    }
}

void ARelayController::CleanupRoom()
{
    if (!IOnlineSubsystem::DoesInstanceExist(TEXT("EOS"))) return;
    auto* OSS = IOnlineSubsystem::Get(TEXT("EOS"));
    auto API = OSS ? OSS->GetSessionInterface() : nullptr;
    if (!API || !API->GetNamedSession(NAME_GameSession)) return;
    const auto State = API->GetSessionState(NAME_GameSession);
    if (State != EOnlineSessionState::Destroying && State != EOnlineSessionState::Creating)
        API->DestroySession(NAME_GameSession);
}

void ARelayController::AwaitRoomCleanup(int32 Action, FString Code, int32 Checks)
{
    if (Screen!=80 || !Menu.IsValid()) { bOnlineBusy=false; return; }
    auto API = IOnlineSubsystem::Get(TEXT("EOS"))->GetSessionInterface();
    if (!API) return RoomError(TEXT("Epic sessions unavailable."));
    if (!API->GetNamedSession(NAME_GameSession)) return RoomReady(Action,Code);
    if (!Checks) return RoomError(TEXT("Still leaving the previous room. Retry in a moment."));
    if (Checks==40 || Checks==20) CleanupRoom();
    Status = TEXT("Leaving previous room...");
    FTimerHandle Wait;
    GetWorldTimerManager().SetTimer(Wait, FTimerDelegate::CreateWeakLambda(this,[this,Action,Code,Checks]()
    {
        AwaitRoomCleanup(Action,Code,Checks-1);
    }), .25f, false);
}

void ARelayController::RoomReady(int32 Action,FString Code)
{
    if (Code.Len()<8 || Code.Len()>16) return RoomError(TEXT("Room code lost during sign-in. Enter it again."));
    auto Sessions = IOnlineSubsystem::Get(TEXT("EOS"))->GetSessionInterface();
    if (!Sessions) return RoomError(TEXT("Epic sessions unavailable."));
    if (Sessions->GetNamedSession(NAME_GameSession)) return AwaitRoomCleanup(Action,Code,40);
    const FName Key(TEXT("SUNBREAK_ROOM"));
    auto Handle = MakeShared<FDelegateHandle>();
    if (Action != 83)
    {
        Status = TEXT("Creating room...");
        FOnlineSessionSettings Settings;
        Settings.NumPublicConnections = Action==82 ? 10 : 2;
        Settings.bShouldAdvertise = true;
        Settings.bAllowJoinInProgress = true;
        Settings.bUseLobbiesIfAvailable = true;
        Settings.bUsesPresence = true;
        Settings.SessionIdOverride = SunbreakLobbyPrefix(Code) + FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();
        Settings.Set(Key, Code, EOnlineDataAdvertisementType::ViaOnlineService);
        *Handle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateWeakLambda(this,
            [this,Action,Handle](FName Name,bool Ok)
            {
                if (Name!=NAME_GameSession) return;
                FDelegateHandle Completed = *Handle;
                ON_SCOPE_EXIT { IOnlineSubsystem::Get(TEXT("EOS"))->GetSessionInterface()->ClearOnCreateSessionCompleteDelegate_Handle(Completed); };
                if (!Ok) return RoomError(TEXT("Room creation failed."));
                UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true,Action==82 ? TEXT("listen?siege") : TEXT("listen"));
            }));
        if (!Sessions->CreateSession(0,NAME_GameSession,Settings))
        {
            Sessions->ClearOnCreateSessionCompleteDelegate_Handle(*Handle);
            RoomError(TEXT("Cannot start room creation."));
        }
        return;
    }
    FindRoom(Code, 0);
}

void ARelayController::FindRoom(FString Code, int32 Attempt)
{
    if (Code.Len()<8 || Code.Len()>16) return RoomError(TEXT("Room code lost during search. Enter it again."));
    auto Sessions = IOnlineSubsystem::Get(TEXT("EOS"))->GetSessionInterface();
    auto Handle = MakeShared<FDelegateHandle>();
    const FName Key(TEXT("SUNBREAK_ROOM"));
    Status = FString::Printf(TEXT("Looking for room... %d/3"), Attempt+1);
    auto Search = MakeShared<FOnlineSessionSearch>();
    Search->MaxSearchResults = 50;
    Search->QuerySettings.Set(SEARCH_LOBBIES,true,EOnlineComparisonOp::Equals);
    // Search the bucket even if the service doesn't index custom attributes.
    if (Attempt == 1) Search->QuerySettings.Set(Key,Code,EOnlineComparisonOp::Equals);
    *Handle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateWeakLambda(this,
        [this,Handle,Search,Key,Code,Attempt](bool Ok)
        {
            auto API = IOnlineSubsystem::Get(TEXT("EOS"))->GetSessionInterface();
            FDelegateHandle Completed = *Handle;
            ON_SCOPE_EXIT { API->ClearOnFindSessionsCompleteDelegate_Handle(Completed); };
            if (Screen != 80 || !Menu.IsValid()) { bOnlineBusy=false; return; }
            FOnlineSessionSearchResult* Match = nullptr;
            const FString Prefix = SunbreakLobbyPrefix(Code);
            int32 Identified = 0;
            if (Ok)
            {
                for (auto& Candidate : Search->SearchResults)
                {
                    FString Found;
                    const FString Id = Candidate.GetSessionIdStr();
                    const bool HasField = Candidate.Session.SessionSettings.Get(Key,Found) && !Found.IsEmpty();
                    const bool Tagged = Id.StartsWith(TEXT("sb02"));
                    if (Tagged || HasField) ++Identified;
                    if (Tagged)
                    {
                        if (Id.Len()!=Prefix.Len()+32 || !Id.StartsWith(Prefix)) continue;
                    }
                    else if (!HasField || Found.TrimStartAndEnd().ToUpper()!=Code) continue;
                    if (Match) return RoomError(TEXT("Two rooms use this code. Ask the host to create a new code."));
                    Match = &Candidate;
                }
            }
            if (!Match)
            {
                if (Attempt >= 2)
                {
                    if (!Ok) return RoomError(TEXT("Epic lobby search failed. Check connection and retry."));
                    if (Search->SearchResults.IsEmpty()) return RoomError(TEXT("No rooms visible. Check host is online and using the same ZIP."));
                    if (!Identified) return RoomError(TEXT("Lobby IDs missing. Host must restart with Rooms v4 and create a new room."));
                    return RoomError(FString::Printf(TEXT("No match for %s among %d visible rooms. Check host version and code."), *Code, Identified));
                }
                FTimerHandle Retry;
                GetWorldTimerManager().SetTimer(Retry,FTimerDelegate::CreateWeakLambda(this,[this,Code,Attempt]()
                {
                    if (Screen == 80 && Menu.IsValid()) FindRoom(Code,Attempt+1);
                    else bOnlineBusy=false;
                }), Attempt==0 ? 3.f : 5.f, false);
                return;
            }
            auto& Result = *Match;
            Result.Session.SessionSettings.bUsesPresence=true;
            Result.Session.SessionSettings.bUseLobbiesIfAvailable=true;
            Status = TEXT("Joining...");
            auto JoinHandle = MakeShared<FDelegateHandle>();
            *JoinHandle = API->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateWeakLambda(this,
                [this,JoinHandle](FName Name,EOnJoinSessionCompleteResult::Type ResultType)
                {
                    if (Name!=NAME_GameSession) return;
                    auto Joined = IOnlineSubsystem::Get(TEXT("EOS"))->GetSessionInterface();
                    FDelegateHandle FinishedJoin = *JoinHandle;
                    ON_SCOPE_EXIT { Joined->ClearOnJoinSessionCompleteDelegate_Handle(FinishedJoin); };
                    FString URL;
                    if (ResultType!=EOnJoinSessionCompleteResult::Success || !Joined->GetResolvedConnectString(Name,URL))
                        return RoomError(TEXT("Unable to join. Check capacity and host."));
                    ClientTravel(URL,TRAVEL_Absolute);
                }));
            if (!API->JoinSession(0,NAME_GameSession,Result))
            {
                API->ClearOnJoinSessionCompleteDelegate_Handle(*JoinHandle);
                RoomError(TEXT("Cannot start join."));
            }
        }));
    if (!Sessions->FindSessions(0,Search))
    {
        Sessions->ClearOnFindSessionsCompleteDelegate_Handle(*Handle);
        RoomError(TEXT("Search unavailable."));
    }
}
