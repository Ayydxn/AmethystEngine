#pragma once

#include "Core/CoreDefines.h"
#include "Core/CoreTypes.h"
#include "Debug/Profiler.h"

#include <array>

enum class EProfilerTimer : uint8
{
    GameTick,
    RenderCommandRecording,
    AudioTick,
    FenceWait,
    Present,
    ImmediateSubmit, // Can overlap with other timers, since an upload can happen inside any of them.

    Count
};

constexpr size_t ProfilerTimerCount = static_cast<size_t>(EProfilerTimer::Count);

struct FFrameSample
{
    std::array<float, ProfilerTimerCount> TimersMs = {};

    float FrameTimeMs = 0.0f;
};

// Collects CPU timings for each presented frame into a ring buffer. A "frame" runs from one present to the next, so it can cover several loop iterations and ticks.
// This must be ONLY be used on the main thread.
class AMETHYST_API CFrameProfiler
{
public:
    static constexpr uint32 HistorySize = 4096;

    static void AddTime(EProfilerTimer Timer, uint64 Nanoseconds);
    static void EndFrame();

    // Throws away the frame in progress. Use it when nothing is being presented, so the gap isn't recorded as one huge frame.
    static void DiscardFrame();

    // Index 0 is the oldest sample.
    static const FFrameSample& GetSample(uint32 Index);
    static uint32 GetSampleCount() { return m_SampleCount; }
private:
    inline static std::array<FFrameSample, HistorySize> m_History = {};
    inline static std::array<uint64, ProfilerTimerCount> m_Accumulated = {};

    inline static uint64 m_LastFrameEndNs = 0;
    inline static uint32 m_NextIndex = 0;
    inline static uint32 m_SampleCount = 0;
};

class AMETHYST_API CScopedProfilerTimer
{
public:
    explicit CScopedProfilerTimer(EProfilerTimer ProfilerTimer);
    ~CScopedProfilerTimer();

    CScopedProfilerTimer(const CScopedProfilerTimer&) = delete;
    CScopedProfilerTimer& operator=(const CScopedProfilerTimer&) = delete;
private:
    EProfilerTimer m_ProfilerTimer;

    uint64 m_StartNs;
};

// Times the rest of the current block for both the stats window and Tracy.
// Like how Tracy's ZoneScoped works, only one scope from this macro can be declared per block.
#define AMETHYST_PROFILE_TIMED_SCOPE(Timer) \
    const CScopedProfilerTimer ProfilerTimer_##Timer(EProfilerTimer::Timer); \
    AMETHYST_PROFILE_SCOPE(#Timer)
