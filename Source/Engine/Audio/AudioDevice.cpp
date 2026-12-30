#include "AmethystPCH.h"
#include "AudioDevice.h"
#include "Core/Logging/Logging.h"

#include <format>

namespace
{
    // In order of preference. The null backend is last so that a machine with no usable output can still run since we don't want to rule those out.
    #ifdef AMETHYST_PLATFORM_WIN64
        constexpr ma_backend Backends[] = { ma_backend_wasapi, ma_backend_null };
    #elif defined(AMETHYST_PLATFORM_MAC)
        constexpr ma_backend Backends[] = { ma_backend_coreaudio, ma_backend_null };
    #elif defined(AMETHYST_PLATFORM_LINUX)
        constexpr ma_backend Backends[] = { ma_backend_pulseaudio, ma_backend_alsa, ma_backend_jack, ma_backend_null };
    #else
        #error "No audio backends were provided for the current platform!"
    #endif

    const char* ShareModeToString(const ma_share_mode ShareMode)
    {
        switch (ShareMode)
        {
            case ma_share_mode_shared:    return "Shared";
            case ma_share_mode_exclusive: return "Exclusive";
        }

        verifyEnginef(false, "Failed to convert unknown miniaudio share mode to string!")
        return "Unknown";
    }

    std::string FormatChannelMap(const ma_channel* Map, ma_uint32 Channels)
    {
        if (!Map || Channels == 0)
            return "None";

        std::string Result;
        for (ma_uint32 i = 0; i < Channels; ++i)
        {
            if (i > 0)
                Result += ",";

            Result += std::to_string(static_cast<unsigned>(Map[i]));
        }

        return Result;
    }
}

CAudioDevice::~CAudioDevice()
{
    Close();
}

bool CAudioDevice::HasOutputDevice()
{
    for (const ma_backend Backend : Backends)
    {
        ma_context Context;
        if (Backend == ma_backend_null || ma_context_init(&Backend, 1, nullptr, &Context) != MA_SUCCESS)
            continue;

        ma_uint32 PlaybackCount = 0;
        const bool bFound = ma_context_get_devices(&Context, nullptr, &PlaybackCount, nullptr, nullptr) == MA_SUCCESS && PlaybackCount > 0;
        ma_context_uninit(&Context);

        if (bFound)
            return true;
    }

    return false;
}

bool CAudioDevice::Open(const FAudioConfig& Config, const uint32 PreferredSampleRate, const FRenderCallback RenderCallback, void* UserData)
{
    Close();

    m_RenderCallback = RenderCallback;
    m_UserData = UserData;

    for (const ma_backend Backend : Backends)
    {
        if (TryBackend(Backend, Config, PreferredSampleRate))
            break;
    }

    if (!bIsOpen)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Failed to open any audio device!");
        return false;
    }

    LogDeviceInformation(Config, PreferredSampleRate);

    return true;
}

bool CAudioDevice::Start()
{
    return bIsOpen && ma_device_start(&m_Device) == MA_SUCCESS;
}

void CAudioDevice::Close()
{
    if (bIsOpen)
    {
        // Closing stops the device, which would otherwise look like it had been lost.
        bIsClosing = true;

        ma_device_uninit(&m_Device);
        ma_context_uninit(&m_Context);

        bIsOpen = false;
        bIsClosing = false;

        m_LastDescription.clear();
    }

    bNeedsRebuild = false;
}

bool CAudioDevice::TryBackend(const ma_backend Backend, const FAudioConfig& Config, const uint32 PreferredSampleRate)
{
    // Each backend is tried all the way to an open device, since a context can initialize on a machine that has no device to open.
    const ma_context_config ContextConfig = ma_context_config_init();
    if (ma_context_init(&Backend, 1, &ContextConfig, &m_Context) != MA_SUCCESS)
        return false;

    ma_device_config DeviceConfig = ma_device_config_init(ma_device_type_playback);
    DeviceConfig.playback.format = ma_format_f32;
    DeviceConfig.playback.channels = 2;
    DeviceConfig.playback.shareMode = Config.bUseExclusiveMode ? ma_share_mode_exclusive : ma_share_mode_shared;
    DeviceConfig.sampleRate = PreferredSampleRate;
    DeviceConfig.periodSizeInFrames = Config.RequestedPeriodFrames;
    DeviceConfig.performanceProfile = ma_performance_profile_low_latency;
    DeviceConfig.wasapi.usage = ma_wasapi_usage_pro_audio;
    DeviceConfig.wasapi.noAutoConvertSRC = MA_TRUE;
    DeviceConfig.dataCallback = &CAudioDevice::OnData;
    DeviceConfig.notificationCallback = &CAudioDevice::OnNotification;
    DeviceConfig.pUserData = this;

    if (ma_device_init(&m_Context, &DeviceConfig, &m_Device) != MA_SUCCESS)
    {
        ma_context_uninit(&m_Context);
        return false;
    }

    bIsOpen = true;

    return true;
}

