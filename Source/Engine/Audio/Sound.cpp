#include "AmethystPCH.h"
#include "Sound.h"
#include "AudioMixer.h"
#include "Asset/AudioImporter.h"
#include "Core/Logging/Logging.h"

#include <algorithm>
#include <limits>

/*-------------------*/
/* -- FSoundState -- */
/*-------------------*/

FSoundState::FSoundState(FAudioMixer* ActiveMixer, std::vector<FSoundComponent> SoundComponents)
    : Components(std::move(SoundComponents)), Mixer(ActiveMixer)
{
    const bool bAreAllComponentsPlayable = Mixer && !Components.empty() && std::ranges::all_of(Components, [this](const FSoundComponent& Component)
    {
        return Component.Category < EAudioCategory::Count && Mixer->CanPlay(Component.AudioData);
    });

    if (!bAreAllComponentsPlayable)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Failed to create a sound! Either the audio engine isn't running or a component can't be played.");

        Mixer = nullptr;

        return;
    }

    for (FSoundComponent& Component : Components)
    {
        Component.Volume = std::max(Component.Volume, 0.0f);
        LengthFrames = std::max(LengthFrames, Component.AudioData->FrameCount);
    }

    Voices = std::vector<FVoice>(Components.size()); // Never resized: a playing voice can't move.
    Clock = std::make_unique<CAudioClock>(Mixer->Timeline);

    Mixer->Sounds.push_back(this);
}

FSoundState::~FSoundState()
{
    if (!Mixer)
        return;

    ReleaseVoices();

    std::erase(Mixer->Sounds, this);
}

// Music and voices start a little ahead, so every component begins on the same frame and the clock knows which.
// Lone sound effects start at once.
uint64 FSoundState::GetLeadFrames() const
{
    if (Components.size() == 1 && Components.front().Category == EAudioCategory::SoundEffects)
        return 0;

    return std::max<uint64>(Mixer->GetSampleRate() / 20, Mixer->GetLatencyFrames());
}

uint64 FSoundState::GetFrameAt(uint64 EngineFrame) const
{
    if (State != ESoundState::Playing || EngineFrame <= AnchorFrame)
        return PositionFrames;

    const uint64 Frame = PositionFrames + (EngineFrame - AnchorFrame);

    return bIsLooping ? Frame % LengthFrames : std::min(Frame, LengthFrames);
}

double FSoundState::ToSeconds(uint64 Frames) const
{
    return static_cast<double>(Frames) / Components.front().AudioData->SampleRate;
}

double FSoundState::Wrap(double Seconds) const
{
    const double Duration = ToSeconds(LengthFrames);

    return bIsLooping && Seconds >= Duration ? std::fmod(Seconds, Duration) : Seconds;
}

void FSoundState::StartClock() const
{
    Clock->Start(AnchorFrame, ToSeconds(PositionFrames), bIsLooping ? std::numeric_limits<double>::max() : ToSeconds(LengthFrames));
}

// Voices are fresh every time. Seeking one the mixer may still be reading could leave a component out of step.
void FSoundState::Start(uint64 FromFrame)
{
    ReleaseVoices();

    PositionFrames = FromFrame;
    AnchorFrame = Mixer->GetTimeFrames() + GetLeadFrames();
    State = ESoundState::Playing;

    StartClock();

    for (size_t Index = 0; Index < Components.size(); Index++)
    {
        const FSoundComponent& Component = Components[Index];
        FVoice& Voice = Voices[Index];

        // A shorter component that has already ended just stays silent.
        if (FromFrame >= Component.AudioData->FrameCount || !Mixer->CreateVoice(Voice, Component.AudioData, Component.Category, FromFrame))
            continue;

        ma_sound_set_volume(&Voice.Sound, Volume * Component.Volume);
        ma_sound_set_looping(&Voice.Sound, bIsLooping);
        ma_sound_set_start_time_in_pcm_frames(&Voice.Sound, AnchorFrame);
        ma_sound_start(&Voice.Sound);
    }
}

void FSoundState::ReleaseVoices()
{
    for (FVoice& Voice : Voices)
        Voice.Release();
}

void FSoundState::Stop()
{
    ReleaseVoices();

    State = ESoundState::Stopped;
    PositionFrames = 0;

    Clock->Hold(0.0);
}

void FSoundState::Refresh()
{
    if (!Mixer || State != ESoundState::Playing || bIsLooping)
        return;

    // Played out once the last frame has been mixed and has had time to reach the player.
    if (Mixer->GetTimeFrames() < AnchorFrame + (LengthFrames - PositionFrames) + Mixer->GetLatencyFrames())
        return;

    Stop();

    Clock->Hold(ToSeconds(LengthFrames)); // Until it's played again, the time reads as the end.
}

void FSoundState::Detach()
{
    ReleaseVoices();

    State = ESoundState::Stopped;

    Clock.reset();

    Mixer = nullptr;
}

/*--------------*/
/* -- CSound -- */
/*--------------*/

CSound::CSound() = default;
CSound::~CSound() = default;

std::unique_ptr<CSound> CSound::CreateFromFile(const std::filesystem::path& Filepath, const EAudioCategory Category)
{
    return CreateFromComponents({ { .Filepath = Filepath, .Category = Category } });
}

std::unique_ptr<CSound> CSound::CreateFromComponents(const std::vector<FSoundComponentFile>& ComponentFiles)
{
    std::vector<FSoundComponent> Components;

    if (FAudioMixer::Active)
    {
        for (const auto& [Filepath, Category, Volume] : ComponentFiles)
        {
            FAudioData AudioData = CAudioImporter::ImportFromFile(Filepath, FAudioMixer::Active->GetSampleRate());

            Components.push_back({
                .AudioData = std::make_shared<const FAudioData>(std::move(AudioData)),
                .Category = Category,
                .Volume = Volume
            });
        }
    }

    return CreateFromData(std::move(Components));
}

