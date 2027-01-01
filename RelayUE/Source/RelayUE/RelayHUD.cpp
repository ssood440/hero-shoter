#include "RelayHUD.h"
#include "RelayRunner.h"
#include "RelayGameState.h"
#include "RelayCatalog.h"
#include "RelayObjective.h"
#include "RelayController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"

void ARelayHUD::BeginPlay()
{
	Super::BeginPlay();
	bool All = false;
	if (auto* Net = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		HostAddress = Net->GetLocalHostAddr(*GLog, All)->ToString(false);
	if (auto* Base = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto")))
	{
		DisplayFont = DuplicateObject<UFont>(Base, this);
		DisplayFont->LegacyFontSize = 32;
		DisplayFont->LegacyFontName = TEXT("Bold");
	}
}

void ARelayHUD::DrawHUD()
{
	Super::DrawHUD();
	auto* P = Cast<ARelayRunner>(GetOwningPawn());
	auto* M = GetWorld()->GetGameState<ARelayState>();
	if (!P || !M || !Canvas) return;
	if (GetNetMode() == NM_Standalone && !M->bSolo) return;

	const float S = FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 720.f);
	if (S <= 0) return;
	const float W = Canvas->SizeX / S, H = Canvas->SizeY / S, X = W / 2, Y = H / 2, B = H - 30;
	using C = FLinearColor;
	const C Navy(.004f, .012f, .029f, .92f), Steel(.035f, .081f, .123f), Ice(.56f, .78f, .9f),
		Mint(.025f, 1, .78f), Gold(1, .57f, .045f), Red(1, .067f, .09f), White = C::White;
	auto Line = [&](float A, float D, float E, float F, C Tint, float Thick = 2)
	{
		DrawLine(A * S, D * S, E * S, F * S, Tint, Thick * S);
	};
	auto Rect = [&](float A, float D, float Width, float Height, C Tint)
	{
		if (Width > 0 && Height > 0) DrawRect(Tint, A * S, D * S, Width * S, Height * S);
	};
	auto Tri = [&](float A, float D, float E, float F, float G, float J, C Tint)
	{
		FCanvasUVTri T{};
		T.V0_Pos = FVector2D(A * S, D * S);
		T.V1_Pos = FVector2D(E * S, F * S);
		T.V2_Pos = FVector2D(G * S, J * S);
		T.V0_Color = T.V1_Color = T.V2_Color = Tint;
		Canvas->K2_DrawTriangle(nullptr, {T});
	};
	auto Text = [&](FString Str, float A, float D, float Size, C Tint, float Align = .5f)
	{
		UFont* Font = DisplayFont ? DisplayFont.Get() : GEngine->GetLargeFont();
		float TW = 0, TH = 0;
		GetTextSize(Str, TW, TH, Font, 1);
		const float K = S * Size / FMath::Max(TH, 1.f);
		DrawText(Str, Tint, A * S - TW * K * Align, D * S - TH * K * .5f, Font, K);
	};

	const FRelayHeroDef& Hero = P->Def();
	const float LifePct = P->MaxHealth > 0.f ? P->Health / P->MaxHealth : 0.f;
	const bool bLow = LifePct <= .3f;
	const C Life = bLow ? Red : Mint;
	if (bLow || P->Hurt > 0)
	{
		const float Glow = FMath::Max(P->Hurt * 1.6f, bLow ? .29f + .1f * FMath::Sin(GetWorld()->GetTimeSeconds() * 6) : 0.f);
		for (int I = 0; I < 16; ++I)
		{
			const C Rim(1, .007f, .012f, Glow * FMath::Square(1 - I / 16.f));
			Rect(I * 4, 0, 4, H, Rim); Rect(W - 4 - I * 4, 0, 4, H, Rim);
			Rect(0, I * 2, W, 2, Rim); Rect(0, H - 2 - I * 2, W, 2, Rim);
		}
	}

	Rect(32, B - 78, 308, 78, Navy);
	Tri(340, B - 78, 364, B - 78, 340, B, Navy);
	Rect(32, B - 78, 4, 78, Life);
	Text(Hero.Name, 50, B - 56, 20, White, 0);
	Text(FString::FromInt(FMath::CeilToInt(P->Health)), 265, B - 56, 34, Life, 1);
	Text(FString::Printf(TEXT("/ %d"), FMath::RoundToInt(P->MaxHealth)), 274, B - 54, 17, Ice, 0);
	for (int I = 0; I < 10; ++I)
	{
		Rect(114 + I * 22, B - 30, 20, 15, Steel);
		Rect(114 + I * 22, B - 30, 20 * FMath::Clamp(LifePct * 10.f - I, 0.f, 1.f), 15, Life);
	}
	Rect(32, B - 105, 150, 24, Navy);
	Text(FString::Printf(TEXT("%02d ELIMS  %d CR"), P->Kills, P->Credits), 107, B - 93, 14, White);
	if (P->Barrier > 0.f) Text(FString::Printf(TEXT("BARRIER  %.0f"), P->Barrier), 250, B - 93, 14, Ice, 0);
	if (bLow) Text(TEXT("LOW HEALTH"), X, Y + 115, 19, Red);

	auto Ability = [&](float A, float CD, float Max, const TCHAR* Name, const TCHAR* Key)
	{
		const C Accent = CD > 0 ? Ice : Mint;
		Rect(A - 52, B - 83, 104, 83, Navy);
		Rect(A - 52, B - 83, 104 * (Max > 0.f ? 1.f - CD / Max : 1.f), 4, Accent);
		if (CD > 0) Text(FString::Printf(TEXT("%.1f"), CD), A, B - 54, 28, White);
		else Text(Name, A, B - 54, 13, Mint);
		Text(Name, A, B - 29, 12, White);
		Rect(A - 24, B - 17, 48, 20, Accent);
		Text(Key, A, B - 7, 14, Navy);
	};
	Ability(X - 120, P->MobilityCD, Hero.Mobility.Cooldown * P->CooldownMul, Hero.Mobility.Name, TEXT("SHIFT"));
	Ability(X, P->SkillCD, Hero.Skill.Cooldown * P->CooldownMul, Hero.Skill.Name, TEXT("E"));
	{
		const C Accent = P->UltCharge >= 100.f ? Mint : Ice;
		Rect(X + 68, B - 83, 104, 83, Navy);
		Rect(X + 68, B - 83, 104 * (P->UltCharge / 100.f), 4, Accent);
		Text(P->UltCharge >= 100.f ? Hero.Ultimate.Name : *FString::Printf(TEXT("%.0f%%"), P->UltCharge), X + 120, B - 54, 16, P->UltCharge >= 100.f ? Mint : White);
		Text(Hero.Ultimate.Name, X + 120, B - 29, 12, White);
		Rect(X + 96, B - 17, 48, 20, Accent);
		Text(TEXT("Q"), X + 120, B - 7, 14, Navy);
	}

	const float R = W - 32;
	const bool Reloading = P->ReloadTime > 0;
	const C AmmoColor = P->Ammo <= FMath::Max(2, P->MagSize() / 5) ? Gold : White;
	Rect(R - 260, B - 78, 260, 78, Navy);
	Tri(R - 284, B - 78, R - 260, B - 78, R - 260, B, Navy);
	Rect(R - 4, B - 78, 4, 78, AmmoColor);
	const int32 Mag = P->MagSize();
	Text(Hero.Weapon.Name, R - 246, B - 56, 17, White, 0);
	Text(Reloading ? TEXT("RELOADING") : P->Ammo <= 6 ? TEXT("[ R ]  RELOAD") : TEXT("PRIMARY FIRE"), R - 246, B - 35, 14, Reloading || P->Ammo <= 6 ? Gold : Ice, 0);
	Text(FString::Printf(TEXT("%02d"), P->Ammo), R - 74, B - 48, 44, AmmoColor, 1);
	Text(FString::Printf(TEXT("/ %d"), Mag), R - 66, B - 43, 20, Ice, 0);
	if (Reloading)
	{
		Rect(X - 55, Y + 52, 110, 6, Navy);
		Rect(X - 55, Y + 52, 110 * (1 - P->ReloadTime / FMath::Max(.01f, Hero.Weapon.Reload)), 6, Gold);
	}

	const int Mine = P->bGuest ? M->GuestKills : M->HostKills;
	const int Theirs = P->bGuest ? M->HostKills : M->GuestKills;
	const int Seconds = FMath::CeilToInt(M->Seconds);
	Rect(X - 180, 18, 360, 48, Navy);
	Tri(X - 196, 18, X - 180, 18, X - 180, 66, Navy);
	Tri(X + 196, 18, X + 180, 18, X + 180, 66, Navy);
	if (M->bSiege)
	{
		const bool Attack = !P->bGuest;
		Text(Attack ? TEXT("ATTACK") : TEXT("DEFEND"), X - 116, 40, 18, Mint);
		Text(FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60), X, 40, 28, Seconds <= 20 ? Red : White);
		Text(M->Capture < 100.f ? FString::Printf(TEXT("CAP %.0f%%"), M->Capture) : FString::Printf(TEXT("%.0f m"), M->Payload / 100.f), X + 118, 40, 18, Gold);
		Rect(X - 180, 62, 360 * (M->Capture < 100.f ? M->Capture / 100.f : M->Payload / FRelayObjective::GoalCm), 4, Gold);
		if (M->bContested) Text(TEXT("CONTESTED"), X, 78, 14, Red);
	}
	else
	{
		Text(FString::Printf(TEXT("YOU    %d"), Mine), X - 116, 40, 20, Mint);
		Text(FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60), X, 40, 28, Seconds <= 20 ? Red : White);
		Text(FString::Printf(TEXT("%d    RIVAL"), Theirs), X + 118, 40, 20, Red);
		Rect(X - 180, 62, 180, 4, Mint);
		Rect(X, 62, 180, 4, Red);
	}

	if (P->PackFlash > 0 || P->bRegenerating || P->Protection > 0 || P->SlowTime > 0 || P->AntiHealTime > 0)
	{
		Rect(190, B - 105, 185, 24, Navy);
		Text(P->Protection > 0 ? TEXT("PROTECTED") : P->AntiHealTime > 0 ? TEXT("ANTI-HEAL") : P->SlowTime > 0 ? TEXT("SLOWED") : P->PackFlash > 0 ? TEXT("HEALTH PACK") : TEXT("+ REGENERATING"), 282, B - 93, 15, P->AntiHealTime > 0 ? Gold : Mint);
	}
	Text(TEXT("TAB  SCORE     B  SHOP"), X, B - 8, 12, Ice);

	if (P->bReveal && M->Phase == 2)
	{
		for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		{
			if (*It == P || It->Team == P->Team || It->Health <= 0.f || P->GetDistanceTo(*It) > 4500.f) continue;
			FVector2D Screen;
			if (GetOwningPlayerController()->ProjectWorldLocationToScreen(It->GetActorLocation() + FVector(0, 0, 120), Screen, true))
			{
				Text(It->Def().Name, Screen.X / S, Screen.Y / S, 14, Gold);
			}
		}
	}

	if (M->Phase == 0 || !P->bHeroLocked)
	{
		Rect(X - 430, Y - 250, 860, 500, Navy);
		Text(TEXT("SELECT LOADOUT"), X, Y - 220, 28, Mint);
		Text(TEXT("1-8 hero     click talent and cards     F lock"), X, Y - 188, 16, Ice);
		for (int32 I = 0; I < FRelayCatalog::Count(); ++I)
		{
			const FRelayHeroDef& Pick = FRelayCatalog::Hero(I);
			const float Col = float(I % 4);
			const float Row = float(I / 4);
			const float Left = X - 400 + Col * 200;
			const float Top = Y - 160 + Row * 90;
			const bool Chosen = P->HeroId == I;
			Rect(Left, Top, 188, 80, Chosen ? Steel : Navy);
			Rect(Left, Top, 188, 4, Chosen ? Mint : Ice);
			Text(FString::Printf(TEXT("%d"), I + 1), Left + 16, Top + 22, 16, Gold, 0);
			Text(Pick.Name, Left + 40, Top + 22, 18, White, 0);
			Text(FRelayCatalog::RoleName(Pick.Role), Left + 16, Top + 50, 13, Ice, 0);
		}
		for (int32 I = 0; I < FRelayCatalog::TalentCount(); ++I)
		{
			const FRelayTalentDef& Talent = FRelayCatalog::Talent(I);
			const float Left = X - 400 + I * 270;
			const float Top = Y + 30;
			const bool Chosen = P->TalentId == I;
			Rect(Left, Top, 250, 54, Chosen ? Steel : Navy);
			Rect(Left, Top, 250, 4, Chosen ? Mint : Ice);
			Text(Talent.Name, Left + 125, Top + 20, 14, White);
			Text(Talent.Detail, Left + 125, Top + 38, 11, Ice);
			AddHitBox(FVector2D(Left * S, Top * S), FVector2D(250 * S, 54 * S), FName(*FString::Printf(TEXT("Talent%d"), I)), true);
		}
		for (int32 I = 0; I < FRelayCatalog::CardCount(); ++I)
		{
			const FRelayCardDef& Card = FRelayCatalog::Card(I);
			const float Left = X - 400 + I * 270;
			const float Top = Y + 94;
			const bool Chosen = (P->CardMask & (1 << I)) != 0;
			Rect(Left, Top, 250, 54, Chosen ? Steel : Navy);
			Rect(Left, Top, 250, 4, Chosen ? Gold : Ice);
			Text(Card.Name, Left + 125, Top + 20, 14, White);
			Text(Card.Detail, Left + 125, Top + 38, 11, Ice);
			AddHitBox(FVector2D(Left * S, Top * S), FVector2D(250 * S, 54 * S), FName(*FString::Printf(TEXT("Card%d"), I)), true);
		}
		Text(P->bHeroLocked ? TEXT("LOCKED    WAITING FOR TEAMS") : FString::Printf(TEXT("%s    %s"), Hero.Name, Hero.Title), X, Y + 170, 16, White);
		for (int32 I = 0; I < FRelayCatalog::Count(); ++I)
		{
			const float Col = float(I % 4);
			const float Row = float(I / 4);
			AddHitBox(FVector2D((X - 400 + Col * 200) * S, (Y - 160 + Row * 90) * S), FVector2D(188 * S, 80 * S), FName(*FString::Printf(TEXT("Hero%d"), I)), true);
		}
		AddHitBox(FVector2D((X - 90) * S, (Y + 196) * S), FVector2D(180 * S, 28 * S), FName(TEXT("LockHero")), true);
		if (!P->bHeroLocked)
		{
			Rect(X - 90, Y + 196, 180, 28, Mint);
			Text(TEXT("LOCK HERO"), X, Y + 210, 14, Navy);
		}
		return;
	}

	if (M->Phase != 2)
	{
		Rect(X - 285, Y - 80, 570, 160, Navy);
		FString Title = TEXT("WAITING FOR TEAMS");
		if (M->Phase == 1) Title = FString::Printf(TEXT("READY   %d"), Seconds);
		else if (M->bSiege) Title = M->bAttackersWon == !P->bGuest ? TEXT("VICTORY") : TEXT("DEFEAT");
		else Title = Mine > Theirs ? TEXT("VICTORY") : Mine == Theirs ? TEXT("DRAW") : TEXT("DEFEAT");
		Text(Title, X, Y - 38, 34, Mint);
		FString Sub;
		if (M->Phase == 1) Sub = M->bSiege ? TEXT("CAPTURE THEN ESCORT") : TEXT("FIRST TO FIVE");
		else Sub = (P->bGuest && !M->bSolo) ? TEXT("Waiting for host rematch") : TEXT("[ T ]   REMATCH");
		Text(Sub, X, Y + 4, 20, White);
		Text(TEXT("[ ESC ]   LEAVE MATCH     [ TAB ]  SCORE"), X, Y + 47, 16, Ice);
		if (P->bScoreboard)
		{
			Rect(X - 320, Y + 90, 640, 220, Navy);
			Text(TEXT("SCORE"), X, Y + 112, 18, Mint);
			int32 Row = 0;
			for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
			{
				if (!It->GetController()) continue;
				const float BoardY = Y + 140 + Row * 22;
				Text(FString::Printf(TEXT("%s  %s   %d / %d"), It->Team ? TEXT("DEF") : TEXT("ATK"), It->Def().Name, It->Kills, It->Deaths), X, BoardY, 14, It->Team == P->Team ? Mint : White);
				++Row;
				if (Row >= 8) break;
			}
		}
		return;
	}

	if (P->Hurt > 0)
	{
		const float A = FVector::DotProduct(P->Incoming, P->GetActorRightVector());
		const float D = -FVector::DotProduct(P->Incoming, P->GetActorForwardVector());
		Tri(X + A * 90, Y + D * 90, X + A * 73 - D * 18, Y + D * 73 + A * 18, X + A * 73 + D * 18, Y + D * 73 - A * 18, C(1, .018f, .025f, FMath::Min(1.f, P->Hurt * 5)));
	}
	if (P->AimBlend < .85f) for (int D : {-1, 1})
	{
		Line(X + 4 * D, Y, X + 12 * D, Y, Navy, 4);
		Line(X, Y + 4 * D, X, Y + 12 * D, Navy, 4);
		Line(X + 5 * D, Y, X + 11 * D, Y, White);
		Line(X, Y + 5 * D, X, Y + 11 * D, White);
	}
	if (P->AimBlend >= .85f)
	{
		Rect(X - 2.5f, Y - 2.5f, 5, 5, Navy);
		Rect(X - 1.5f, Y - 1.5f, 3, 3, Mint);
	}
	else Rect(X - 1, Y - 1, 2, 2, White);
	const C Impact = P->bHead ? Gold : White;
	if (P->Confirm > 0)
	{
		const float L = 15 + P->Confirm * 19;
		for (int A : {-1, 1}) for (int D : {-1, 1})
		{
			Line(X + A * 8, Y + D * 8, X + A * L, Y + D * L, Navy, 5);
			Line(X + A * 8, Y + D * 8, X + A * L, Y + D * L, Impact, 3);
		}
	}
	if (P->Feedback > 0)
	{
		const float Top = Y - 29 - (.62f - P->Feedback) * 42;
		Rect(X + 29, Top - 13, P->bHead ? 132 : 43, 26, Navy);
		Text(FString::Printf(TEXT("%.0f"), P->LastDamage), X + 50, Top, 21, Impact);
		if (P->bHead) Text(TEXT("HEADSHOT"), X + 113, Top, 14, Gold);
		if (P->TargetHP > 0 && P->LastTarget.IsValid())
		{
			FVector2D Screen;
			if (GetOwningPlayerController()->ProjectWorldLocationToScreen(P->LastTarget->GetActorLocation() + FVector(0, 0, 129), Screen, true))
			{
				const float Left = Screen.X / S - 32, BarY = Screen.Y / S;
				Rect(Left - 1, BarY - 1, 66, 7, Navy);
				Rect(Left, BarY, 64 * P->TargetHP / FMath::Max(1.f, Cast<ARelayRunner>(P->LastTarget.Get()) ? Cast<ARelayRunner>(P->LastTarget.Get())->MaxHealth : 400.f), 5, Red);
			}
		}
	}
	if (P->KillTime > 0 || P->RespawnTime > 0)
	{
		Rect(X - 128, Y + 72, 256, 30, Navy);
		Text(P->RespawnTime > 0 ? TEXT("RESPAWNED") : P->bKillHead ? TEXT("HEADSHOT   /   ELIMINATED") : TEXT("ELIMINATED"), X, Y + 87, 17, P->bKillHead && P->RespawnTime <= 0 ? Gold : Mint);
	}

	if (P->bShopOpen)
	{
		Rect(X - 280, Y - 200, 560, 400, Navy);
		Text(TEXT("SHOP"), X, Y - 168, 26, Mint);
		Text(FString::Printf(TEXT("%d CREDITS"), P->Credits), X, Y - 136, 16, Gold);
		for (int32 I = 0; I < FRelayCatalog::ItemCount(); ++I)
		{
			const FRelayItemDef& Item = FRelayCatalog::Item(I);
			const float Top = Y - 104 + I * 52;
			const bool Owned = (P->ItemMask & (1 << I)) != 0;
			Rect(X - 250, Top, 500, 46, Owned ? Steel : Navy);
			Text(Item.Name, X - 230, Top + 16, 16, White, 0);
			Text(Item.Detail, X - 230, Top + 34, 12, Ice, 0);
			Text(Owned ? TEXT("OWNED") : FString::Printf(TEXT("%d"), Item.Cost), X + 200, Top + 23, 16, Owned ? Mint : Gold, 1);
			AddHitBox(FVector2D((X - 250) * S, Top * S), FVector2D(500 * S, 46 * S), FName(*FString::Printf(TEXT("Item%d"), I)), true);
		}
		Text(TEXT("B  CLOSE"), X, Y + 170, 14, Ice);
	}

	if (P->bScoreboard)
	{
		Rect(X - 320, 90, 640, 250, Navy);
		Text(TEXT("SCORE"), X, 112, 20, Mint);
		int32 Row = 0;
		for (TActorIterator<ARelayRunner> It(GetWorld()); It; ++It)
		{
			if (!It->GetController()) continue;
			const float BoardY = 140 + Row * 22;
			Text(FString::Printf(TEXT("%s  %s   %d / %d   %d"), It->Team ? TEXT("BLUE") : TEXT("GOLD"), It->Def().Name, It->Kills, It->Deaths, It->Credits), X, BoardY, 15, It->Team == P->Team ? Mint : White);
			++Row;
			if (Row >= 10) break;
		}
	}
}

void ARelayHUD::NotifyHitBoxClick(FName BoxName)
{
	Super::NotifyHitBoxClick(BoxName);
	auto* P = Cast<ARelayRunner>(GetOwningPawn());
	if (!P) return;
	const FString Name = BoxName.ToString();
	if (Name.StartsWith(TEXT("Item")))
	{
		P->ServerBuyItem(uint8(FCString::Atoi(*Name.Mid(4))));
		return;
	}
	if (P->bHeroLocked) return;
	if (Name == TEXT("LockHero")) P->ServerSelectHero(P->HeroId, true);
	else if (Name.StartsWith(TEXT("Hero"))) P->ServerSelectHero(uint8(FCString::Atoi(*Name.Mid(4))), false);
	else if (Name.StartsWith(TEXT("Talent"))) P->ServerSelectTalent(uint8(FCString::Atoi(*Name.Mid(6))));
	else if (Name.StartsWith(TEXT("Card"))) P->ServerToggleCard(uint8(FCString::Atoi(*Name.Mid(4))));
}
