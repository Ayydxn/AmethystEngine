#pragma once

#include "Core/CoreDefines.h"
#include "Core/Events/Event.h"

#include <string>
#include <utility>

struct SDL_Window;
union SDL_Event;

enum class EWindowMode : uint8
{
    Windowed,
    WindowedFullscreen,
    Fullscreen
};

enum class EWindowSurfaceType : uint8
{
    Vulkan,
    Metal,
    External
};

struct FWindowDescription
{
    std::string Title = "Friday Night Funkin' - Amethyst Engine";
    uint32 Width = 1600, Height = 900;
    EWindowMode WindowMode = EWindowMode::Windowed;
    bool bEnableVSync = true;
    bool bEnableDecoration = true;
    bool bEnableResizing = true;
};

struct FNativeWindowHandle
{
    enum class EPlatform : uint8
    {
        Win32,
        Cocoa,
        X11,
        Wayland
    } Platform;

    union
    {
        struct { void* Hwnd; void* HInstance; } Win32;
        struct { void* NsWindow; } Cocoa;
        struct { unsigned long Window; void* Display; } X11;
        struct { void* Surface; void* Display; } Wayland;
    };

    SDL_Window* SDLWindow = nullptr;
};

class AMETHYST_API CWindow
{
    using FEventCallbackFunction = std::function<void(IEvent&)>;
public:
    CWindow() = default;
    ~CWindow();

    CWindow(const CWindow&) = delete;
    CWindow& operator=(const CWindow&) = delete;

    bool Initialize(const FWindowDescription& Description, EWindowSurfaceType WindowSurfaceType);
    void Destroy();

    // Because every window we create will have high pixel density enabled, what these two sets of functions return can differ.
    // GetWidth/GetHeight will return logical screen coordinates which is useful for things like UI.
    // GetPixelWidth/GetPixelHeight will return the size window's backing pixel buffer which is something that a Vulkan swapchain, for example, would want.

    uint32 GetWidth() const { return m_WindowState.Width; }
    uint32 GetHeight() const { return m_WindowState.Height; }
    std::pair<uint32, uint32> GetSize() const { return { m_WindowState.Width, m_WindowState.Height }; }

    uint32 GetPixelWidth() const { return m_WindowState.PixelWidth; }
    uint32 GetPixelHeight() const { return m_WindowState.PixelHeight; }
    std::pair<uint32, uint32> GetPixelSize() const { return { m_WindowState.PixelWidth, m_WindowState.PixelHeight }; }

    void HandleNativeEvent(const SDL_Event& NativeEvent, uint64 CaptureTimestampNs);

    std::pair<int32, int32> GetPosition() const;

    void Maximize() const;
    void CenterOnScreen() const;
    void Show();

    void SetEventCallbackFunction(FEventCallbackFunction EventCallbackFunction) { m_WindowState.EventCallbackFunction = std::move(EventCallbackFunction); }

    bool WantsVSync() const { return m_WindowState.bWantsVSync; }

    void SetWindowMode(EWindowMode NewWindowMode);
    void EnableResizing(bool bEnableResizing);

    const std::string& GetTitle() const { return m_WindowState.Title; }
    void SetTitle(const std::string& Title);

    bool IsShown() const { return m_WindowState.bIsShown; }

    const FWindowDescription& GetDescription() const { return m_Description; }

    float GetDisplayRefreshRate() const;

    FNativeWindowHandle GetNativeHandle() const;
protected:
    struct CWindowState
    {
        std::string Title;
        uint32 Width = 0, Height = 0;
        uint32 PixelWidth = 0, PixelHeight = 0;
        EWindowMode WindowMode = EWindowMode::Windowed;
        bool bWantsVSync = true;
        bool bIsDecorationEnabled = true;
        bool bIsResizingEnabled = true;
        bool bIsShown = false;

        FEventCallbackFunction EventCallbackFunction;
    };
protected:
    CWindowState m_WindowState = {};
    FWindowDescription m_Description = {};
private:
    SDL_Window* m_WindowHandle = nullptr;
};
