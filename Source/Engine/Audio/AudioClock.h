#pragma once

#include "Core/CoreTypes.h"

#include <atomic>
#include <limits>

// How far the mixer has got and when. There is one, shared by every CAudioClock.
// Publish() is called from the audio thread. Everything else belongs to the main thread.
class CAudioTimeline
{
public:
    void Publish(uint64 EngineFrames, uint64 TimestampNanoseconds);
    void Read(uint64& EngineFrames, uint64& PublishedAtNanoseconds) const;

    void SetSampleRate(uint32 SampleRate) { m_SampleRate = SampleRate; }
    void SetLatencySeconds(double Seconds) { m_LatencySeconds = Seconds; }
    void SetOffsetSeconds(double Seconds) { m_OffsetSeconds = Seconds; } // Positive if the player hears audio late.

    uint32 GetSampleRate() const { return m_SampleRate; }
    double GetLatencySeconds() const { return m_LatencySeconds; }
    double GetOffsetSeconds() const { return m_OffsetSeconds; }
private:
    // The published pair, guarded by a sequence count that is odd while it's being written.
    std::atomic<uint32> m_Sequence = 0;
    std::atomic<uint64> m_EngineFrames = 0;
    std::atomic<uint64> m_TimestampNanoseconds = 0;

    double m_LatencySeconds = 0.0;
    double m_OffsetSeconds = 0.0;

    // Audio thread only. Used to smooth out callbacks that run early or late.
    uint64 m_LastEngineFrames = 0;
    uint32 m_SampleRate = 48000;

    int64 m_SmoothedNanoseconds = 0;
};

// Turns the timeline into "what the player is hearing" for one sound.
class CAudioClock
{
public:
    explicit CAudioClock(const CAudioTimeline& Timeline)
        : m_Timeline(Timeline) {}

    CAudioClock(const CAudioClock&) = delete;
    CAudioClock& operator=(const CAudioClock&) = delete;
    CAudioClock(CAudioClock&&) = delete;
    CAudioClock& operator=(CAudioClock&&) = delete;

    void Start(uint64 AnchorFrame, double PositionSeconds, double EndSeconds);
    void Pause(uint64 StopFrame);
    void Hold(double PositionSeconds); // Stopped or seeking. Also lets the scroll time move backwards again.

    // May go backwards a little between calls, which is what judging an earlier input needs.
    double GetTimeSeconds(uint64 TimestampNanoseconds) const;

    // Never goes backwards, for scrolling notes.
    double GetScrollTimeSeconds(uint64 TimestampNanoseconds);
private:
    const CAudioTimeline& m_Timeline;

    double m_PositionSeconds = 0.0; // The position heard at the anchor, or held while stopped.
    double m_LimitSeconds = 0.0;    // The end of the sound, or where a pause lands.
    double m_ScrollFloorSeconds = std::numeric_limits<double>::lowest();

    uint64 m_AnchorFrame = 0;

    bool bIsRunning = false;
};
