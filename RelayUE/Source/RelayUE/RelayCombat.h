#pragma once

#include "CoreMinimal.h"

class ARelayRunner;

namespace RelayCombat
{
	bool SameTeam(const ARelayRunner* A, const ARelayRunner* B);
	void ChargeUltimate(ARelayRunner* Who, float Amount);
	void Heal(ARelayRunner* Source, ARelayRunner* Target, float Amount);
	void Damage(ARelayRunner* Source, ARelayRunner* Victim, float Amount, bool bCritical);
}
