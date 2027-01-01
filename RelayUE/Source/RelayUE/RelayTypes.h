#pragma once

#include "CoreMinimal.h"

enum class ERelayRole : uint8
{
	Damage,
	Flank,
	Frontline,
	Support
};

enum class ERelayFireKind : uint8
{
	Hitscan,
	Shotgun,
	Support
};

enum class ERelayAbilityKind : uint8
{
	Dash,
	Teleport,
	PulseDamage,
	PulseHeal,
	Barrier,
	SlowPulse,
	Overdrive,
	Railshot,
	BlinkStrike,
	NovaHeal,
	Bastion
};

enum class ERelayMatchKind : uint8
{
	Duel,
	Siege
};

struct FRelayWeaponDef
{
	const TCHAR* Name = TEXT("WEAPON");
	ERelayFireKind Kind = ERelayFireKind::Hitscan;
	float Damage = 26.f;
	float HeadMultiplier = 2.f;
	float Interval = 0.09f;
	int32 Magazine = 30;
	float Reload = 1.12f;
	float Range = 12000.f;
	int32 Pellets = 1;
	float Spread = 0.f;
	float Heal = 0.f;
};

struct FRelayAbilityDef
{
	const TCHAR* Name = TEXT("ABILITY");
	ERelayAbilityKind Kind = ERelayAbilityKind::Dash;
	float Cooldown = 3.f;
	float Power = 0.f;
	float Radius = 0.f;
	float Duration = 0.f;
};

struct FRelayTalentDef
{
	const TCHAR* Name = TEXT("TALENT");
	const TCHAR* Detail = TEXT("");
	float DamageMul = 1.f;
	float CooldownMul = 1.f;
	float HealthMul = 1.f;
};

struct FRelayCardDef
{
	const TCHAR* Name = TEXT("CARD");
	const TCHAR* Detail = TEXT("");
	float SpeedMul = 1.f;
	float HealMul = 1.f;
	int32 MagBonus = 0;
};

struct FRelayItemDef
{
	const TCHAR* Name = TEXT("ITEM");
	const TCHAR* Detail = TEXT("");
	int32 Cost = 200;
	float HealthBonus = 0.f;
	float DamageMul = 1.f;
	float SpeedMul = 1.f;
	bool bAntiHeal = false;
	bool bReveal = false;
};

struct FRelayHeroDef
{
	const TCHAR* Name = TEXT("HERO");
	const TCHAR* Title = TEXT("");
	ERelayRole Role = ERelayRole::Damage;
	float Health = 400.f;
	float Speed = 850.f;
	FLinearColor Tint = FLinearColor::White;
	FRelayWeaponDef Weapon;
	FRelayAbilityDef Mobility;
	FRelayAbilityDef Skill;
	FRelayAbilityDef Ultimate;
};

namespace FRelayCatalog
{
	int32 Count();
	const FRelayHeroDef& Hero(int32 Id);
	const TCHAR* RoleName(ERelayRole Role);
	int32 ClampId(int32 Id);
	int32 TalentCount();
	int32 CardCount();
	int32 ItemCount();
	const FRelayTalentDef& Talent(int32 Id);
	const FRelayCardDef& Card(int32 Id);
	const FRelayItemDef& Item(int32 Id);
}
