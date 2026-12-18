#pragma once

#include "RHICore/RHIContext.h"

#include <dxgi1_6.h>
#include <wrl/client.h>

class CD3D12Context final : public IRHIContext
{
public:
    bool Initialize() override;
    void Destroy() override;

    void WaitIdle() override;

    void OnWindowResized(uint32 NewWidth, uint32 NewHeight) override;

    IDXGIFactory6* GetDXGIFactory() const { return m_DXGIFactory.Get(); }
    bool IsTearingSupported() const { return bIsTearingSupported; }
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

    bool bIsTearingSupported = false;
};
