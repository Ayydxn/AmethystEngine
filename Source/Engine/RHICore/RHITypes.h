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
