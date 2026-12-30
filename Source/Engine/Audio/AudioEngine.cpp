#include "AmethystPCH.h"
#include "AudioEngine.h"
#include "AudioMixer.h"
#include "Core/Logging/Logging.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <ranges>

namespace
{
    constexpr uint64 RebuildRetryMilliseconds = 1000;
    constexpr uint64 NullRetryMilliseconds = 3000; // How often to look for a real device while running silently.

    void MiniAudioLogCallback(void*, ma_uint32 LogLevel, const char* Message)
    {
        // Some log messages may have a newline character in them.
        std::string MessageString(Message);
        MessageString.erase(std::ranges::remove(MessageString, '\n').begin(), MessageString.end());

        // The message is passed as an argument, so braces in it aren't read as format fields.
        switch (LogLevel)
        {
            case MA_LOG_LEVEL_WARNING:
            {
                ENGINE_LOG_WARN_TAG("Audio/miniaudio", "{}", MessageString);
                break;
            }

            case MA_LOG_LEVEL_ERROR:
            {
                ENGINE_LOG_ERROR_TAG("Audio/miniaudio", "{}", MessageString);
                break;
            }

            default: break;
        }
    }
}

void FVoice::Release()
{
    if (!bIsActive)
        return;

    // The sound goes first: once this returns, the mixer no longer reads the buffer.
    ma_sound_uninit(&Sound);
    ma_audio_buffer_ref_uninit(&Buffer);

    AudioData.reset();
    bIsActive = false;
}

void FAudioMixer::RenderDevice(void* UserData, float* Output, uint32 FrameCount)
{
    static_cast<FAudioMixer*>(UserData)->Mix(Output, FrameCount, SDL_GetTicksNS());
}

// Mixes, then tells the clocks how far the mixer has got.
void FAudioMixer::Mix(float* Output, uint64 FrameCount, uint64 TimestampNanoseconds)
{
    ma_engine_read_pcm_frames(&Engine, Output, FrameCount, nullptr);

    Timeline.Publish(GetTimeFrames(), TimestampNanoseconds);
}

bool FAudioMixer::CanPlay(const FAudioDataRef& AudioData) const
{
    return AudioData && AudioData->IsValid() && AudioData->Channels == AudioChannelCount && AudioData->SampleRate == GetSampleRate();
}

bool FAudioMixer::CreateVoice(FVoice& Voice, FAudioDataRef AudioData, EAudioCategory Category, uint64 StartFrame)
{
    if (ma_audio_buffer_ref_init(ma_format_s16, AudioChannelCount, AudioData->Samples.data(), AudioData->FrameCount, &Voice.Buffer) != MA_SUCCESS)
        return false;

    ma_audio_buffer_ref_seek_to_pcm_frame(&Voice.Buffer, StartFrame);

    const ma_result Result = ma_sound_init_from_data_source(&Engine, &Voice.Buffer, MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH,
        &Categories[static_cast<size_t>(Category)], &Voice.Sound);

    if (Result != MA_SUCCESS)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Failed to create a voice: {}", ma_result_description(Result));
        ma_audio_buffer_ref_uninit(&Voice.Buffer);
        return false;
    }

    Voice.AudioData = std::move(AudioData);
    Voice.bIsActive = true;

    return true;
}

void FAudioMixer::PlayOneShot(const FAudioDataRef& AudioData, EAudioCategory Category, float Volume)
{
    // A free or finished voice if there is one, otherwise the oldest.
    FVoice* Chosen = OneShotVoices.data();

    for (FVoice& Voice : OneShotVoices)
    {
        if (!Voice.bIsActive || Voice.IsFinished())
        {
            Chosen = &Voice;
            break;
        }

        if (Voice.StartOrder < Chosen->StartOrder)
            Chosen = &Voice;
    }

    Chosen->Release();

    if (!CreateVoice(*Chosen, AudioData, Category, 0))
        return;

    Chosen->StartOrder = NextStartOrder++;

    ma_sound_set_volume(&Chosen->Sound, std::max(Volume, 0.0f));
    ma_sound_start(&Chosen->Sound);
}

CAudioEngine::CAudioEngine() = default;

CAudioEngine::~CAudioEngine()
{
    Shutdown();
}

