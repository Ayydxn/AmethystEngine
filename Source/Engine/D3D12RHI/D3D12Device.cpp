#include "AmethystPCH.h"
#include "D3D12Device.h"
#include "D3D12TracyAdapter.h"
#include "D3D12Utils.h"
#include "Performance/FrameProfiler.h"

namespace
{
    // Everything we learn about an adapter while deciding whether to use it.
    // The device is kept alive (instead of probing and recreating) because all of the feature queries we do below need a device anyway.
    struct FAdapterCandidate
    {
        Microsoft::WRL::ComPtr<IDXGIAdapter4> Adapter;
        Microsoft::WRL::ComPtr<ID3D12Device10> Device;

        FD3D12DeviceInfo DeviceInfo;

        uint32 Score = 0;
    };

    // The minimum hardware requirements. An adapter that doesn't meet every one of these is rejected during selection.
    constexpr D3D_FEATURE_LEVEL GMinimumFeatureLevel = D3D_FEATURE_LEVEL_12_0;
    constexpr D3D_SHADER_MODEL GMinimumShaderModel = D3D_SHADER_MODEL_6_6;
    constexpr D3D12_RESOURCE_BINDING_TIER GMinimumResourceBindingTier = D3D12_RESOURCE_BINDING_TIER_3;

    std::string WideStringToUTF8(const wchar_t* WideString)
    {
        const int32 RequiredSize = WideCharToMultiByte(CP_UTF8, 0, WideString, -1, nullptr, 0, nullptr,
        nullptr);
        if (RequiredSize <= 1)
            return {};

        std::string Result(static_cast<size_t>(RequiredSize - 1), '\0');
        WideCharToMultiByte(CP_UTF8, 0, WideString, -1, Result.data(), RequiredSize, nullptr,
            nullptr);

        return Result;
    }

    std::string_view GetVendorNameFromID(const uint32 VendorID)
    {
        switch (VendorID)
        {
            case 0x1002: return "AMD Incorporated";
            case 0x1010: return "Imagination Technologies Limited";
            case 0x10DE: return "NVIDIA Corporation";
            case 0x13B5: return "ARM";
            case 0x1414: return "Microsoft Corporation";
            case 0x5143: return "Qualcomm";
            case 0x8086: return "Intel Corporation";
            default: return "Unknown GPU Vendor";
        }
    }

    // Feature levels are encoded as 0xMmmm0 (e.g. 0xC000 is 12.0, 0xC100 is 12.1) and shader models as 0xMm (e.g. 0x66 is 6.6).
    std::string FormatFeatureLevel(const D3D_FEATURE_LEVEL FeatureLevel)
    {
        return std::format("{}.{}", (static_cast<uint32>(FeatureLevel) >> 12) & 0xF, (static_cast<uint32>(FeatureLevel) >> 8) & 0xF);
    }

    std::string FormatShaderModel(const D3D_SHADER_MODEL ShaderModel)
    {
        return std::format("{}.{}", (static_cast<uint32>(ShaderModel) >> 4) & 0xF, static_cast<uint32>(ShaderModel) & 0xF);
    }

    // DXGI reports the user-mode driver version as four 16-bit parts (e.g. 31.0.15.5123).
    // NVIDIA's public driver number is derived from the last two parts (31.0.15.5123 is driver 551.23), so we show that as well.
    std::string QueryDriverVersion(IDXGIAdapter4* Adapter, uint32 VendorID)
    {
        LARGE_INTEGER UserModeDriverVersion = {};
        if (FAILED(Adapter->CheckInterfaceSupport(__uuidof(IDXGIDevice), &UserModeDriverVersion)))
            return "Unknown";

        const uint32 Product = HIWORD(UserModeDriverVersion.HighPart);
        const uint32 Version = LOWORD(UserModeDriverVersion.HighPart);
        const uint32 SubVersion = HIWORD(UserModeDriverVersion.LowPart);
        const uint32 Build = LOWORD(UserModeDriverVersion.LowPart);

        if (VendorID == 0x10DE)
        {
            const uint32 NVIDIADriverNumber = (SubVersion % 10) * 10000 + Build;
            return std::format("{}.{:02} ({}.{}.{}.{})", NVIDIADriverNumber / 100, NVIDIADriverNumber % 100, Product, Version, SubVersion, Build);
        }

        return std::format("{}.{}.{}.{}", Product, Version, SubVersion, Build);
    }

