#include "RelayCatalog.h"

namespace
{
	FRelayWeaponDef Rifle(const TCHAR* Name, float Damage, float Interval, int32 Mag, float Reload, float Head = 2.f)
	{
		FRelayWeaponDef W;
		W.Name = Name;
		W.Kind = ERelayFireKind::Hitscan;
		W.Damage = Damage;
		W.HeadMultiplier = Head;
		W.Interval = Interval;
		W.Magazine = Mag;
		W.Reload = Reload;
		return W;
	}

	FRelayWeaponDef Shotgun(const TCHAR* Name, float Pellet, int32 Pellets, float Interval, int32 Mag, float Reload, float Spread)
	{
		FRelayWeaponDef W = Rifle(Name, Pellet, Interval, Mag, Reload, 1.35f);
		W.Kind = ERelayFireKind::Shotgun;
		W.Pellets = Pellets;
		W.Spread = Spread;
		W.Range = 4200.f;
		return W;
	}

	FRelayWeaponDef Medic(const TCHAR* Name, float Damage, float Heal, float Interval, int32 Mag, float Reload)
	{
		FRelayWeaponDef W = Rifle(Name, Damage, Interval, Mag, Reload, 1.5f);
		W.Kind = ERelayFireKind::Support;
		W.Heal = Heal;
		return W;
	}

	FRelayAbilityDef Ability(const TCHAR* Name, ERelayAbilityKind Kind, float Cooldown, float Power, float Radius = 0.f, float Duration = 0.f)
	{
		FRelayAbilityDef A;
		A.Name = Name;
		A.Kind = Kind;
		A.Cooldown = Cooldown;
		A.Power = Power;
		A.Radius = Radius;
		A.Duration = Duration;
		return A;
	}

	const FRelayHeroDef Heroes[] = {
		{ TEXT("KITE"), TEXT("Relay gunner"), ERelayRole::Damage, 400.f, 850.f, FLinearColor(.93f,.04f,.035f),
			Rifle(TEXT("CARBINE"), 26.f, .09f, 30, 1.12f),
			Ability(TEXT("DASH"), ERelayAbilityKind::Dash, 3.f, 540.f),
			Ability(TEXT("PULSE"), ERelayAbilityKind::PulseDamage, 7.f, 95.f, 950.f),
			Ability(TEXT("OVERCHARGE"), ERelayAbilityKind::Overdrive, 0.f, .55f, 0.f, 8.f) },
		{ TEXT("ASHLAR"), TEXT("Long-range marksman"), ERelayRole::Damage, 370.f, 780.f, FLinearColor(.86f,.42f,.12f),
			Rifle(TEXT("LONGBORE"), 72.f, .82f, 8, 1.55f, 2.15f),
			Ability(TEXT("SIDESTEP"), ERelayAbilityKind::Dash, 4.f, 420.f),
			Ability(TEXT("FOCUS"), ERelayAbilityKind::Overdrive, 10.f, .45f, 0.f, 4.f),
			Ability(TEXT("RAILSHOT"), ERelayAbilityKind::Railshot, 0.f, 190.f, 0.f, 0.f) },
		{ TEXT("VESPER"), TEXT("Close-range disruptor"), ERelayRole::Flank, 350.f, 930.f, FLinearColor(.42f,.18f,.78f),
			Rifle(TEXT("NEEDLE"), 16.f, .065f, 36, 1.05f, 1.8f),
			Ability(TEXT("SURGE"), ERelayAbilityKind::Dash, 2.6f, 720.f),
			Ability(TEXT("CRIPPLE"), ERelayAbilityKind::SlowPulse, 8.f, .55f, 820.f, 2.4f),
			Ability(TEXT("PHANTOM"), ERelayAbilityKind::BlinkStrike, 0.f, 110.f, 1400.f, 0.f) },
		{ TEXT("NYX"), TEXT("Rift duelist"), ERelayRole::Flank, 330.f, 890.f, FLinearColor(.18f,.22f,.55f),
			Rifle(TEXT("SHARD"), 20.f, .08f, 24, 1.18f, 1.9f),
			Ability(TEXT("RIFTSTEP"), ERelayAbilityKind::Teleport, 5.f, 980.f),
			Ability(TEXT("NOVA"), ERelayAbilityKind::PulseDamage, 8.f, 80.f, 700.f),
			Ability(TEXT("EXECUTE"), ERelayAbilityKind::BlinkStrike, 0.f, 140.f, 1600.f, 0.f) },
		{ TEXT("KEEL"), TEXT("Barrier frontline"), ERelayRole::Frontline, 700.f, 680.f, FLinearColor(.12f,.38f,.72f),
			Shotgun(TEXT("BREAKER"), 12.f, 8, .72f, 8, 1.45f, .055f),
			Ability(TEXT("ADVANCE"), ERelayAbilityKind::Dash, 4.5f, 360.f),
			Ability(TEXT("BULWARK"), ERelayAbilityKind::Barrier, 11.f, 280.f, 0.f, 4.2f),
			Ability(TEXT("FORTRESS"), ERelayAbilityKind::Bastion, 0.f, 520.f, 0.f, 6.f) },
		{ TEXT("BRUNT"), TEXT("Aggressive brawler"), ERelayRole::Frontline, 620.f, 730.f, FLinearColor(.55f,.22f,.08f),
			Shotgun(TEXT("MAUL"), 14.f, 8, .64f, 6, 1.38f, .07f),
			Ability(TEXT("CHARGE"), ERelayAbilityKind::Dash, 3.8f, 620.f),
			Ability(TEXT("SLAM"), ERelayAbilityKind::PulseDamage, 7.5f, 120.f, 620.f),
			Ability(TEXT("RAMPAGE"), ERelayAbilityKind::Overdrive, 0.f, .5f, 0.f, 7.f) },
		{ TEXT("LUMEN"), TEXT("Direct field medic"), ERelayRole::Support, 420.f, 810.f, FLinearColor(.12f,.72f,.48f),
			Medic(TEXT("LANTERN"), 18.f, 24.f, .11f, 28, 1.2f),
			Ability(TEXT("GLIDE"), ERelayAbilityKind::Dash, 3.4f, 480.f),
			Ability(TEXT("MEND"), ERelayAbilityKind::PulseHeal, 8.f, 90.f, 900.f),
			Ability(TEXT("SANCTUARY"), ERelayAbilityKind::NovaHeal, 0.f, 180.f, 1400.f, 0.f) },
		{ TEXT("MIRA"), TEXT("Area sustain"), ERelayRole::Support, 400.f, 790.f, FLinearColor(.2f,.62f,.78f),
			Medic(TEXT("CHORUS"), 16.f, 20.f, .1f, 32, 1.16f),
			Ability(TEXT("STEP"), ERelayAbilityKind::Dash, 3.2f, 460.f),
			Ability(TEXT("WELL"), ERelayAbilityKind::PulseHeal, 9.f, 70.f, 1200.f),
			Ability(TEXT("CHORUS"), ERelayAbilityKind::NovaHeal, 0.f, 150.f, 1800.f, 0.f) },
	};
}

