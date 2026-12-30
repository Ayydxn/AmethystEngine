#pragma once

#include "AudioTypes.h"

#include <miniaudio.h>

#include <atomic>
#include <string>

// This is class is private to the entire audio subsystem.
// Since only the .cpp files for this class and CAudioEngine include this, we're good include to include miniaudio types.
class CAudioDevice
{
public:
    using FRenderCallback = void(*)(void* UserData, float* Output, uint32 FrameCount); // Runs on the audio thread.

    CAudioDevice() = default;
    ~CAudioDevice();

    CAudioDevice(const CAudioDevice&) = delete;
    CAudioDevice& operator=(const CAudioDevice&) = delete;

    static bool HasOutputDevice();

    // A PreferredSampleRate of 0 uses the device's native rate.
    bool Open(const FAudioConfig& Config, uint32 PreferredSampleRate, FRenderCallback RenderCallback, void* UserData);
    bool Start();
    void Close();

    uint32 GetSampleRate() const { return bIsOpen ? m_Device.sampleRate : 0; }
    double GetLatencySeconds() const; // An estimate from the buffer size.

    bool NeedsRebuild() const { return bNeedsRebuild; }
    void RequestRebuild() { bNeedsRebuild = true; }
    bool IsNull() const { return bIsOpen && m_Context.backend == ma_backend_null; }
private:
    bool TryBackend(ma_backend Backend, const FAudioConfig& Config, uint32 PreferredSampleRate);
    void LogDeviceInformation(const FAudioConfig& Config, uint32 PreferredSampleRate);

    static void OnData(ma_device* Device, void* Output, const void* Input, ma_uint32 FrameCount);
    static void OnNotification(const ma_device_notification* Notification);
private:
    ma_context m_Context;
    ma_device m_Device;

    FRenderCallback m_RenderCallback = nullptr;
    void* m_UserData = nullptr;

    std::atomic<bool> bNeedsRebuild = false;
    std::atomic<bool> bIsClosing = false;

    std::string m_LastDescription; // So that retries don't log the same device over and over.

    bool bIsOpen = false;
};
