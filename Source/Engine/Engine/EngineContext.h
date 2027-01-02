#pragma once

#include "FramePacer.h"
#include "Audio/AudioEngine.h"
#include "Config/RHIConfig.h"
#include "Core/CoreDefines.h"
#include "Events/EventBroadcaster.h"
#include "Input/InputSystem.h"
#include "Renderer/Renderer.h"
#include "RHICore/DynamicRHI.h"
#include "RHICore/ImGuiRenderer.h"
#include "RHICore/RHIContext.h"

class AMETHYST_API CEngineContext
{
public:
    CEngineContext() = default;

    CEngineContext(const CEngineContext&) = delete;
    CEngineContext& operator=(const CEngineContext&) = delete;

    bool Initialize(ERHIBackend RHIBackend, const FNativeWindowHandle& NativeWindowHandle, uint32 InitialWindowWidth, uint32 InitialWindowHeight, bool bRequestVSync);
    void Shutdown();

    IRHIContext& GetRHIContext() const { return *m_RHIContext; }
    CRenderer& GetRenderer() const { return *m_Renderer; }
    IImGuiRenderer& GetImGuiRenderer() const { return *m_ImGuiRenderer; }
    CEventBroadcaster& GetEventBroadcaster() { return m_EventBroadcaster; }
    CAudioEngine& GetAudioEngine() { return m_AudioEngine; }
    CInputSystem& GetInputSystem() { return m_InputSystem; }
    const FFrameStats& GetFrameStats() const { return m_FrameStats; }
private:
    void SetFrameStats(const FFrameStats& FrameStats) { m_FrameStats = FrameStats; }
private:
    std::unique_ptr<IRHIContext> m_RHIContext;
    std::unique_ptr<IDynamicRHI> m_DynamicRHI;
    std::unique_ptr<CRenderer> m_Renderer;

    IImGuiRenderer* m_ImGuiRenderer = nullptr;

    CEventBroadcaster m_EventBroadcaster;
    CAudioEngine m_AudioEngine;
    CInputSystem m_InputSystem;
    FRHIConfig m_RHIConfig; // TODO: (Ayydxn) Move out of here. Setup in CAmethystEngineLoop::PreInitialize and pass the final struct to this class.
    FFrameStats m_FrameStats;

    friend class CAmethystEngineLoop;
};
