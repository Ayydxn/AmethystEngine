#pragma once

#include "Core/CoreDefines.h"
#include "Core/CoreTypes.h"

struct FFrameStats
{
    uint32 FramesPerSecond = 0;
    uint32 TicksPerSecond = 0;
};

/**
 * Paces two independent, fixed-rate "tick" and "render" gates - off of a single clock, without an accumulator.
 * Neither gate advances the other; each is just "has enough time passed since this gate last fired".
 *
 * This deliberately does not know why its intervals are what they are, making it a dumb, reusable two-gate timer.
 * What this means is that a decision on why an instance may have a 240Hz tick rate, for example, belongs to the owner of the instance, not CFramePacer itself.
 *
 * Usage per loop iteration:
 *   1. Call WaitForNextDeadline() to sleep/spin until the soonest of the two gates is due.
 *   2. Call IsTickDue() / IsRenderDue() to check which gate(s) actually opened.
 *   3. Call OnTickExecuted() / OnRenderExecuted() after running the corresponding work, to advance that gate's last-fired timestamp and roll its FPS/TPS counter.
 */
class AMETHYST_API CFramePacer
{
public:
    void Initialize(float TickIntervalSeconds, float RenderIntervalSeconds);

    void SetRenderInterval(float RenderIntervalSeconds) { m_RenderIntervalNanoseconds = SecondsToNanoseconds(RenderIntervalSeconds); }
    void SetRenderUncapped(bool bIsUncapped) { bIsRenderUncapped = bIsUncapped; }
    bool IsRenderUncapped() const { return bIsRenderUncapped; }

    // Sleeps for the bulk of the time remaining until the next deadline (whichever gate is sooner), then spin-waits the last SpinMarginSeconds for precision.
    // Does nothing if a gate is already due.
    void WaitForNextDeadline() const;

    bool IsTickDue() const;
    bool IsRenderDue() const;

    // Call after actually performing the tick/render work for this iteration.
    // Advances the gate's timestamp and rolls its once-per-second FPS/TPS counter.
    void OnTickExecuted();
    void OnRenderExecuted();

    const FFrameStats& GetFrameStats() const { return m_FrameStats; }

    // Tunable: how long before a deadline WaitForNextDeadline() stops sleeping and starts
    // spinning. Sized to comfortably exceed worst-case OS sleep overshoot.
    void SetSpinMarginSeconds(float SpinMarginSeconds) { m_SpinMarginSeconds = SpinMarginSeconds; }
    float GetSpinMarginSeconds() const { return m_SpinMarginSeconds; }
private:
    static void PlatformSleepSeconds(uint64 Nanoseconds);
    static uint64 SecondsToNanoseconds(float Seconds)
    {
        // Times are kept as integer nanoseconds, so precision doesn't degrade the longer the machine has been running.
        return static_cast<uint64>(static_cast<double>(Seconds) * 1'000'000'000.0 + 0.5);
    }

    void RollStatsWindowIfDue();

    uint64 GetNextTickDueNanoseconds() const { return m_LastTickTimeNanoseconds + m_TickIntervalNanoseconds; }
    uint64 GetNextRenderDueNanoseconds() const { return bIsRenderUncapped ? GetNowNanoseconds() : m_LastRenderTimeNanoseconds + m_RenderIntervalNanoseconds; }
    static uint64 GetNowNanoseconds();
private:
    uint64 m_TickIntervalNanoseconds = 0;
    uint64 m_RenderIntervalNanoseconds = 0;
    bool bIsRenderUncapped = false;

    uint64 m_LastTickTimeNanoseconds = 0;
    uint64 m_LastRenderTimeNanoseconds = 0;

    float m_SpinMarginSeconds = 0.002f; // 2ms

    // Once-per-second FPS/TPS rolling counters, same shape as the classic "reset every 1s" approach.
    uint32 m_TickCountThisSecond = 0;
    uint32 m_RenderCountThisSecond = 0;
    uint64 m_StatsWindowStartNanoseconds = 0;

    FFrameStats m_FrameStats;
};