bool CAudioEngine::Initialize(const FAudioConfig& Config)
{
    if (m_Mixer)
        return true;

    std::unique_ptr<FAudioMixer> Mixer = std::make_unique<FAudioMixer>();
    Mixer->Config = Config;

    uint32 SampleRate = Config.ManualSampleRate;

    // The device opens first, because the engine takes its sample rate. It isn't started until the engine exists.
    if (Config.Output == EAudioOutput::Device)
    {
        Mixer->Device = std::make_unique<CAudioDevice>();
        Mixer->LastOpenMilliseconds = SDL_GetTicks();

        if (Mixer->Device->Open(Config, 0, &FAudioMixer::RenderDevice, Mixer.get()))
            SampleRate = Mixer->Device->GetSampleRate();
    }

    if (ma_log_init(nullptr, &Mixer->Logger) != MA_SUCCESS)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Failed to initialize miniaudio logger!");
        return false;
    }

    if (ma_log_register_callback(&Mixer->Logger, ma_log_callback_init(MiniAudioLogCallback, nullptr)) != MA_SUCCESS)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Failed to register miniaudio log callback!");
        ma_log_uninit(&Mixer->Logger);
        return false;
    }

    // We own the output, so the engine never opens a device of its own.
    ma_engine_config EngineConfig = ma_engine_config_init();
    EngineConfig.noDevice = MA_TRUE;
    EngineConfig.channels = AudioChannelCount;
    EngineConfig.sampleRate = SampleRate;
    EngineConfig.pLog = &Mixer->Logger;

    ma_result Result = ma_engine_init(&EngineConfig, &Mixer->Engine);
    if (Result != MA_SUCCESS)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Failed to initialize the audio engine: {}", ma_result_description(Result));
        ma_log_uninit(&Mixer->Logger);
        return false;
    }

    for (uint32 CategoryIndex = 0; CategoryIndex < AudioCategoryCount; CategoryIndex++)
    {
        // Master is created first, so it always exists before the others attach to it.
        ma_sound_group* Parent = CategoryIndex == 0 ? nullptr : Mixer->Categories.data();

        // Without NO_PITCH each group runs a resampler, which delays everything through it.
        Result = ma_sound_group_init(&Mixer->Engine, MA_SOUND_FLAG_NO_PITCH | MA_SOUND_FLAG_NO_SPATIALIZATION, Parent, &Mixer->Categories[CategoryIndex]);
        if (Result != MA_SUCCESS)
        {
            ENGINE_LOG_ERROR_TAG("Audio", "Failed to create an audio category: {}", ma_result_description(Result));

            while (CategoryIndex > 0)
                ma_sound_group_uninit(&Mixer->Categories[--CategoryIndex]);

            ma_engine_uninit(&Mixer->Engine);
            ma_log_uninit(&Mixer->Logger);
            return false;
        }
    }

    Mixer->Timeline.SetSampleRate(SampleRate);
    Mixer->Timeline.SetOffsetSeconds(Config.AudioOffsetSeconds);

    if (Mixer->Device)
        Mixer->Timeline.SetLatencySeconds(Mixer->Device->GetLatencySeconds());

    m_Mixer = std::move(Mixer);
    FAudioMixer::Active = m_Mixer.get();

    if (m_Mixer->Device && !m_Mixer->Device->Start())
        m_Mixer->Device->RequestRebuild();

    return true;
}

void CAudioEngine::Tick() const
{
    if (!m_Mixer)
        return;

    for (FVoice& Voice : m_Mixer->OneShotVoices)
    {
        if (Voice.IsFinished())
            Voice.Release();
    }

    for (FSoundState* Sound : m_Mixer->Sounds)
        Sound->Refresh();

    CAudioDevice* Device = m_Mixer->Device.get();
    if (!Device || (!Device->NeedsRebuild() && !Device->IsNull()))
        return;

    const uint64 Now = SDL_GetTicks();
    const uint64 RetryDelay = Device->NeedsRebuild() ? RebuildRetryMilliseconds : NullRetryMilliseconds;
    if (Now - m_Mixer->LastOpenMilliseconds < RetryDelay)
        return;

    m_Mixer->LastOpenMilliseconds = Now;

    // If it doesn't need a rebuild we're on the null device, so stay there until we get a real one.
    if (!Device->NeedsRebuild() && !CAudioDevice::HasOutputDevice())
        return;

    // The engine and its sounds stay as they are. The new device converts from the engine's rate if its own differs.
    if (!Device->Open(m_Mixer->Config, GetSampleRate(), &FAudioMixer::RenderDevice, m_Mixer.get()) || !Device->Start())
        Device->RequestRebuild();

    m_Mixer->Timeline.SetLatencySeconds(Device->GetLatencySeconds());
}

void CAudioEngine::Render(const std::span<float> Output, const uint64 TimestampNanoseconds) const
{
    std::ranges::fill(Output, 0.0f);

    // With a device, only its callback may pull the mix.
    if (m_Mixer && !m_Mixer->Device)
        m_Mixer->Mix(Output.data(), Output.size() / AudioChannelCount, TimestampNanoseconds);
}

void CAudioEngine::Shutdown()
{
    if (!m_Mixer)
        return;

    // Stop the audio thread before tearing down what it reads.
    m_Mixer->Device.reset();

    // Sounds that outlive the engine become silent.
    for (FSoundState* Sound : m_Mixer->Sounds)
        Sound->Detach();

    for (FVoice& Voice : m_Mixer->OneShotVoices)
        Voice.Release();

    for (ma_sound_group& Category : std::views::reverse(m_Mixer->Categories))
        ma_sound_group_uninit(&Category);

    ma_engine_uninit(&m_Mixer->Engine);
    ma_log_uninit(&m_Mixer->Logger);

    if (FAudioMixer::Active == m_Mixer.get())
        FAudioMixer::Active = nullptr;

    m_Mixer.reset();
}

void CAudioEngine::SetCategoryVolume(const EAudioCategory Category, const float Volume) const
{
    if (m_Mixer)
        ma_sound_group_set_volume(&m_Mixer->Categories[static_cast<size_t>(Category)], std::max(Volume, 0.0f));
}

uint32 CAudioEngine::GetSampleRate() const
{
    return m_Mixer ? m_Mixer->GetSampleRate() : 0;
}
