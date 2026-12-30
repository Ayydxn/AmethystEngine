#include "AmethystPCH.h"
#include "AudioClock.h"

#include <algorithm>

namespace
{
    // If the audio thread stalls, clocks stop here rather than running on without the audio.
    constexpr double MaxExtrapolationSeconds = 0.1;

    // How much of each callback's timing error is taken on board. Lower is steadier but slower to correct.
    constexpr double SmoothingFactor = 0.05;

    // An error this large is a real interruption rather than jitter, so the timeline jumps straight to it.
    constexpr int64 ResyncThresholdNanoseconds = 50'000'000;
}

void CAudioTimeline::Publish(const uint64 EngineFrames, const uint64 TimestampNanoseconds)
{
    // The audio itself advances evenly, so predict when this callback should have run and only move part of the way to when it did.
    const int64 Actual = static_cast<int64>(TimestampNanoseconds);
    const int64 Expected = m_SmoothedNanoseconds + static_cast<int64>(static_cast<double>(EngineFrames - m_LastEngineFrames) * 1'000'000'000.0 / m_SampleRate);
    const int64 Error = Actual - Expected;

    const bool bShouldResync = m_SmoothedNanoseconds == 0 || Error > ResyncThresholdNanoseconds || Error < -ResyncThresholdNanoseconds;

    m_SmoothedNanoseconds = bShouldResync ? Actual : Expected + static_cast<int64>(static_cast<double>(Error) * SmoothingFactor);
    m_LastEngineFrames = EngineFrames;

    const uint32 Sequence = m_Sequence.load(std::memory_order_relaxed);

    m_Sequence.store(Sequence + 1, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);

    m_EngineFrames.store(EngineFrames, std::memory_order_relaxed);
    m_TimestampNanoseconds.store(static_cast<uint64>(m_SmoothedNanoseconds), std::memory_order_relaxed);

    m_Sequence.store(Sequence + 2, std::memory_order_release);
}

void CAudioTimeline::Read(uint64& EngineFrames, uint64& PublishedAtNanoseconds) const
{
    uint32 Sequence;

    do
    {
        Sequence = m_Sequence.load(std::memory_order_acquire);
        EngineFrames = m_EngineFrames.load(std::memory_order_relaxed);
        PublishedAtNanoseconds = m_TimestampNanoseconds.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
    }
    while ((Sequence & 1) != 0 || Sequence != m_Sequence.load(std::memory_order_relaxed));
}

void CAudioClock::Start(const uint64 AnchorFrame, const double PositionSeconds, const double EndSeconds)
{
    m_AnchorFrame = AnchorFrame;
    m_PositionSeconds = PositionSeconds;
    m_LimitSeconds = EndSeconds;
    bIsRunning = true;
}

void CAudioClock::Pause(const uint64 StopFrame)
{
    if (!bIsRunning)
        return;

    // Audio keeps playing until the stop frame, so the clock keeps running until it gets there.
    const uint64 PlayedFrames = StopFrame > m_AnchorFrame ? StopFrame - m_AnchorFrame : 0;

    m_LimitSeconds = std::min(m_LimitSeconds, m_PositionSeconds + static_cast<double>(PlayedFrames) / m_Timeline.GetSampleRate());
}

void CAudioClock::Hold(const double PositionSeconds)
{
    m_PositionSeconds = PositionSeconds;
    bIsRunning = false;
    m_ScrollFloorSeconds = std::numeric_limits<double>::lowest();
}

double CAudioClock::GetTimeSeconds(const uint64 TimestampNanoseconds) const
{
    if (!bIsRunning)
        return m_PositionSeconds - m_Timeline.GetOffsetSeconds();

    uint64 EngineFrames = 0;
    uint64 PublishedAt = 0;
    m_Timeline.Read(EngineFrames, PublishedAt);

    const double SincePublish = PublishedAt == 0 ? 0.0 :
        std::min(static_cast<double>(static_cast<int64>(TimestampNanoseconds) - static_cast<int64>(PublishedAt)) / 1'000'000'000.0, MaxExtrapolationSeconds);

    const double SinceAnchor = (static_cast<double>(EngineFrames) - static_cast<double>(m_AnchorFrame)) / m_Timeline.GetSampleRate();
    const double Heard = m_PositionSeconds + SinceAnchor + SincePublish - m_Timeline.GetLatencySeconds();

    return std::min(Heard, m_LimitSeconds) - m_Timeline.GetOffsetSeconds();
}

double CAudioClock::GetScrollTimeSeconds(const uint64 TimestampNanoseconds)
{
    m_ScrollFloorSeconds = std::max(m_ScrollFloorSeconds, GetTimeSeconds(TimestampNanoseconds));

    return m_ScrollFloorSeconds;
}
