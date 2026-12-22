#include "AmethystPCH.h"
#include "D3D12Context.h"
#include "D3D12BarrierUtils.h"
#include "D3D12Conversions.h"
#include "D3D12Utils.h"
#include "Config/RHIConfig.h"

#include <d3d12.h>

#ifndef AMETHYST_BUILD_DISTRIBUTION
    #include <dxgidebug.h>
#endif

bool CD3D12Context::Initialize(const FRHIConfig& RHIConfig, const FNativeWindowHandle& NativeWindowHandle, uint32 InitialWindowWidth, uint32 InitialWindowHeight,
    bool bRequestVSync)
{
    m_RHIConfig = RHIConfig;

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

    m_MemoryAllocator = std::make_unique<CD3D12MemoryAllocator>();
    if (!m_MemoryAllocator->Initialize(m_Device->GetHandle(), m_Device->GetAdapter()))
        return false;

    m_RootSignature = std::make_unique<CD3D12RootSignature>();
    if (!m_RootSignature->Initialize(m_Device->GetHandle()))
        return false;

    D3D12_DESCRIPTOR_HEAP_DESC HeapDescription = {};
    HeapDescription.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    HeapDescription.NumDescriptors = 1024;
    HeapDescription.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (!D3D12_CHECK(m_Device->GetHandle()->CreateDescriptorHeap(&HeapDescription, IID_PPV_ARGS(&m_ResourceDescriptorHeap))))
        return false;

    HeapDescription.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    HeapDescription.NumDescriptors = 16;

    if (!D3D12_CHECK(m_Device->GetHandle()->CreateDescriptorHeap(&HeapDescription, IID_PPV_ARGS(&m_SamplerDescriptorHeap))))
        return false;

    m_DescriptorAllocator.Initialize(m_Device->GetHandle(), m_ResourceDescriptorHeap.Get());

    constexpr uint32 MinimumBackBufferCount = 2;
    constexpr uint32 MaximumBackBufferCount = 16;

    FD3D12SwapChainCreateDescription SwapChainCreateDescription;
    SwapChainCreateDescription.WindowHandle = static_cast<HWND>(NativeWindowHandle.Win32.Hwnd);
    SwapChainCreateDescription.Width = InitialWindowWidth;
    SwapChainCreateDescription.Height = InitialWindowHeight;
    SwapChainCreateDescription.BackBufferCount = std::clamp(RHIConfig.FramesInFlight, MinimumBackBufferCount, MaximumBackBufferCount);
    SwapChainCreateDescription.bRequestVSync = bRequestVSync;
    SwapChainCreateDescription.bIsTearingSupported = bIsTearingSupported;

    m_SwapChain = std::make_unique<CD3D12SwapChain>();
    if (!m_SwapChain->Initialize(m_DXGIFactory.Get(), m_Device->GetHandle(), m_Device->GetGraphicsQueue(), SwapChainCreateDescription))
        return false;

    m_CommandContext = std::make_unique<CD3D12CommandContext>();
    if (!m_CommandContext->Initialize(m_Device->GetHandle(), m_Device->GetGraphicsQueue(), RHIConfig.FramesInFlight))
        return false;

    if (!D3D12_CHECK(m_Device->GetHandle()->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_ImmediateCommandAllocator))))
        return false;

    if (!D3D12_CHECK(m_Device->GetHandle()->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&m_ImmediateCommandList))))
        return false;

    m_ImmediateCommandAllocator->SetName(L"Immediate Command Allocator");
    m_ImmediateCommandList->SetName(L"Immediate Command List");

    return true;
}