    // Returns true if the adapter can be used. Otherwise, returns false and explains why in OutRejectionReason.
    // OutCandidate.Info is filled in as far as evaluation got, so the caller can name the adapter in its rejection log.
    bool EvaluateAdapterCandidate(const Microsoft::WRL::ComPtr<IDXGIAdapter4>& Adapter, FAdapterCandidate& OutCandidate, std::string& OutRejectionReason)
    {
        FD3D12DeviceInfo& DeviceInfo = OutCandidate.DeviceInfo;

        DXGI_ADAPTER_DESC3 Description = {};
        if (FAILED(Adapter->GetDesc3(&Description)))
        {
            OutRejectionReason = "Failed to query the adapter description";
            return false;
        }

        OutCandidate.Adapter = Adapter;

        DeviceInfo.AdapterName = WideStringToUTF8(Description.Description);
        DeviceInfo.VendorID = Description.VendorId;
        DeviceInfo.VendorName = GetVendorNameFromID(Description.VendorId);
        DeviceInfo.DriverVersion = QueryDriverVersion(Adapter.Get(), Description.VendorId);
        DeviceInfo.DedicatedVideoMemoryBytes = Description.DedicatedVideoMemory;
        DeviceInfo.SharedSystemMemoryBytes = Description.SharedSystemMemory;

        // The Microsoft Basic Render Driver (WARP) is a CPU rasterizer.
        // It exists as a fallback for machines with no real GPU, and it is not something we would ever want to run on.
        if (Description.Flags & DXGI_ADAPTER_FLAG3_SOFTWARE)
        {
            OutRejectionReason = "The adapter is a software adapter";
            return false;
        }

        // An adapter failing to create a device at our minimum feature level is an expected outcome during selection rather than an error,
        // so this deliberately doesn't go through D3D12_CHECK (which would log it as one).
        Microsoft::WRL::ComPtr<ID3D12Device> BaseDevice;

        const HRESULT DeviceCreationResult = D3D12CreateDevice(Adapter.Get(), GMinimumFeatureLevel, IID_PPV_ARGS(&BaseDevice));
        if (FAILED(DeviceCreationResult))
        {
            OutRejectionReason = std::format("Could not create a Feature Level {} device ({})", FormatFeatureLevel(GMinimumFeatureLevel),
                CD3D12Utils::ConvertHResultToString(DeviceCreationResult));

            return false;
        }

        if (FAILED(BaseDevice.As(&OutCandidate.Device)))
        {
            OutRejectionReason = "ID3D12Device10 is unavailable. The Agility SDK runtime did not load (check the D3D12SDKVersion/D3D12SDKPath exports and that D3D12Core.dll is in the D3D12 folder)";
            return false;
        }

        ID3D12Device* Device = OutCandidate.Device.Get();

        // The highest feature level the adapter supports (only used for logging; the minimum was already proven by creating the device).
        constexpr std::array<D3D_FEATURE_LEVEL, 3> FeatureLevels = { D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0 };

        D3D12_FEATURE_DATA_FEATURE_LEVELS FeatureLevelData;
        FeatureLevelData.NumFeatureLevels = static_cast<UINT>(FeatureLevels.size());
        FeatureLevelData.pFeatureLevelsRequested = FeatureLevels.data();

        DeviceInfo.MaxFeatureLevel = GMinimumFeatureLevel;
        if (SUCCEEDED(Device->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &FeatureLevelData, sizeof(FeatureLevelData))))
            DeviceInfo.MaxFeatureLevel = FeatureLevelData.MaxSupportedFeatureLevel;

