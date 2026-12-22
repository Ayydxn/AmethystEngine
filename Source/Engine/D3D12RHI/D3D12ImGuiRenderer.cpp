#include "AmethystPCH.h"
#include "D3D12ImGuiRenderer.h"
#include "D3D12CommandBuffer.h"

#include <backends/imgui_impl_dx12.h>
#include <backends/imgui_impl_sdl3.h>

CD3D12ImGuiRenderer::CD3D12ImGuiRenderer(CD3D12Context& D3D12Context)
    : m_Context(D3D12Context) {}

void CD3D12ImGuiRenderer::Initialize(const FNativeWindowHandle& NativeWindowHandle)
{
    CreateContext();

    ImGui_ImplSDL3_InitForD3D(NativeWindowHandle.SDLWindow);

    ID3D12DescriptorHeap* ResourceDescriptorHeap = m_Context.GetResourceDescriptorHeap();

    ImGui_ImplDX12_InitInfo ImGuiDirectX12InitInfo = {};
    ImGuiDirectX12InitInfo.Device = m_Context.GetDevice().GetHandle();
    ImGuiDirectX12InitInfo.CommandQueue = m_Context.GetDevice().GetGraphicsQueue().GetHandle();
    ImGuiDirectX12InitInfo.NumFramesInFlight = static_cast<int32>(m_Context.GetSwapChain().GetBufferCount());
    ImGuiDirectX12InitInfo.RTVFormat = m_Context.GetSwapChain().GetFormat();
    ImGuiDirectX12InitInfo.DSVFormat = DXGI_FORMAT_UNKNOWN;
    ImGuiDirectX12InitInfo.SrvDescriptorHeap = ResourceDescriptorHeap;
    ImGuiDirectX12InitInfo.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* ImGuiDirectX12InitInfo, D3D12_CPU_DESCRIPTOR_HANDLE* OutCPUDescriptorHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE* OutGPUDescriptorHandle)
    {
        static_cast<CD3D12DescriptorAllocator*>(ImGuiDirectX12InitInfo->UserData)->Allocate(OutCPUDescriptorHandle, OutGPUDescriptorHandle);
    };
    ImGuiDirectX12InitInfo.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo* ImGuiDirectX12InitInfo, D3D12_CPU_DESCRIPTOR_HANDLE OutCPUDescriptorHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE)
    {
        static_cast<CD3D12DescriptorAllocator*>(ImGuiDirectX12InitInfo->UserData)->Free(OutCPUDescriptorHandle);
    };
    ImGuiDirectX12InitInfo.UserData = &m_Context.GetDescriptorAllocator();

    ImGui_ImplDX12_Init(&ImGuiDirectX12InitInfo);
}

void CD3D12ImGuiRenderer::Shutdown()
{
    m_Context.WaitIdle();

    ImGui_ImplDX12_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    DestroyContext();
}

void CD3D12ImGuiRenderer::BeginFrame()
{
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    bool bShowDemoWindow = true;
    ImGui::ShowDemoWindow(&bShowDemoWindow);
}

void CD3D12ImGuiRenderer::EndFrame(ICommandBuffer& CommandBuffer)
{
    ImGui::Render();

    if (ImDrawData* DrawData = ImGui::GetDrawData())
    {
        if (DrawData->DisplaySize.x > 0.0f || DrawData->DisplaySize.y > 0.0f)
            ImGui_ImplDX12_RenderDrawData(DrawData, dynamic_cast<CD3D12CommandBuffer&>(CommandBuffer).GetHandle());
    }

    ImGuiIO& ImGuiConfig = ImGui::GetIO();
    if (ImGuiConfig.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
    }
}
