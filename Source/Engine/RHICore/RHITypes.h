#pragma once

enum class ERHIBackend
{
    Vulkan,
    Direct3D11,
    Direct3D12,
    Metal
};

enum class ERHIFrameStatus : uint8
{
    // Render this frame normally.
    Ready,

    // We have nothing to draw to right now because the window may be minimized, for example. This is not considered an error.
    NotReady,

    // Something went wrong. The failure should have already been logged and the game is starting to shut down.
    Error
};

enum class ESwapChainEvent : uint8
{
    // The swapchain was created. This typically should only happen once in the game's lifecycle.
    Created,

    // The swapchain was recreated. This could happen for a multitude reasons such as the window being resized.
    Recreated
};

enum class EPixelFormat : uint8
{
    Unknown,

    // Color
    RGBA8UNorm,
    BGRA8UNorm,
    RGBA16Float,

    // Depth
    D32Float,
    D24UNormS8UInt
};

enum class EPrimitiveTopology : uint8
{
    Points,
    Lines,
    LineStrip,
    Triangles,
    TriangleStrip,
    TriangleFan // Neither of the DirectX backends have triangle fan topology, so both of them reject it.
};

enum class ECullMode : uint8
{
    None,
    Front,
    Back,
    FrontAndBack
};

enum class EFillMode : uint8
{
    Solid,
    Wireframe
};

enum class EFrontFace : uint8
{
    Clockwise,
    CounterClockwise
};

enum class ECompareOperation : uint8
{
    Never,
    Less,
    Equal,
    LessOrEqual,
    Greater,
    NotEqual,
    GreaterOrEqual,
    Always
};

enum class EBlendFactor : uint8
{
    Zero,
    One,
    SrcColor,
    OneMinusSrcColor,
    SrcAlpha,
    OneMinusSrcAlpha,
    DstColor,
    OneMinusDstColor,
    DstAlpha,
    OneMinusDstAlpha
};

enum class EBlendOperation : uint8
{
    Add,
    Subtract,
    ReverseSubtract,
    Min,
    Max
};

inline std::string_view GetSwapChainEventString(ESwapChainEvent SwapChainEvent)
{
    switch (SwapChainEvent)
    {
        case ESwapChainEvent::Created: return "Created";
        case ESwapChainEvent::Recreated: return "Recreated";
        default: return "Unknown";
    }
}