        D3D12_FEATURE_DATA_D3D12_OPTIONS Options;
        if (SUCCEEDED(Device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &Options, sizeof(Options))))
            DeviceInfo.ResourceBindingTier = Options.ResourceBindingTier;

        D3D12_FEATURE_DATA_D3D12_OPTIONS12 Options12 = {};
        if (SUCCEEDED(Device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS12, &Options12, sizeof(Options12))))
            DeviceInfo.bEnhancedBarriersSupported = (Options12.EnhancedBarriersSupported == TRUE);

        // The runtime fails the query with E_INVALIDARG if we ask about a shader model newer than it knows about.
        // So, we ask for the newest one we know of and step down.
        // On success, it writes back the highest shader model the adapter actually supports (capped at what we asked for).
        constexpr std::array<D3D_SHADER_MODEL, 2> ShaderModelsToQuery = { D3D_SHADER_MODEL_6_7, D3D_SHADER_MODEL_6_6 };
        for (const D3D_SHADER_MODEL ShaderModelToQuery : ShaderModelsToQuery)
        {
            D3D12_FEATURE_DATA_SHADER_MODEL ShaderModelData = { ShaderModelToQuery };
            if (SUCCEEDED(Device->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &ShaderModelData, sizeof(ShaderModelData))))
            {
                DeviceInfo.ShaderModel = ShaderModelData.HighestShaderModel;
                break;
            }
        }

        D3D12_FEATURE_DATA_ARCHITECTURE1 Architecture = {};
        if (SUCCEEDED(Device->CheckFeatureSupport(D3D12_FEATURE_ARCHITECTURE1, &Architecture, sizeof(Architecture))))
            DeviceInfo.bUsesUnifiedMemoryArchitecture = (Architecture.UMA == TRUE);

        // Collect every unmet requirement (instead of stopping at the first) so the rejection log tells the full story.
        std::string UnmetRequirements;
        const auto AddUnmetRequirement = [&UnmetRequirements](const std::string& Requirement)
        {
            if (!UnmetRequirements.empty())
                UnmetRequirements += "; ";

            UnmetRequirements += Requirement;
        };

        if (DeviceInfo.ShaderModel < GMinimumShaderModel)
        {
            AddUnmetRequirement(std::format("Shader Model {} is below the required {}", FormatShaderModel(DeviceInfo.ShaderModel),
                FormatShaderModel(GMinimumShaderModel)));
        }

        if (DeviceInfo.ResourceBindingTier < GMinimumResourceBindingTier)
        {
            AddUnmetRequirement(std::format("Resource Binding Tier {} is below the required {}", static_cast<int32>(DeviceInfo.ResourceBindingTier),
                static_cast<int32>(GMinimumResourceBindingTier)));
        }

        if (!DeviceInfo.bEnhancedBarriersSupported)
            AddUnmetRequirement("Enhanced Barriers are not supported (requires the Agility SDK runtime and a supporting driver)");

        if (!UnmetRequirements.empty())
        {
            OutRejectionReason = UnmetRequirements;
            return false;
        }

        OutCandidate.Score = DeviceInfo.bUsesUnifiedMemoryArchitecture ? 10 : 100;

        return true;
    }

    #ifndef AMETHYST_BUILD_DISTRIBUTION
        void CALLBACK D3D12DebugMessageCallback(D3D12_MESSAGE_CATEGORY Category, D3D12_MESSAGE_SEVERITY Severity, D3D12_MESSAGE_ID MessageID, LPCSTR Description, void*)
        {
            // Destroy() asks for the live object report through the device itself, so the device is always listed in it.
            // That's not a leak. Anything that actually leaked gets its own message.
            if (MessageID == D3D12_MESSAGE_ID_LIVE_DEVICE)
                return;

            const char* Tag = "D3D12 Validation";
            switch (Category)
            {
                case D3D12_MESSAGE_CATEGORY_APPLICATION_DEFINED:   Tag = "D3D12 Validation - Application"; break;
                case D3D12_MESSAGE_CATEGORY_MISCELLANEOUS:         Tag = "D3D12 Validation - Miscellaneous"; break;
                case D3D12_MESSAGE_CATEGORY_INITIALIZATION:        Tag = "D3D12 Validation - Initialization"; break;
                case D3D12_MESSAGE_CATEGORY_CLEANUP:               Tag = "D3D12 Validation - Cleanup"; break;
                case D3D12_MESSAGE_CATEGORY_COMPILATION:           Tag = "D3D12 Validation - Compilation"; break;
                case D3D12_MESSAGE_CATEGORY_STATE_CREATION:        Tag = "D3D12 Validation - State Creation"; break;
                case D3D12_MESSAGE_CATEGORY_STATE_SETTING:         Tag = "D3D12 Validation - State Setting"; break;
                case D3D12_MESSAGE_CATEGORY_STATE_GETTING:         Tag = "D3D12 Validation - State Getting"; break;
                case D3D12_MESSAGE_CATEGORY_RESOURCE_MANIPULATION: Tag = "D3D12 Validation - Resource Manipulation"; break;
                case D3D12_MESSAGE_CATEGORY_EXECUTION:             Tag = "D3D12 Validation - Execution"; break;
                case D3D12_MESSAGE_CATEGORY_SHADER:                Tag = "D3D12 Validation - Shader"; break;

                // Realistically, we are never using this or any of the DirectX APIs related to it, but might as well have it for completion's sake.
                case D3D12_MESSAGE_CATEGORY_STATE_OBJECT_DATABASE: Tag = "D3D12 Validation - State Object Database"; break;
            }

            switch (Severity)
            {
                case D3D12_MESSAGE_SEVERITY_CORRUPTION:
                case D3D12_MESSAGE_SEVERITY_ERROR:
                    ENGINE_LOG_ERROR_TAG(Tag, "[ID {}] {}", static_cast<int32>(MessageID), Description);
                    break;

                case D3D12_MESSAGE_SEVERITY_WARNING:
                    ENGINE_LOG_WARN_TAG(Tag, "[ID {}] {}", static_cast<int32>(MessageID), Description);
                    break;

                case D3D12_MESSAGE_SEVERITY_INFO:
                case D3D12_MESSAGE_SEVERITY_MESSAGE:
                    break;
            }
        }
    #endif
}