void CD3D12Context::Destroy()
{
    WaitIdle();

    m_ResourceDescriptorHeap.Reset();
    m_SamplerDescriptorHeap.Reset();
    m_ImmediateCommandList.Reset();
    m_ImmediateCommandAllocator.Reset();

    if (m_CommandContext)
    {
        m_CommandContext->Destroy();
        m_CommandContext.reset();
    }

    if (m_MemoryAllocator)
    {
        m_MemoryAllocator->Shutdown();
        m_MemoryAllocator.reset();
    }

    if (m_RootSignature)
    {
        m_RootSignature->Destroy();
        m_RootSignature.reset();
    }

    if (m_SwapChain)
    {
        m_SwapChain->Destroy();
        m_SwapChain.reset();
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

EPixelFormat CD3D12Context::GetBackBufferFormat() const
{
    return CD3D12Conversions::ConvertDXGIFormat(m_SwapChain->GetFormat());
}

bool CD3D12Context::ImmediateSubmit(const std::function<void(ID3D12GraphicsCommandList7*)>& RecordCommands)
{
    // The previous call waited for the GPU to finish, so the allocator and the list are free to reuse.
    if (!D3D12_CHECK(m_ImmediateCommandAllocator->Reset()))
        return false;

    if (!D3D12_CHECK(m_ImmediateCommandList->Reset(m_ImmediateCommandAllocator.Get(), nullptr)))
        return false;

    RecordCommands(m_ImmediateCommandList.Get());

    if (!D3D12_CHECK(m_ImmediateCommandList->Close()))
        return false;

    CD3D12Queue& GraphicsQueue = m_Device->GetGraphicsQueue();

    ID3D12CommandList* CommandLists[] = { m_ImmediateCommandList.Get() };
    GraphicsQueue.ExecuteCommandLists(1, CommandLists);

    // The fence is shared with the frame submissions, so this also waits for any frames still in flight that were submitted before this.
    GraphicsQueue.WaitForFenceValue(GraphicsQueue.Signal());

    return true;
}

bool CD3D12Context::UploadBufferData(FAllocatedD3D12Buffer& DestinationBuffer, const void* Data, uint64 SizeInBytes, D3D12_BARRIER_ACCESS RestingAccess)
{
    if (SizeInBytes == 0)
        return true;

    FD3D12BufferAllocationInfo StagingBufferAllocationInfo = {};
    StagingBufferAllocationInfo.SizeInBytes = SizeInBytes;
    StagingBufferAllocationInfo.HeapType = D3D12_HEAP_TYPE_UPLOAD;
    StagingBufferAllocationInfo.bIsMappedPersistently = true;
    StagingBufferAllocationInfo.DebugName = "Staging Buffer";

    FAllocatedD3D12Buffer StagingBuffer = m_MemoryAllocator->AllocateBuffer(StagingBufferAllocationInfo);
    if (!StagingBuffer.Resource)
        return false;

    memcpy(StagingBuffer.MappedData, Data, SizeInBytes);

    const bool bDidUploadSucceed = ImmediateSubmit([&](ID3D12GraphicsCommandList7* GraphicsCommandList)
    {
        // Out of wherever the buffer was last left (COMMON on the first upload, the resting access after that), so the copy can write to it
        CD3D12BarrierUtils::TransitionBuffer(GraphicsCommandList, DestinationBuffer.Resource, DestinationBuffer.BarrierSync,
            D3D12_BARRIER_SYNC_COPY, DestinationBuffer.BarrierAccess, D3D12_BARRIER_ACCESS_COPY_DEST);

        GraphicsCommandList->CopyBufferRegion(DestinationBuffer.Resource, 0, StagingBuffer.Resource, 0, SizeInBytes);

        // and into the resting access, so later draws can read what we just wrote.
        CD3D12BarrierUtils::TransitionBuffer(GraphicsCommandList, DestinationBuffer.Resource, D3D12_BARRIER_SYNC_COPY, D3D12_BARRIER_SYNC_DRAW,
            D3D12_BARRIER_ACCESS_COPY_DEST, RestingAccess);
    });

    DestinationBuffer.BarrierSync = D3D12_BARRIER_SYNC_DRAW;
    DestinationBuffer.BarrierAccess = RestingAccess;

    // ImmediateSubmit() only returns after the GPU is done with the copy (or never ran it at all), so the staging buffer is safe to free either way.
    m_MemoryAllocator->DestroyBuffer(StagingBuffer);

    return bDidUploadSucceed;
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
        Microsoft::WRL::ComPtr<IDXGIInfoQueue> InfoQueue;
        if (FAILED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&Debug))) || FAILED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&InfoQueue))))
        {
            ENGINE_LOG_WARN_TAG("D3D12RHI", "DXGI debugging is unavailable! Live objects can't be reported.");
            return;
        }

        // Only keep what the report itself produces.
        InfoQueue->ClearStoredMessages(DXGI_DEBUG_ALL);
        Debug->ReportLiveObjects(DXGI_DEBUG_ALL, static_cast<DXGI_DEBUG_RLO_FLAGS>(DXGI_DEBUG_RLO_DETAIL | DXGI_DEBUG_RLO_IGNORE_INTERNAL));

        const UINT64 MessageCount = InfoQueue->GetNumStoredMessages(DXGI_DEBUG_ALL);
        for (UINT64 MessageIndex = 0; MessageIndex < MessageCount; MessageIndex++)
        {
            SIZE_T MessageLength = 0;
            InfoQueue->GetMessage(DXGI_DEBUG_ALL, MessageIndex, nullptr, &MessageLength);

            std::vector<std::byte> MessageStorage(MessageLength);
            auto* Message = reinterpret_cast<DXGI_INFO_QUEUE_MESSAGE*>(MessageStorage.data());

            if (SUCCEEDED(InfoQueue->GetMessage(DXGI_DEBUG_ALL, MessageIndex, Message, &MessageLength)))
                ENGINE_LOG_WARN_TAG("DXGI Live Objects", "{}", Message->pDescription);
        }
    #endif
}
