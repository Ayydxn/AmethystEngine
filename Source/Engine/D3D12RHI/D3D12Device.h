#pragma once

#include "D3D12Queue.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

namespace tracy
{
    class D3D12QueueCtx;
}

struct FD3D12DeviceInfo
{
    std::string AdapterName;
    std::string VendorName;
    std::string DriverVersion;

    uint32 VendorID = 0;

    uint64 DedicatedVideoMemoryBytes = 0;
    uint64 SharedSystemMemoryBytes = 0;

    D3D_FEATURE_LEVEL MaxFeatureLevel = D3D_FEATURE_LEVEL_11_0;
    D3D_SHADER_MODEL ShaderModel = D3D_SHADER_MODEL_5_1;
    D3D12_RESOURCE_BINDING_TIER ResourceBindingTier = D3D12_RESOURCE_BINDING_TIER_1;

    // This is true for integrated GPUs (CPU and GPU share the same memory), false for discrete GPUs.
    bool bUsesUnifiedMemoryArchitecture = false;

    bool bEnhancedBarriersSupported = false;
};

class CD3D12Device
{
public:
    CD3D12Device() = default;

    CD3D12Device(const CD3D12Device&) = delete;
    CD3D12Device& operator=(const CD3D12Device&) = delete;

    bool Initialize(IDXGIFactory6* DXGIFactory, bool bEnableValidationLayers);
    void Destroy();

    bool ImmediateSubmit(const std::function<void(ID3D12GraphicsCommandList7*)>& CommandRecordingFunction);
    void WaitIdle();

    IDXGIAdapter4* GetAdapter() const { return m_Adapter.Get(); }
    ID3D12Device10* GetHandle() const { return m_Device.Get(); }
    tracy::D3D12QueueCtx* GetTracyContext() const { return m_TracyContext; }
    CD3D12Queue& GetGraphicsQueue() { return m_GraphicsQueue; }
    const FD3D12DeviceInfo& GetDeviceInfo() const { return m_DeviceInfo; }
private:
    bool SelectAdapter(IDXGIFactory6* DXGIFactory);
    void LogDeviceInfo() const;
    void ConfigureInfoQueue();
    void InitializeTracyContext();
private:
    Microsoft::WRL::ComPtr<IDXGIAdapter4> m_Adapter;
    Microsoft::WRL::ComPtr<ID3D12Device10> m_Device;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_ImmediateCommandAllocator;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList7> m_ImmediateCommandList;

    // Only populated when the debug layer is active and the system supports ID3D12InfoQueue1.
    Microsoft::WRL::ComPtr<ID3D12InfoQueue1> m_InfoQueue1;

    // Always null in Distribution builds. If using this outside of the Tracy D3D12 macros, you will have to null-check it. 
    tracy::D3D12QueueCtx* m_TracyContext = nullptr;

    CD3D12Queue m_GraphicsQueue;
    FD3D12DeviceInfo m_DeviceInfo;

    DWORD m_MessageCallbackCookie = 0;
};
