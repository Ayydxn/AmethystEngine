#pragma once

#include "D3D12Queue.h"
#include "RHICore/RHITypes.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

struct FD3D12SwapChainCreateDescription
{
    HWND WindowHandle = nullptr;
    uint32 Width = 0;
    uint32 Height = 0;
    uint32 BackBufferCount = 0;
    bool bRequestVSync = true;
    bool bIsTearingSupported = false;
};

class CD3D12SwapChain
{
public:
    CD3D12SwapChain() = default;

    CD3D12SwapChain(const CD3D12SwapChain&) = delete;
    CD3D12SwapChain& operator=(const CD3D12SwapChain&) = delete;

    // Width/Height are the window's pixel size (not its logical size)
    bool Initialize(IDXGIFactory6* DXGIFactory, ID3D12Device* Device, CD3D12Queue& PresentQueue, const FD3D12SwapChainCreateDescription& Description);
    void Destroy();

    // Only records the new size.
    // The buffers can't be resized while a frame is being recorded, so the resize is applied by ApplyPendingResize() at the start of the next frame.
    // A size of 0 in either dimension means the window was minimized.
    void Resize(uint32 NewWidth, uint32 NewHeight);

    // Applies a pending resize (or minimize/restore). Returns false only if recreating the buffers failed.
    // Check IsRenderable() afterward to see if there's something to draw to.
    bool ApplyPendingResize();

    // False while the window is minimized.
    bool IsRenderable() const { return bIsRenderable; }

    // Returns false if presenting failed (for example, because the device was removed).
    bool Present() const;

    ID3D12Resource* GetCurrentBackBuffer() const;
    D3D12_CPU_DESCRIPTOR_HANDLE GetCurrentRenderTargetView() const;

    DXGI_FORMAT GetFormat() const { return m_Format; }
    uint32 GetWidth() const { return m_Width; }
    uint32 GetHeight() const { return m_Height; }
    uint32 GetBufferCount() const { return m_BufferCount; }
private:
    bool CreateRenderTargetViewHeap();
    bool CreateBackBuffers();
    void ReleaseBackBuffers();
    void LogSwapChainDetails(ESwapChainEvent SwapChainEvent) const;

    UINT GetSwapChainFlags() const;
private:
    std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> m_BackBuffers;

    Microsoft::WRL::ComPtr<IDXGISwapChain3> m_SwapChain;
    Microsoft::WRL::ComPtr<ID3D12Device> m_Device;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_RenderTargetViewHeap;

    CD3D12Queue* m_PresentQueue = nullptr;

    DXGI_FORMAT m_Format = DXGI_FORMAT_R8G8B8A8_UNORM;

    uint32 m_Width = 0;
    uint32 m_Height = 0;
    uint32 m_BufferCount = 0;
    uint32 m_RenderTargetViewDescriptorSize = 0;
    uint32 m_PendingWidth = 0;
    uint32 m_PendingHeight = 0;

    bool bIsResizePending = false;
    bool bIsRenderable = true;
    bool bIsVSyncEnabled = true;
    bool bIsTearingSupported = false;
};