bool CD3D12Device::Initialize(IDXGIFactory6* DXGIFactory, bool bEnableValidationLayers)
{
    if (!SelectAdapter(DXGIFactory))
        return false;

    LogDeviceInfo();

    if (bEnableValidationLayers)
        ConfigureInfoQueue();

    if (!m_GraphicsQueue.Initialize(m_Device.Get(), D3D12_COMMAND_LIST_TYPE_DIRECT, L"Graphics Queue"))
        return false;

    if (!D3D12_CHECK(m_Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_ImmediateCommandAllocator))))
        return false;

    if (!D3D12_CHECK(m_Device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&m_ImmediateCommandList))))
        return false;

    InitializeTracyContext();

    m_ImmediateCommandAllocator->SetName(L"Immediate Command Allocator");
    m_ImmediateCommandList->SetName(L"Immediate Command List");

    return true;
}

void CD3D12Device::Destroy()
{
    #ifdef TRACY_ENABLE
        if (m_TracyContext)
            TracyD3D12Destroy(m_TracyContext);
    #endif

    m_GraphicsQueue.Destroy();

    m_ImmediateCommandList.Reset();
    m_ImmediateCommandAllocator.Reset();

    #ifndef AMETHYST_BUILD_DISTRIBUTION
        {
            // Scoped so this reference is gone before the device is released.
            Microsoft::WRL::ComPtr<ID3D12DebugDevice> DebugDevice;
            if (m_Device && SUCCEEDED(m_Device.As(&DebugDevice)))
                DebugDevice->ReportLiveDeviceObjects(D3D12_RLDO_DETAIL | D3D12_RLDO_IGNORE_INTERNAL);
        }
    #endif

    if (m_InfoQueue1)
    {
        m_InfoQueue1->UnregisterMessageCallback(m_MessageCallbackCookie);
        m_InfoQueue1.Reset();
    }

    m_Device.Reset();
    m_Adapter.Reset();
}

bool CD3D12Device::ImmediateSubmit(const std::function<void(ID3D12GraphicsCommandList7*)>& CommandRecordingFunction)
{
    AMETHYST_PROFILE_TIMED_SCOPE(ImmediateSubmit)

    // The previous call waited for the GPU to finish, so the allocator and the list are free to reuse.
    if (!D3D12_CHECK(m_ImmediateCommandAllocator->Reset()))
        return false;

    if (!D3D12_CHECK(m_ImmediateCommandList->Reset(m_ImmediateCommandAllocator.Get(), nullptr)))
        return false;

    CommandRecordingFunction(m_ImmediateCommandList.Get());

    if (!D3D12_CHECK(m_ImmediateCommandList->Close()))
        return false;

    ID3D12CommandList* CommandLists[] = { m_ImmediateCommandList.Get() };
    m_GraphicsQueue.ExecuteCommandLists(1, CommandLists);

    // The fence is shared with the frame submissions, so this also waits for any frames still in flight that were submitted before this.
    m_GraphicsQueue.WaitForFenceValue(m_GraphicsQueue.Signal());

    return true;
}

void CD3D12Device::WaitIdle()
{
    m_GraphicsQueue.WaitIdle();
}