int32 FRelayCatalog::Count()
{
	return UE_ARRAY_COUNT(Heroes);
}

int32 FRelayCatalog::ClampId(int32 Id)
{
	return FMath::Clamp(Id, 0, Count() - 1);
}

const FRelayHeroDef& FRelayCatalog::Hero(int32 Id)
{
	return Heroes[ClampId(Id)];
}

const TCHAR* FRelayCatalog::RoleName(ERelayRole Role)
{
	switch (Role)
	{
	case ERelayRole::Flank: return TEXT("FLANK");
	case ERelayRole::Frontline: return TEXT("FRONTLINE");
	case ERelayRole::Support: return TEXT("SUPPORT");
	default: return TEXT("DAMAGE");
	}
}

namespace
{
	const FRelayTalentDef Talents[] = {
		{ TEXT("AGGRESSION"), TEXT("+12% weapon damage"), 1.12f, 1.f, 1.f },
		{ TEXT("TEMPO"), TEXT("Abilities recharge 15% faster"), 1.f, 0.85f, 1.f },
		{ TEXT("BULWARK"), TEXT("+15% maximum health"), 1.f, 1.f, 1.15f },
	};
	const FRelayCardDef Cards[] = {
		{ TEXT("MOMENTUM"), TEXT("+10% move speed"), 1.10f, 1.f, 0 },
		{ TEXT("MENDER"), TEXT("+20% healing received"), 1.f, 1.20f, 0 },
		{ TEXT("RESERVE"), TEXT("+6 magazine size"), 1.f, 1.f, 6 },
	};
	const FRelayItemDef Items[] = {
		{ TEXT("VEST"), TEXT("+80 health"), 200, 80.f, 1.f, 1.f, false, false },
		{ TEXT("EDGE"), TEXT("+10% damage"), 250, 0.f, 1.10f, 1.f, false, false },
		{ TEXT("BOOTS"), TEXT("+8% speed"), 200, 0.f, 1.f, 1.08f, false, false },
		{ TEXT("VENOM"), TEXT("Shots reduce healing"), 300, 0.f, 1.f, 1.f, true, false },
		{ TEXT("LENS"), TEXT("Reveal nearby enemies"), 250, 0.f, 1.f, 1.f, false, true },
	};
}

int32 FRelayCatalog::TalentCount() { return UE_ARRAY_COUNT(Talents); }
int32 FRelayCatalog::CardCount() { return UE_ARRAY_COUNT(Cards); }
int32 FRelayCatalog::ItemCount() { return UE_ARRAY_COUNT(Items); }
const FRelayTalentDef& FRelayCatalog::Talent(int32 Id) { return Talents[FMath::Clamp(Id, 0, TalentCount() - 1)]; }
const FRelayCardDef& FRelayCatalog::Card(int32 Id) { return Cards[FMath::Clamp(Id, 0, CardCount() - 1)]; }
const FRelayItemDef& FRelayCatalog::Item(int32 Id) { return Items[FMath::Clamp(Id, 0, ItemCount() - 1)]; }
