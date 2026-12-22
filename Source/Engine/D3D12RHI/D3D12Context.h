#pragma once

#include "D3D12CommandContext.h"
#include "D3D12Device.h"
#include "D3D12MemoryAllocator.h"
#include "D3D12RootSignature.h"
#include "D3D12SwapChain.h"
#include "RHICore/RHIContext.h"
#include "D3D12DescriptorAllocator.h"

#include <dxgi1_6.h>
#include <wrl/client.h>

class CD3D12Context final : public IRHIContext
{
public:
    bool Initialize(const FRHIConfig& RHIConfig, const FNativeWindowHandle& NativeWindowHandle, uint32 InitialWindowWidth, uint32 InitialWindowHeight,
        bool bRequestVSync) override;
    void Destroy() override;

    void WaitIdle() override;

    void OnWindowResized(uint32 NewWidth, uint32 NewHeight) override;

    EPixelFormat GetBackBufferFormat() const override;

    // Records commands into a one-off command list, submits it on the graphics queue and blocks until the GPU has finished running it.
    // This is for load-time work like buffer uploads. It stalls the CPU, so it isn't something to call every frame.
    bool ImmediateSubmit(const std::function<void(ID3D12GraphicsCommandList7*)>& RecordCommands);

    // Copies Data into the start of a DEFAULT heap buffer by way of a temporary staging buffer, and blocks until the copy has finished.
    // RestingAccess is how the buffer is read outside of uploads.
    // The buffer has to be in that access before and gets left in it afterward, which is what lets this work both for the first upload and for later ones.
    bool UploadBufferData(FAllocatedD3D12Buffer& DestinationBuffer, const void* Data, uint64 SizeInBytes, D3D12_BARRIER_ACCESS RestingAccess);

    const FRHIConfig& GetConfig() const { return m_RHIConfig; }
    IDXGIFactory6* GetDXGIFactory() const { return m_DXGIFactory.Get(); }
    ID3D12DescriptorHeap* GetResourceDescriptorHeap() const { return m_ResourceDescriptorHeap.Get(); }
    ID3D12DescriptorHeap* GetSamplerDescriptorHeap() const { return m_SamplerDescriptorHeap.Get(); }
    CD3D12Device& GetDevice() const { return *m_Device; }
    CD3D12MemoryAllocator& GetMemoryAllocator() const { return *m_MemoryAllocator; }
    ID3D12RootSignature* GetRootSignature() const { return m_RootSignature->GetHandle(); }
    CD3D12SwapChain& GetSwapChain() const { return *m_SwapChain; }
    CD3D12CommandContext& GetCommandContext() const { return *m_CommandContext; }
    CD3D12DescriptorAllocator& GetDescriptorAllocator() { return m_DescriptorAllocator; }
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
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_ResourceDescriptorHeap;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_SamplerDescriptorHeap;

    // Used by ImmediateSubmit(). Safe to reuse every call since each call waits for the GPU to finish with them.
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_ImmediateCommandAllocator;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList7> m_ImmediateCommandList;

    std::unique_ptr<CD3D12Device> m_Device;
    std::unique_ptr<CD3D12MemoryAllocator> m_MemoryAllocator;
    std::unique_ptr<CD3D12RootSignature> m_RootSignature;
    std::unique_ptr<CD3D12SwapChain> m_SwapChain;
    std::unique_ptr<CD3D12CommandContext> m_CommandContext;

    CD3D12DescriptorAllocator m_DescriptorAllocator;

    FRHIConfig m_RHIConfig;

    bool bIsTearingSupported = false;
    uint32 m_FrameIndex = 0;
};
