#pragma once

#include "D3D12CommandContext.h"
#include "D3D12Device.h"
#include "D3D12RootSignature.h"
#include "D3D12SwapChain.h"
#include "RHICore/RHIContext.h"

#include <dxgi1_6.h>
#include <wrl/client.h>

class CD3D12Context final : public IRHIContext
{
public:
    bool Initialize(const FNativeWindowHandle& NativeWindowHandle, uint32 InitialWindowWidth, uint32 InitialWindowHeight, bool bRequestVSync) override;
    void Destroy() override;

    void WaitIdle() override;

    void OnWindowResized(uint32 NewWidth, uint32 NewHeight) override;

    IDXGIFactory6* GetDXGIFactory() const { return m_DXGIFactory.Get(); }
    CD3D12Device& GetDevice() const { return *m_Device; }
    ID3D12RootSignature* GetRootSignature() const { return m_RootSignature->GetHandle(); }
    CD3D12SwapChain& GetSwapChain() const { return *m_SwapChain; }
    CD3D12CommandContext& GetCommandContext() const { return *m_CommandContext; }
    bool IsTearingSupported() const { return bIsTearingSupported; }
public:
    // TODO: (Ayydxn) Once game settings exist, read this from there instead of hardcoding it.
    static constexpr uint32 DefaultFramesInFlight = 3;
private:
    void EnableDebugLayer();
    void ReportLiveObjects();
private:
    #ifndef AMETHYST_BUILD_DISTRIBUTION
        static constexpr bool bEnableValidationLayers = true;
    #else
        static constexpr bool bEnableValidationLayers = false;
    #endif

    // GPU-based validation allows us to catch things the CPU-side layer can't such as bad descriptors and resource state mismatches inside shaders.
    // However, it tanks GPU performance massively. ONLY turn this on temporarily when chasing a specific bug.
    static constexpr bool bEnableGPUBasedValidation = false;

    Microsoft::WRL::ComPtr<IDXGIFactory6> m_DXGIFactory;

    std::unique_ptr<CD3D12Device> m_Device;
    std::unique_ptr<CD3D12RootSignature> m_RootSignature;
    std::unique_ptr<CD3D12SwapChain> m_SwapChain;
    std::unique_ptr<CD3D12CommandContext> m_CommandContext;

    bool bIsTearingSupported = false;
    uint32 m_FrameIndex = 0;
};
