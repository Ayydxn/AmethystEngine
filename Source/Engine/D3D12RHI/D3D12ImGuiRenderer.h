#pragma once

#include "D3D12Context.h"
#include "RHICore/ImGuiRenderer.h"

class CD3D12ImGuiRenderer final : public IImGuiRenderer
{
public:
    CD3D12ImGuiRenderer(CD3D12Context& D3D12Context);
    ~CD3D12ImGuiRenderer() override = default;

    void Initialize(const FNativeWindowHandle& NativeWindowHandle) override;
    void Shutdown() override;

    void BeginFrame() override;
    void EndFrame(ICommandBuffer& CommandBuffer) override;
private:
    CD3D12Context& m_Context;
};