bool CD3D12Device::SelectAdapter(IDXGIFactory6* DXGIFactory)
{
    FAdapterCandidate BestCandidate;
    std::vector<std::string> RejectionMessages;

    uint32 EnumeratedAdapterCount = 0;
    uint32 SuitableAdapterCount = 0;

    // DXGI lists adapters in order of performance, so on a hybrid laptop the discrete GPU is first.
    Microsoft::WRL::ComPtr<IDXGIAdapter4> Adapter;
    for (uint32 AdapterIndex = 0; SUCCEEDED(DXGIFactory->EnumAdapterByGpuPreference(AdapterIndex, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&Adapter))); AdapterIndex++)
    {
        EnumeratedAdapterCount++;

        FAdapterCandidate Candidate;
        std::string RejectionReason;

        if (!EvaluateAdapterCandidate(Adapter, Candidate, RejectionReason))
        {
            const std::string AdapterName = Candidate.DeviceInfo.AdapterName.empty() ? "Unknown Adapter" : Candidate.DeviceInfo.AdapterName;
            ENGINE_LOG_WARN_TAG("D3D12RHI", "Rejected adapter '{}': {}", AdapterName, RejectionReason);

            continue;
        }

        SuitableAdapterCount++;

        if (Candidate.Score > BestCandidate.Score)
            BestCandidate = std::move(Candidate);
    }

    if (!BestCandidate.Device)
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Failed to select a D3D12 adapter! {} adapter(s) were enumerated, but none were suitable "
            "(requires Feature Level {}, Shader Model {}, Resource Binding Tier {} and Enhanced Barriers).", EnumeratedAdapterCount,
            FormatFeatureLevel(GMinimumFeatureLevel), FormatShaderModel(GMinimumShaderModel), static_cast<int32>(GMinimumResourceBindingTier));

        return false;
    }

    m_Adapter = std::move(BestCandidate.Adapter);
    m_Device = std::move(BestCandidate.Device);
    m_DeviceInfo = std::move(BestCandidate.DeviceInfo);

    ENGINE_LOG_INFO_TAG("D3D12RHI", "Selected adapter '{}' ({}) as the best candidate out of {} suitable adapter(s).", m_DeviceInfo.AdapterName,
        m_DeviceInfo.bUsesUnifiedMemoryArchitecture ? "Integrated" : "Discrete", SuitableAdapterCount);

    return true;
}

void CD3D12Device::LogDeviceInfo() const
{
    constexpr uint64 BytesPerMegabyte = 1024ull * 1024ull;

    ENGINE_LOG_INFO_TAG("D3D12RHI", "Graphics Card Information:");
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Device: {}", m_DeviceInfo.AdapterName);
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Vendor: {}", m_DeviceInfo.VendorName);
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Driver Version: {}", m_DeviceInfo.DriverVersion);
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Dedicated Video Memory: {} MB", m_DeviceInfo.DedicatedVideoMemoryBytes / BytesPerMegabyte);
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Shared System Memory: {} MB", m_DeviceInfo.SharedSystemMemoryBytes / BytesPerMegabyte);
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Max Feature Level: {}", FormatFeatureLevel(m_DeviceInfo.MaxFeatureLevel));
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Shader Model: {}", FormatShaderModel(m_DeviceInfo.ShaderModel));
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Resource Binding Tier: {}", static_cast<int32>(m_DeviceInfo.ResourceBindingTier));
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Unified Memory Architecture: {}", m_DeviceInfo.bUsesUnifiedMemoryArchitecture);
    ENGINE_LOG_INFO_TAG("D3D12RHI", "   Enhanced Barriers Supported: {}", m_DeviceInfo.bEnhancedBarriersSupported);
}

void CD3D12Device::ConfigureInfoQueue()
{
    #ifndef AMETHYST_BUILD_DISTRIBUTION
        // The info queue only exists on a device created while the debug layer was enabled.
        Microsoft::WRL::ComPtr<ID3D12InfoQueue> InfoQueue;
        if (FAILED(m_Device.As(&InfoQueue)))
        {
            ENGINE_LOG_WARN_TAG("D3D12RHI", "The D3D12 info queue is unavailable. D3D12 validation messages will not be logged.");
            return;
        }

        // ID3D12InfoQueue1 (message callbacks) needs a fairly recent Windows and Graphics Tools install. Without it, messages still go to the debugger's output window.
        if (SUCCEEDED(InfoQueue.As(&m_InfoQueue1)))
        {
            if (FAILED(m_InfoQueue1->RegisterMessageCallback(D3D12DebugMessageCallback, D3D12_MESSAGE_CALLBACK_FLAG_NONE, nullptr, &m_MessageCallbackCookie)))
            {
                ENGINE_LOG_WARN_TAG("D3D12RHI", "Failed to register the D3D12 message callback. D3D12 validation messages will only appear in the debugger's output window.");
                m_InfoQueue1.Reset();
            }
        }
        else
        {
            ENGINE_LOG_WARN_TAG("D3D12RHI", "ID3D12InfoQueue1 is unavailable on this system. D3D12 validation messages will only appear in the debugger's output window.");
        }

        // Breaking with no debugger attached just terminates the process, so only ask for a break when there's something to catch it.
        if (IsDebuggerPresent())
        {
            InfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
            InfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
        }
    #endif
}

void CD3D12Device::InitializeTracyContext()
{
    const char* ContextName = "Tracy D3D12 Context";

    m_TracyContext = TracyD3D12Context(m_Device.Get(), m_GraphicsQueue.GetHandle());

    TracyD3D12ContextName(m_TracyContext, ContextName, static_cast<uint16>(std::strlen(ContextName)));
}