std::unique_ptr<CSound> CSound::CreateFromData(FAudioDataRef AudioData, const EAudioCategory Category)
{
    return CreateFromData({ { .AudioData = std::move(AudioData), .Category = Category } });
}

std::unique_ptr<CSound> CSound::CreateFromData(std::vector<FSoundComponent> Components)
{
    std::unique_ptr<CSound> Sound(new CSound());
    Sound->m_State = std::make_unique<FSoundState>(FAudioMixer::Active, std::move(Components));

    return Sound;
}

void CSound::Play() const
{
    if (!IsValid())
        return;

    m_State->Refresh();

    if (m_State->State == ESoundState::Playing)
        return;

    // Starting over lets the scroll time go back. So does resuming a loop, whose position has wrapped.
    if (m_State->State == ESoundState::Stopped || m_State->bIsLooping)
        m_State->Clock->Hold(m_State->ToSeconds(m_State->PositionFrames));

    m_State->Start(m_State->PositionFrames);
}

void CSound::Pause() const
{
    if (!IsValid())
        return;

    m_State->Refresh();

    if (m_State->State != ESoundState::Playing)
        return;

    const uint64 StopFrame = m_State->Mixer->GetTimeFrames() + m_State->GetLeadFrames();

    for (FVoice& Voice : m_State->Voices)
    {
        if (Voice.bIsActive)
            ma_sound_set_stop_time_in_pcm_frames(&Voice.Sound, StopFrame);
    }

    m_State->PositionFrames = m_State->GetFrameAt(StopFrame);
    m_State->State = ESoundState::Paused;
    m_State->Clock->Pause(StopFrame);
}

void CSound::Stop() const
{
    if (IsValid())
        m_State->Stop();
}

void CSound::Seek(const double Seconds) const
{
    if (!IsValid())
        return;

    const double Requested = std::clamp(Seconds * m_State->Mixer->GetSampleRate(), 0.0, static_cast<double>(m_State->LengthFrames));
    const uint64 Frame = static_cast<uint64>(std::llround(Requested));

    m_State->Clock->Hold(m_State->ToSeconds(Frame));

    if (m_State->State == ESoundState::Playing)
    {
        m_State->Start(Frame);
        return;
    }

    m_State->ReleaseVoices();
    m_State->PositionFrames = Frame;
}

void CSound::PlayOneShot(const float Volume) const
{
    if (!IsValid() || m_State->Components.size() != 1)
        return;

    const FSoundComponent& Component = m_State->Components.front();

    m_State->Mixer->PlayOneShot(Component.AudioData, Component.Category, Volume * m_State->Volume * Component.Volume);
}

void CSound::SetVolume(const float Volume) const
{
    m_State->Volume = std::max(Volume, 0.0f);

    for (size_t Index = 0; Index < m_State->Voices.size(); Index++)
    {
        if (FVoice& Voice = m_State->Voices[Index]; Voice.bIsActive)
            ma_sound_set_volume(&Voice.Sound, m_State->Volume * m_State->Components[Index].Volume);
    }
}

void CSound::SetComponentVolume(const uint32 ComponentIndex, const float Volume)
{
    if (ComponentIndex >= m_State->Components.size())
        return;

    m_State->Components[ComponentIndex].Volume = std::max(Volume, 0.0f);

    SetVolume(m_State->Volume);
}

void CSound::SetLooping(const bool bLooping) const
{
    if (!IsValid() || m_State->bIsLooping == bLooping)
        return;

    if (m_State->Components.size() != 1)
    {
        ENGINE_LOG_WARN_TAG("Audio", "Only sounds made up of one componen can be looped!");
        return;
    }

    m_State->Refresh();

    // Re-anchor at the current position, so the frame count and clock stay right with the new setting.
    const bool bIsPlaying = m_State->State == ESoundState::Playing;
    const uint64 Now = m_State->Mixer->GetTimeFrames();

    if (bIsPlaying && Now > m_State->AnchorFrame)
    {
        m_State->PositionFrames = m_State->GetFrameAt(Now);
        m_State->AnchorFrame = Now;
    }

    m_State->bIsLooping = bLooping;

    for (FVoice& Voice : m_State->Voices)
    {
        if (Voice.bIsActive)
            ma_sound_set_looping(&Voice.Sound, bLooping);
    }

    if (bIsPlaying)
    {
        m_State->Clock->Hold(m_State->ToSeconds(m_State->PositionFrames));
        m_State->StartClock();
    }
}

bool CSound::IsValid() const
{
    return m_State->Mixer != nullptr;
}

bool CSound::IsLooping() const
{
    return m_State->bIsLooping;
}

ESoundState CSound::GetState() const
{
    m_State->Refresh();

    return m_State->State;
}

double CSound::GetDurationSeconds() const
{
    return IsValid() ? m_State->ToSeconds(m_State->LengthFrames) : 0.0;
}

double CSound::GetTimeSeconds(const uint64 TimestampNanoseconds) const
{
    return IsValid() ? m_State->Wrap(m_State->Clock->GetTimeSeconds(TimestampNanoseconds)) : 0.0;
}

double CSound::GetScrollTimeSeconds(const uint64 TimestampNanoseconds) const
{
    return IsValid() ? m_State->Wrap(m_State->Clock->GetScrollTimeSeconds(TimestampNanoseconds)) : 0.0;
}