void CAudioDevice::LogDeviceInformation(const FAudioConfig& Config, uint32 PreferredSampleRate)
{
    const auto& Playback = m_Device.playback;
    const bool bIsExclusive = Playback.shareMode == ma_share_mode_exclusive;
    const bool bAreWeResampling = (PreferredSampleRate != 0) && (m_Device.sampleRate != PreferredSampleRate);

    const double PeriodMs = (m_Device.sampleRate > 0) ? (static_cast<double>(Playback.internalPeriodSizeInFrames) * 1000.0) / static_cast<double>(m_Device.sampleRate) : 0.0;
    const double TotalLatencyMs = PeriodMs * static_cast<double>(Playback.internalPeriods);

    // Compact signature for deduplication (avoids spamming logs on re-open)
    const std::string Signature = std::format("{}|{}|{}|{}|{}|{}|{}|{}", ma_get_backend_name(m_Context.backend), ShareModeToString(Playback.shareMode), Playback.name,
        m_Device.sampleRate, Playback.channels, static_cast<int>(Playback.format), Playback.internalPeriods, Playback.internalPeriodSizeInFrames);

    if (Signature == m_LastDescription)
        return;

    m_LastDescription = Signature;

    // Optional: query native/reported device info if you track the chosen ma_device_id
    ma_device_info DeviceInfo = {};
    const bool bHasInfo = (m_Context.backend != ma_backend_null) && (ma_context_get_device_info(&m_Context, ma_device_type_playback, &Playback.id, &DeviceInfo) == MA_SUCCESS);

    const std::string ChannelMapString = FormatChannelMap(Playback.channelMap, Playback.channels);
    const std::string ExclusiveNote = (Config.bUseExclusiveMode && !bIsExclusive) ? " (Exclusive mode was requested, but isn't available so using shared as a fallback)"
        : "";

    ENGINE_LOG_INFO_TAG("Audio", "Selected audio output device '{}'.", Playback.name);

    ENGINE_LOG_INFO_TAG("Audio", "Audio Output Device Information:");
    ENGINE_LOG_INFO_TAG("Audio", "  Backend: {}", ma_get_backend_name(m_Context.backend));
    ENGINE_LOG_INFO_TAG("Audio", "  Sharing Mode: {}{}", ShareModeToString(Playback.shareMode), ExclusiveNote);
    ENGINE_LOG_INFO_TAG("Audio", "  Sample Rate: {} Hz (Preferred: {} Hz, Resampling: {})", m_Device.sampleRate, PreferredSampleRate, bAreWeResampling ? "Yes" : "No");
    ENGINE_LOG_INFO_TAG("Audio", "  Format: {} ({})", ma_get_format_name(Playback.format), static_cast<int>(Playback.format));
    ENGINE_LOG_INFO_TAG("Audio", "  Channels: {} (Map: [{}])", Playback.channels, ChannelMapString);
    ENGINE_LOG_INFO_TAG("Audio", "  Periods / Frames: {} x {} ({:.2f} ms/period, ~{:.2f} ms total)", Playback.internalPeriods, Playback.internalPeriodSizeInFrames, PeriodMs,
        TotalLatencyMs);
    ENGINE_LOG_INFO_TAG("Audio", "  Native Caps Queried: {}", bHasInfo ? (DeviceInfo.isDefault ? "Yes (Default)" : "Yes") : "N/A");
}

double CAudioDevice::GetLatencySeconds() const
{
    if (!bIsOpen || m_Device.playback.internalSampleRate == 0)
        return 0.0;

    return static_cast<double>(m_Device.playback.internalPeriodSizeInFrames) * m_Device.playback.internalPeriods / m_Device.playback.internalSampleRate;
}

void CAudioDevice::OnData(ma_device* Device, void* Output, const void*, const ma_uint32 FrameCount)
{
    const CAudioDevice* This = static_cast<CAudioDevice*>(Device->pUserData);

    This->m_RenderCallback(This->m_UserData, static_cast<float*>(Output), FrameCount);
}

void CAudioDevice::OnNotification(const ma_device_notification* Notification)
{
    // Only flag it. Devices can't be torn down from their own callbacks.
    // Shared-mode WASAPI follows the default device by itself, so only an unexpected stop needs a rebuild.
    CAudioDevice* This = static_cast<CAudioDevice*>(Notification->pDevice->pUserData);

    if (Notification->type == ma_device_notification_type_stopped && !This->bIsClosing)
        This->bNeedsRebuild = true;
}
