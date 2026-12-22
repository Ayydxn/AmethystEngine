#include "AmethystPCH.h"
#include "D3D12SwapChain.h"
#include "D3D12Utils.h"

namespace
{
    // Only covers the formats a flip model swap chain can be created with.
    std::string_view GetSwapChainFormatName(const DXGI_FORMAT Format)
    {
        switch (Format)
        {
            case DXGI_FORMAT_R8G8B8A8_UNORM:     return "R8G8B8A8_UNORM";
            case DXGI_FORMAT_B8G8R8A8_UNORM:     return "B8G8R8A8_UNORM";
            case DXGI_FORMAT_R10G10B10A2_UNORM:  return "R10G10B10A2_UNORM";
            case DXGI_FORMAT_R16G16B16A16_FLOAT: return "R16G16B16A16_FLOAT";
            default:                             return "Unknown";
        }
    }
}

bool CD3D12SwapChain::Initialize(IDXGIFactory6* DXGIFactory, ID3D12Device* Device, CD3D12Queue& PresentQueue, const FD3D12SwapChainCreateDescription& Description)
{
    m_Device = Device;
    m_PresentQueue = &PresentQueue;

    m_Width = Description.Width;
    m_Height = Description.Height;
    m_BufferCount = Description.BackBufferCount;

    bIsVSyncEnabled = Description.bRequestVSync;
    bIsTearingSupported = Description.bIsTearingSupported;

    DXGI_SWAP_CHAIN_DESC1 SwapChainDescription;
    SwapChainDescription.Width = Description.Width;
    SwapChainDescription.Height = Description.Height;
    SwapChainDescription.Format = m_Format;
    SwapChainDescription.Stereo = FALSE;
    SwapChainDescription.SampleDesc.Count = 1;
    SwapChainDescription.SampleDesc.Quality = 0;
    SwapChainDescription.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    SwapChainDescription.BufferCount = Description.BackBufferCount;
    SwapChainDescription.Scaling = DXGI_SCALING_STRETCH;
    SwapChainDescription.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    SwapChainDescription.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    SwapChainDescription.Flags = GetSwapChainFlags();

    // A swap chain is created against the queue it will present on.
    Microsoft::WRL::ComPtr<IDXGISwapChain1> SwapChain1;
    if (!D3D12_CHECK(DXGIFactory->CreateSwapChainForHwnd(PresentQueue.GetHandle(), Description.WindowHandle, &SwapChainDescription, nullptr,
        nullptr, &SwapChain1)))
    {
        return false;
    }

    if (!D3D12_CHECK(SwapChain1.As(&m_SwapChain)))
        return false;

    // SDL owns fullscreen transitions, so stop DXGI from also reacting to Alt+Enter.
    D3D12_CHECK(DXGIFactory->MakeWindowAssociation(Description.WindowHandle, DXGI_MWA_NO_ALT_ENTER));

    if (!CreateRenderTargetViewHeap())
        return false;

    if (!CreateBackBuffers())
        return false;

    LogSwapChainDetails(ESwapChainEvent::Created);

    return true;
}

void CD3D12SwapChain::Destroy()
{
    // The GPU may still be rendering into the back buffers.
    if (m_PresentQueue && m_PresentQueue->GetHandle())
        m_PresentQueue->WaitIdle();

    ReleaseBackBuffers();

    m_RenderTargetViewHeap.Reset();
    m_SwapChain.Reset();
    m_Device.Reset();

    m_PresentQueue = nullptr;
}

void CD3D12SwapChain::Resize(uint32 NewWidth, uint32 NewHeight)
{
    m_PendingWidth = NewWidth;
    m_PendingHeight = NewHeight;
    bIsResizePending = true;
}

bool CD3D12SwapChain::ApplyPendingResize()
{
    if (!bIsResizePending)
        return true;

    bIsResizePending = false;

    if (m_PendingWidth == 0 || m_PendingHeight == 0)
    {
        bIsRenderable = false;
        return true;
    }

    bIsRenderable = true;

    // Restored from minimized at the same size, or a resize event that didn't actually change anything.
    if (m_PendingWidth == m_Width && m_PendingHeight == m_Height)
        return true;

    // ResizeBuffers fails if anything still references the old buffers, and the GPU may still be rendering into them.
    m_PresentQueue->WaitIdle();
    ReleaseBackBuffers();

    if (!D3D12_CHECK(m_SwapChain->ResizeBuffers(m_BufferCount, m_PendingWidth, m_PendingHeight, DXGI_FORMAT_UNKNOWN, GetSwapChainFlags())))
        return false;

    m_Width = m_PendingWidth;
    m_Height = m_PendingHeight;

    if (!CreateBackBuffers())
        return false;

    LogSwapChainDetails(ESwapChainEvent::Recreated);

    return true;
}

