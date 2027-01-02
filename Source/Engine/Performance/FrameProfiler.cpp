#include "AmethystPCH.h"
#include "FrameProfiler.h"

#include <SDL3/SDL_timer.h>

namespace
{
    float ToMilliseconds(const uint64 Nanoseconds)
    {
        return static_cast<float>(static_cast<double>(Nanoseconds) / 1'000'000.0);
    }
}

void CFrameProfiler::AddTime(const EProfilerTimer Timer, const uint64 Nanoseconds)
{
    m_Accumulated[static_cast<size_t>(Timer)] += Nanoseconds;
}

void CFrameProfiler::EndFrame()
{
    const uint64 Now = SDL_GetTicksNS();

    // The first frame after a start or discard only sets the starting point.
    if (m_LastFrameEndNs != 0)
    {
        auto& [TimersMs, FrameTimeMs] = m_History[m_NextIndex];
        FrameTimeMs = ToMilliseconds(Now - m_LastFrameEndNs);

        for (size_t Timer = 0; Timer < ProfilerTimerCount; Timer++)
            TimersMs[Timer] = ToMilliseconds(m_Accumulated[Timer]);

        m_NextIndex = (m_NextIndex + 1) % HistorySize;

        if (m_SampleCount < HistorySize)
            m_SampleCount++;
    }

    m_Accumulated.fill(0);

    m_LastFrameEndNs = Now;
}

void CFrameProfiler::DiscardFrame()
{
    m_Accumulated.fill(0);

    m_LastFrameEndNs = 0;
}

const FFrameSample& CFrameProfiler::GetSample(const uint32 Index)
{
    return m_History[(m_NextIndex + HistorySize - m_SampleCount + Index) % HistorySize];
}

CScopedProfilerTimer::CScopedProfilerTimer(const EProfilerTimer Timer)
    : m_ProfilerTimer(Timer), m_StartNs(SDL_GetTicksNS()) {}

CScopedProfilerTimer::~CScopedProfilerTimer()
{
    CFrameProfiler::AddTime(m_ProfilerTimer, SDL_GetTicksNS() - m_StartNs);
}
