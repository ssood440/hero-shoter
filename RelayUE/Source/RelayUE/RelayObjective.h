#pragma once

// Independent of Unreal so the objective can be tested without launching the editor.
struct FRelayObjective
{
    static constexpr float GoalCm = 2400.f;
    static constexpr float RadiusCm = 500.f;
    float Capture = 0.f;
    float Distance = 0.f;
    float Seconds = 180.f;
    bool bContested = false;

    bool Won() const { return Distance >= GoalCm; }
    bool Finished() const { return Seconds <= 0.f || Won(); }

    void Advance(float Dt, bool bRunnerInside, bool bDefenderInside)
    {
        if (Finished() || Dt <= 0.f) return;
        bContested = bDefenderInside && bRunnerInside;
        float Available = Dt < Seconds ? Dt : Seconds;
        Seconds -= Available;
        if (!bRunnerInside || bDefenderInside) return;
        if (Capture < 100.f)
        {
            const float Remaining = (100.f - Capture) / 20.f;
            if (Available < Remaining)
            {
                Capture += 20.f * Available;
                return;
            }
            Capture = 100.f;
            Available -= Remaining;
        }
        Distance += 220.f * Available;
        if (Distance > GoalCm) Distance = GoalCm;
    }
};
