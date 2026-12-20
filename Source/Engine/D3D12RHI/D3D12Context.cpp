#include "AmethystPCH.h"
#include "D3D12Context.h"
#include "D3D12Utils.h"

#include <d3d12.h>

#ifndef AMETHYST_BUILD_DISTRIBUTION
    #include <dxgidebug.h>
#endif

bool CD3D12Context::Initialize(const FNativeWindowHandle& NativeWindowHandle, uint32 InitialWindowWidth, uint32 InitialWindowHeight, bool bRequestVSync)
{
    if (bEnableValidationLayers)
        EnableDebugLayer();

    uint32 FactoryFlags = 0;
    if (bEnableValidationLayers)
        FactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;

    if (!D3D12_CHECK(CreateDXGIFactory2(FactoryFlags, IID_PPV_ARGS(&m_DXGIFactory))))
        return false;

    // Query tearing support so borderless/windowed swap chains can present unlocked when VSync is disabled.
    BOOL AllowTearing = FALSE;
    if (SUCCEEDED(m_DXGIFactory->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &AllowTearing, sizeof(AllowTearing))))
        bIsTearingSupported = (AllowTearing == TRUE);

    m_Device = std::make_unique<CD3D12Device>();
    if (!m_Device->Initialize(m_DXGIFactory.Get(), bEnableValidationLayers))
        return false;

    m_RootSignature = std::make_unique<CD3D12RootSignature>();
    if (!m_RootSignature->Initialize(m_Device->GetHandle()))
        return false;

    m_SwapChain = std::make_unique<CD3D12SwapChain>();
    if (!m_SwapChain->Initialize(m_DXGIFactory.Get(), m_Device->GetHandle(), m_Device->GetGraphicsQueue(), static_cast<HWND>(NativeWindowHandle.Win32.Hwnd),
        InitialWindowWidth, InitialWindowHeight, DefaultFramesInFlight, bRequestVSync, bIsTearingSupported))
        return false;

    m_CommandContext = std::make_unique<CD3D12CommandContext>();
    if (!m_CommandContext->Initialize(m_Device->GetHandle(), m_Device->GetGraphicsQueue(), DefaultFramesInFlight))
        return false;

    return true;
}

void CD3D12Context::Destroy()
{
    WaitIdle();

    if (m_RootSignature)
    {
        m_RootSignature->Destroy();
        m_RootSignature.reset();
    }

    if (m_Device)
    {
        m_Device->Destroy();
        m_Device.reset();
    }

    // Everything that holds a D3D12 or DXGI object (device, queues, swap chain, allocators, etc.) must be released before this call.
    // Anything still alive when ReportLiveObjects() runs is reported as a leak, including objects that a member destructor would've released a moment later.
    m_DXGIFactory.Reset();

    if (bEnableValidationLayers)
        ReportLiveObjects();
}

void CD3D12Context::WaitIdle()
{
    if (m_Device)
        m_Device->WaitIdle();
}

void CD3D12Context::OnWindowResized(uint32 NewWidth, uint32 NewHeight)
{
    if (m_SwapChain)
        m_SwapChain->Resize(NewWidth, NewHeight);
}

void CD3D12Context::EnableDebugLayer()
{
    #ifndef AMETHYST_BUILD_DISTRIBUTION
        Microsoft::WRL::ComPtr<ID3D12Debug> DebugController;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&DebugController))))
        {
            DebugController->EnableDebugLayer();

            if (bEnableGPUBasedValidation)
            {
                Microsoft::WRL::ComPtr<ID3D12Debug1> DebugController1;
                if (SUCCEEDED(DebugController.As(&DebugController1)))
                {
                    DebugController1->SetEnableGPUBasedValidation(TRUE);
                }
                else
                {
                    ENGINE_LOG_WARN_TAG("D3D12RHI", "GPU-based validation was requested, but ID3D12Debug1 is unavailable on this system.");
                }
            }
        }
        else
        {
            ENGINE_LOG_WARN_TAG("D3D12RHI", "The D3D12 debug layer was requested, but d3d12SDKLayers.dll was not found. Validation will be unavailable.");
        }

        // We enable Device Removed Extended Data (DRED) prior to device creation so that on a GPU hang or device removal,
        // we can query for the following instead of getting a generic DXGI_ERROR_DEVICE_REMOVED:
        // - Which command was executing (auto-breadcrumbs/breadcrumb context)
        // - Which active or recently freed resource caused a page fault
        Microsoft::WRL::ComPtr<ID3D12DeviceRemovedExtendedDataSettings1> DeviceRemovedExtendedDataSettings;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&DeviceRemovedExtendedDataSettings))))
        {
            DeviceRemovedExtendedDataSettings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
            DeviceRemovedExtendedDataSettings->SetBreadcrumbContextEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
            DeviceRemovedExtendedDataSettings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        }
        else
        {
            ENGINE_LOG_WARN_TAG("D3D12RHI", "Device Removed Extended Data (DRED) is unavailable on this system.");
        }

        Microsoft::WRL::ComPtr<IDXGIInfoQueue> InfoQueue;
        if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&InfoQueue))))
        {
            // Breaking with no debugger attached just terminates the process, so only ask for a break when there's something to catch it.
            if (IsDebuggerPresent())
            {
                InfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, TRUE);
                InfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION, TRUE);
            }
        }
    #endif
}

void CD3D12Context::ReportLiveObjects()
{
    #ifndef AMETHYST_BUILD_DISTRIBUTION
        Microsoft::WRL::ComPtr<IDXGIDebug1> Debug;
        if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&Debug))))
            Debug->ReportLiveObjects(DXGI_DEBUG_ALL, static_cast<DXGI_DEBUG_RLO_FLAGS>(DXGI_DEBUG_RLO_SUMMARY | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
    #endif
}