bool CD3D12SwapChain::Present() const
{
    const UINT PresentFlags = (!bIsVSyncEnabled && bIsTearingSupported) ? DXGI_PRESENT_ALLOW_TEARING : 0;

    const HRESULT PresentResult = m_SwapChain->Present(bIsVSyncEnabled ? TRUE : FALSE, PresentFlags);
    if (FAILED(PresentResult))
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Present failed with HRESULT {}", CD3D12Utils::ConvertHResultToString(PresentResult));

        if (PresentResult == DXGI_ERROR_DEVICE_REMOVED || PresentResult == DXGI_ERROR_DEVICE_RESET)
            ENGINE_LOG_ERROR_TAG("D3D12RHI", "The device was removed. Reason: {}", CD3D12Utils::ConvertHResultToString(m_Device->GetDeviceRemovedReason()));

        return false;
    }

    return true;
}

ID3D12Resource* CD3D12SwapChain::GetCurrentBackBuffer() const
{
    return m_BackBuffers[m_SwapChain->GetCurrentBackBufferIndex()].Get();
}

D3D12_CPU_DESCRIPTOR_HANDLE CD3D12SwapChain::GetCurrentRenderTargetView() const
{
    D3D12_CPU_DESCRIPTOR_HANDLE Handle = m_RenderTargetViewHeap->GetCPUDescriptorHandleForHeapStart();
    Handle.ptr += static_cast<SIZE_T>(m_SwapChain->GetCurrentBackBufferIndex()) * m_RenderTargetViewDescriptorSize;

    return Handle;
}

bool CD3D12SwapChain::CreateRenderTargetViewHeap()
{
    D3D12_DESCRIPTOR_HEAP_DESC HeapDescription;
    HeapDescription.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    HeapDescription.NumDescriptors = m_BufferCount;
    HeapDescription.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    HeapDescription.NodeMask = 0;

    if (!D3D12_CHECK(m_Device->CreateDescriptorHeap(&HeapDescription, IID_PPV_ARGS(&m_RenderTargetViewHeap))))
        return false;

    m_RenderTargetViewHeap->SetName(L"Swap Chain RTV Heap");

    // Descriptor sizes are hardware-specific, so the stride between descriptors in a heap has to be queried.
    m_RenderTargetViewDescriptorSize = m_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    return true;
}

bool CD3D12SwapChain::CreateBackBuffers()
{
    m_BackBuffers.resize(m_BufferCount);

    D3D12_CPU_DESCRIPTOR_HANDLE RenderTargetViewHandle = m_RenderTargetViewHeap->GetCPUDescriptorHandleForHeapStart();
    for (uint32 BufferIndex = 0; BufferIndex < m_BufferCount; BufferIndex++)
    {
        if (!D3D12_CHECK(m_SwapChain->GetBuffer(BufferIndex, IID_PPV_ARGS(&m_BackBuffers[BufferIndex]))))
            return false;

        m_BackBuffers[BufferIndex]->SetName(std::format(L"Swap Chain Back Buffer {}", BufferIndex).c_str());

        m_Device->CreateRenderTargetView(m_BackBuffers[BufferIndex].Get(), nullptr, RenderTargetViewHandle);

        RenderTargetViewHandle.ptr += m_RenderTargetViewDescriptorSize;
    }

    return true;
}

void CD3D12SwapChain::ReleaseBackBuffers()
{
    m_BackBuffers.clear();
}

void CD3D12SwapChain::LogSwapChainDetails(ESwapChainEvent SwapChainEvent) const
{
    DXGI_SWAP_CHAIN_DESC1 SwapChainDescription = {};
    if (!D3D12_CHECK(m_SwapChain->GetDesc1(&SwapChainDescription)))
        return;

    const std::string_view PresentMode = bIsVSyncEnabled ? "VSync" : (bIsTearingSupported ? "Immediate (tearing allowed)" : "Immediate (no tearing)");

    ENGINE_LOG_DEBUG_TAG("D3D12RHI", "{} D3D12 swap chain with the following details:", GetSwapChainEventString(SwapChainEvent));
    ENGINE_LOG_DEBUG_TAG("D3D12RHI", " - Image Format: {}", GetSwapChainFormatName(SwapChainDescription.Format));
    ENGINE_LOG_DEBUG_TAG("D3D12RHI", " - Color Space: RGB_FULL_G22_NONE_P709 (sRGB)"); // We never call SetColorSpace1(), so this is DXGI's default for 8-bit formats.
    ENGINE_LOG_DEBUG_TAG("D3D12RHI", " - Present Mode: {}", PresentMode);
    ENGINE_LOG_DEBUG_TAG("D3D12RHI", " - Extent: {}x{}", SwapChainDescription.Width, SwapChainDescription.Height);
    ENGINE_LOG_DEBUG_TAG("D3D12RHI", " - Image Count: {}", SwapChainDescription.BufferCount);
}

UINT CD3D12SwapChain::GetSwapChainFlags() const
{
    // The flag has to be set whenever tearing is available (even with VSync on) since it can't be added after creation.
    // Whether a given present tears is decided in Present().
    return bIsTearingSupported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
}
