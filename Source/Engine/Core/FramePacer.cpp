#include "AmethystPCH.h"
#include "FramePacer.h"

#include <SDL3/SDL_timer.h>

void CFramePacer::Initialize(float TickIntervalSeconds, float RenderIntervalSeconds)
{
    m_TickIntervalNanoseconds = SecondsToNanoseconds(TickIntervalSeconds);
    m_RenderIntervalNanoseconds = SecondsToNanoseconds(RenderIntervalSeconds);

    const uint64 Now = GetNowNanoseconds();

    m_LastTickTimeNanoseconds = Now;
    m_LastRenderTimeNanoseconds = Now;
    m_StatsWindowStartNanoseconds = Now;
}

void CFramePacer::WaitForNextDeadline() const
{
    const uint64 NextDeadline = std::min(GetNextTickDueNanoseconds(), GetNextRenderDueNanoseconds());
    const uint64 Now = GetNowNanoseconds();

    // These are unsigned, so this has to be checked before subtracting.
    if (NextDeadline <= Now)
        return;

    const uint64 TimeToWait = NextDeadline - Now;
    const uint64 SpinMargin = SecondsToNanoseconds(m_SpinMarginSeconds);

    // Sleep for the bulk of the wait, leaving a margin to spin through for precision.
    if (TimeToWait > SpinMargin)
        PlatformSleepSeconds(TimeToWait - SpinMargin);

    // Spin the remainder - sleep is imprecise, this is what actually lands us on the deadline.
    while ((GetNowNanoseconds() < NextDeadline))
    {
        // Intentionally empty - busy-wait for precision.
    }
}

bool CFramePacer::IsTickDue() const
{
    return GetNowNanoseconds() - m_LastTickTimeNanoseconds >= m_TickIntervalNanoseconds;
}

bool CFramePacer::IsRenderDue() const
{
    if (bIsRenderUncapped)
        return true;

    return GetNowNanoseconds() - m_LastRenderTimeNanoseconds >= m_RenderIntervalNanoseconds;
}

void CFramePacer::OnTickExecuted()
{
    m_LastTickTimeNanoseconds = GetNowNanoseconds();

    ++m_TickCountThisSecond;

    RollStatsWindowIfDue();
}

void CFramePacer::OnRenderExecuted()
{
    m_LastRenderTimeNanoseconds = GetNowNanoseconds();

    ++m_RenderCountThisSecond;

    RollStatsWindowIfDue();
}

void CFramePacer::PlatformSleepSeconds(uint64 Nanoseconds)
{
    #ifdef AMETHYST_PLATFORM_WIN64
    // A waitable timer with high-resolution flag gives sub-millisecond sleep precision on Windows 10 1803+, unlike Sleep()'s ~15.6ms default scheduler granularity.
    static HANDLE TimerHandle = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
        TIMER_ALL_ACCESS);

    if (TimerHandle)
    {
        LARGE_INTEGER DueTime;
        DueTime.QuadPart = -static_cast<int64>(Nanoseconds / 100); // 100ns units, negative = relative

        SetWaitableTimerEx(TimerHandle, &DueTime, 0, nullptr, nullptr, nullptr, 0);
        WaitForSingleObject(TimerHandle, INFINITE);
    }
    else
    {
        // Fallback for pre-1803 systems where CREATE_WAITABLE_TIMER_HIGH_RESOLUTION isn't supported.
        Sleep(static_cast<DWORD>(Nanoseconds / 1'000'000));
    }
    #else
        #error "Missing implementation of CFramePacer::PlatformSleepSeconds for the current platform!"
    #endif
}

void CFramePacer::RollStatsWindowIfDue()
{
    const uint64 Now = GetNowNanoseconds();

    if (Now - m_StatsWindowStartNanoseconds < SDL_NS_PER_SECOND)
        return;

    m_FrameStats.TicksPerSecond = m_TickCountThisSecond;
    m_FrameStats.FramesPerSecond = m_RenderCountThisSecond;

    m_TickCountThisSecond = 0;
    m_RenderCountThisSecond = 0;
    m_StatsWindowStartNanoseconds = Now;
}

uint64 CFramePacer::GetNowNanoseconds()
{
    return SDL_GetTicksNS();
}
