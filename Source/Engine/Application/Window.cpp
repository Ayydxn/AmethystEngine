#include "AmethystPCH.h"
#include "Window.h"
#include "Core/Events/KeyboardEvents.h"
#include "Core/Events/MouseEvents.h"
#include "Core/Events/WindowEvents.h"

#include <backends/imgui_impl_sdl3.h>
#include <SDL3/SDL.h>

namespace
{
    uint32 SDLKeycodeToAmethystKeyCode(SDL_Keycode Key)
    {
        // Letters: SDL lowercase -> engine uppercase ASCII
        if (Key >= SDLK_A && Key <= SDLK_Z)
            return Key - 32; // 'a'(97) -> 'A'(65)

        // Printable ASCII that match directly (space=32, digits=48-57, punctuation)
        if (Key == SDLK_SPACE) return 0x20;
        if (Key == SDLK_APOSTROPHE) return 0x27;
        if (Key == SDLK_COMMA) return 0x2C;
        if (Key == SDLK_MINUS) return 0x2D;
        if (Key == SDLK_PERIOD) return 0x2E;
        if (Key == SDLK_SLASH) return 0x2F;
        if (Key >= SDLK_0 && Key <= SDLK_9) return Key; // 0x30-0x39
        if (Key == SDLK_SEMICOLON) return 0x3B;
        if (Key == SDLK_EQUALS) return 0x3D;
        if (Key == SDLK_LEFTBRACKET) return 0x5B;
        if (Key == SDLK_BACKSLASH) return 0x5C;
        if (Key == SDLK_RIGHTBRACKET) return 0x5D;
        if (Key == SDLK_GRAVE) return 0x60;

        // Navigation / function keys -> engine 0x100+ range (mirrors GLFW_KEY_* values)
        switch (Key)
        {
            case SDLK_ESCAPE: return 0x100;
            case SDLK_RETURN: return 0x101;
            case SDLK_TAB: return 0x102;
            case SDLK_BACKSPACE: return 0x103;
            case SDLK_INSERT: return 0x104;
            case SDLK_DELETE: return 0x105;
            case SDLK_RIGHT: return 0x106;
            case SDLK_LEFT: return 0x107;
            case SDLK_DOWN: return 0x108;
            case SDLK_UP: return 0x109;
            case SDLK_PAGEUP: return 0x10A;
            case SDLK_PAGEDOWN: return 0x10B;
            case SDLK_HOME: return 0x10C;
            case SDLK_END: return 0x10D;
            case SDLK_CAPSLOCK: return 0x118;
            case SDLK_SCROLLLOCK: return 0x119;
            case SDLK_NUMLOCKCLEAR: return 0x11A;
            case SDLK_PRINTSCREEN: return 0x11B;
            case SDLK_PAUSE: return 0x11C;
            case SDLK_F1: return 0x122;
            case SDLK_F2: return 0x123;
            case SDLK_F3: return 0x124;
            case SDLK_F4: return 0x125;
            case SDLK_F5: return 0x126;
            case SDLK_F6: return 0x127;
            case SDLK_F7: return 0x128;
            case SDLK_F8: return 0x129;
            case SDLK_F9: return 0x12A;
            case SDLK_F10: return 0x12B;
            case SDLK_F11: return 0x12C;
            case SDLK_F12: return 0x12D;
            case SDLK_F13: return 0x12E;
            case SDLK_F14: return 0x12F;
            case SDLK_F15: return 0x130;
            case SDLK_F16: return 0x131;
            case SDLK_F17: return 0x132;
            case SDLK_F18: return 0x133;
            case SDLK_F19: return 0x134;
            case SDLK_F20: return 0x135;
            case SDLK_F21: return 0x136;
            case SDLK_F22: return 0x137;
            case SDLK_F23: return 0x138;
            case SDLK_F24: return 0x139;
            case SDLK_KP_0: return 0x140;
            case SDLK_KP_1: return 0x141;
            case SDLK_KP_2: return 0x142;
            case SDLK_KP_3: return 0x143;
            case SDLK_KP_4: return 0x144;
            case SDLK_KP_5: return 0x145;
            case SDLK_KP_6: return 0x146;
            case SDLK_KP_7: return 0x147;
            case SDLK_KP_8: return 0x148;
            case SDLK_KP_9: return 0x149;
            case SDLK_KP_PERIOD: return 0x14A;
            case SDLK_KP_DIVIDE: return 0x14B;
            case SDLK_KP_MULTIPLY: return 0x14C;
            case SDLK_KP_MINUS: return 0x14D;
            case SDLK_KP_PLUS: return 0x14E;
            case SDLK_KP_ENTER: return 0x14F;
            case SDLK_LSHIFT: return 0x154;
            case SDLK_LCTRL: return 0x155;
            case SDLK_LALT: return 0x156;
            case SDLK_LGUI: return 0x157;
            case SDLK_RSHIFT: return 0x158;
            case SDLK_RCTRL: return 0x159;
            case SDLK_RALT: return 0x15A;
            case SDLK_RGUI: return 0x15B;
            default: return FKey::InvalidKeyCode;
        }
    }

    FKey SDLKeycodeToAmethystKey(SDL_Keycode Key)
    {
        return FKey::GetKeyFromKeyCode(SDLKeycodeToAmethystKeyCode(Key));
    }

    FKey SDLMouseButtonToAmethystKey(uint8 SDLButton)
    {
        switch (SDLButton)
        {
            case SDL_BUTTON_LEFT:   return FKeys::LeftMouseButton;
            case SDL_BUTTON_MIDDLE: return FKeys::MiddleMouseButton;
            case SDL_BUTTON_RIGHT:  return FKeys::RightMouseButton;
            case SDL_BUTTON_X1:     return FKeys::ThumbMouseButtonOne;
            case SDL_BUTTON_X2:     return FKeys::ThumbMouseButtonTwo;
            default:                return FKey {};
        }
    }
}

CWindow::~CWindow()
{
    Destroy();
}

bool CWindow::Initialize(const FWindowDescription& Description, EWindowSurfaceType WindowSurfaceType)
{
    ENGINE_LOG_INFO_TAG("Core", "Creating window '{}'... ({} x {})", Description.Title, Description.Width, Description.Height);

    m_Description = Description;

    m_WindowState.Title = Description.Title;
    m_WindowState.Width = Description.Width;
    m_WindowState.Height = Description.Height;
    m_WindowState.WindowMode = Description.WindowMode;
    m_WindowState.bWantsVSync = Description.bEnableVSync;
    m_WindowState.bIsDecorationEnabled = Description.bEnableDecoration;
    m_WindowState.bIsResizingEnabled = Description.bEnableResizing;

    const SDL_PropertiesID WindowProperties = SDL_CreateProperties();
    SDL_SetStringProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_TITLE_STRING, Description.Title.c_str());
    SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, Description.Width);
    SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, Description.Height);
    SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_X_NUMBER, SDL_WINDOWPOS_CENTERED);
    SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_Y_NUMBER, SDL_WINDOWPOS_CENTERED);
    SDL_SetBooleanProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_BORDERLESS_BOOLEAN, !Description.bEnableDecoration);
    SDL_SetBooleanProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_RESIZABLE_BOOLEAN, Description.bEnableResizing);
    SDL_SetBooleanProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, true);
    SDL_SetBooleanProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_HIGH_PIXEL_DENSITY_BOOLEAN, true);

    switch (WindowSurfaceType)
    {
        case EWindowSurfaceType::Vulkan:
        {
            SDL_SetBooleanProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_VULKAN_BOOLEAN, true);
            break;
        }

        case EWindowSurfaceType::Metal:
        {
            SDL_SetBooleanProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_METAL_BOOLEAN, true);
            break;
        }

        case EWindowSurfaceType::External:
        {
            SDL_SetBooleanProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_EXTERNAL_GRAPHICS_CONTEXT_BOOLEAN, true);
            break;
        }
    }

    m_WindowHandle = SDL_CreateWindowWithProperties(WindowProperties);
    SDL_DestroyProperties(WindowProperties); // Guarantees the properties are always destroyed even if window creation fails.

    if (!m_WindowHandle)
    {
        ENGINE_LOG_ERROR_TAG("Core", "Failed to create window '{}'! ({})", m_Description.Title, SDL_GetError());
        return false;
    }

    SetWindowMode(m_Description.WindowMode);

    // With high pixel density enabled, the pixel size can differ from the requested window size, so query it rather than assuming that they're the same.
    int32 PixelWidth = 0, PixelHeight = 0;
    SDL_GetWindowSizeInPixels(m_WindowHandle, &PixelWidth, &PixelHeight);

    m_WindowState.PixelWidth = static_cast<uint32>(PixelWidth);
    m_WindowState.PixelHeight = static_cast<uint32>(PixelHeight);

    return true;
}

void CWindow::Destroy()
{
    if (m_WindowHandle)
    {
        SDL_DestroyWindow(m_WindowHandle);

        m_WindowHandle = nullptr;
    }
}

void CWindow::HandleNativeEvent(const SDL_Event& NativeEvent, uint64 CaptureTimestampNs)
{
    if (!m_WindowState.EventCallbackFunction)
        return;

    // TODO: (Ayydxn) Move this out of here if we even can.
    ImGui_ImplSDL3_ProcessEvent(&NativeEvent);

    switch (NativeEvent.type)
    {
        case SDL_EVENT_KEY_DOWN:
        {
            CKeyPressedEvent KeyPressedEvent(SDLKeycodeToAmethystKey(NativeEvent.key.key), NativeEvent.key.repeat, CaptureTimestampNs);
            m_WindowState.EventCallbackFunction(KeyPressedEvent);

            break;
        }

        case SDL_EVENT_KEY_UP:
        {
            CKeyReleasedEvent KeyReleasedEvent(SDLKeycodeToAmethystKey(NativeEvent.key.key), CaptureTimestampNs);
            m_WindowState.EventCallbackFunction(KeyReleasedEvent);

            break;
        }

        case SDL_EVENT_TEXT_INPUT:
        {
            // SDL_EVENT_TEXT_INPUT gives UTF-8. Fire one KeyTyped per codepoint.
            // For the common case of ASCII the first byte is the codepoint.
            const uint32 Codepoint = static_cast<uint8>(NativeEvent.text.text[0]);

            CKeyTypedEvent KeyTypedEvent(Codepoint, CaptureTimestampNs);
            m_WindowState.EventCallbackFunction(KeyTypedEvent);
            break;
        }

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        {
            CMouseButtonPressedEvent MouseButtonPressedEvent(SDLMouseButtonToAmethystKey(NativeEvent.button.button), CaptureTimestampNs);
            m_WindowState.EventCallbackFunction(MouseButtonPressedEvent);

            break;
        }

        case SDL_EVENT_MOUSE_BUTTON_UP:
        {
            CMouseButtonReleasedEvent MouseButtonReleasedEvent(SDLMouseButtonToAmethystKey(NativeEvent.button.button), CaptureTimestampNs);
            m_WindowState.EventCallbackFunction(MouseButtonReleasedEvent);

            break;
        }

        case SDL_EVENT_MOUSE_MOTION:
        {
            CMouseMovedEvent MouseMovedEvent(NativeEvent.motion.x, NativeEvent.motion.y);
            m_WindowState.EventCallbackFunction(MouseMovedEvent);

            break;
        }

        case SDL_EVENT_MOUSE_WHEEL:
        {
            CMouseScrolledEvent MouseScrolledEvent(NativeEvent.wheel.x, NativeEvent.wheel.y);
            m_WindowState.EventCallbackFunction(MouseScrolledEvent);

            break;
        }

        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        {
            CWindowCloseEvent WindowCloseEvent;
            WindowCloseEvent.TimestampNs = CaptureTimestampNs;

            m_WindowState.EventCallbackFunction(WindowCloseEvent);
            break;
        }

        case SDL_EVENT_WINDOW_MINIMIZED:
        {
            CWindowMinimizeEvent WindowMinimizeEvent(true);
            m_WindowState.EventCallbackFunction(WindowMinimizeEvent);

            break;
        }

        case SDL_EVENT_WINDOW_RESTORED:
        {
            CWindowMinimizeEvent WindowMinimizeEvent(false);
            m_WindowState.EventCallbackFunction(WindowMinimizeEvent);

            break;
        }

        case SDL_EVENT_WINDOW_RESIZED:
        {
            m_WindowState.Width = static_cast<uint32>(NativeEvent.window.data1);
            m_WindowState.Height = static_cast<uint32>(NativeEvent.window.data2);

            CWindowResizeEvent WindowResizeEvent(m_WindowState.Width, m_WindowState.Height);
            m_WindowState.EventCallbackFunction(WindowResizeEvent);

            break;
        }

        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        {
            m_WindowState.PixelWidth = static_cast<uint32>(NativeEvent.window.data1);
            m_WindowState.PixelHeight = static_cast<uint32>(NativeEvent.window.data2);

            CWindowPixelSizeChangedEvent WindowPixelSizeChangedEvent(m_WindowState.PixelWidth, m_WindowState.PixelHeight);
            m_WindowState.EventCallbackFunction(WindowPixelSizeChangedEvent);

            break;
        }

        case SDL_EVENT_WINDOW_FOCUS_GAINED:
        {
            CWindowFocusEvent WindowFocusEvent;
            m_WindowState.EventCallbackFunction(WindowFocusEvent);

            break;
        }

        case SDL_EVENT_WINDOW_FOCUS_LOST:
        {
            CWindowLostFocusEvent WindowLostFocusEvent;
            m_WindowState.EventCallbackFunction(WindowLostFocusEvent);

            break;
        }

        default: break;
    }
}

std::pair<int32, int32> CWindow::GetPosition() const
{
    int32 XPosition, YPosition;
    SDL_GetWindowPosition(m_WindowHandle, &XPosition, &YPosition);

    return { XPosition, YPosition };
}

void CWindow::Maximize() const
{
    SDL_MaximizeWindow(m_WindowHandle);
}

void CWindow::CenterOnScreen() const
{
    SDL_SetWindowPosition(m_WindowHandle, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}

void CWindow::Show()
{
    if (m_WindowState.bIsShown)
        return;

    SDL_ShowWindow(m_WindowHandle);
    SDL_RaiseWindow(m_WindowHandle);

    m_WindowState.bIsShown = true;
}

void CWindow::SetWindowMode(EWindowMode NewWindowMode)
{
    m_WindowState.WindowMode = NewWindowMode;

    switch (NewWindowMode)
    {
        case EWindowMode::Windowed:
        {
            SDL_SetWindowFullscreen(m_WindowHandle, false);

            break;
        }

        case EWindowMode::WindowedFullscreen:
        {
            SDL_SetWindowFullscreen(m_WindowHandle, false);

            const SDL_DisplayID WindowDisplay = SDL_GetDisplayForWindow(m_WindowHandle);
            SDL_Rect DisplayBounds;
            SDL_GetDisplayBounds(WindowDisplay, &DisplayBounds);

            SDL_SetWindowBordered(m_WindowHandle, false);
            SDL_SetWindowPosition(m_WindowHandle, DisplayBounds.x, DisplayBounds.y);
            SDL_SetWindowSize(m_WindowHandle, DisplayBounds.w, DisplayBounds.h);

            break;
        }

        case EWindowMode::Fullscreen:
        {
            SDL_SetWindowFullscreen(m_WindowHandle, true);

            break;
        }
    }
}

void CWindow::EnableResizing(bool bEnableResizing)
{
    SDL_SetWindowResizable(m_WindowHandle, bEnableResizing);

    m_WindowState.bIsResizingEnabled = bEnableResizing;
}

void CWindow::SetTitle(const std::string& Title)
{
    SDL_SetWindowTitle(m_WindowHandle, Title.c_str());

    m_WindowState.Title = Title;
}

float CWindow::GetDisplayRefreshRate() const
{
    const SDL_DisplayID WindowDisplayID = SDL_GetDisplayForWindow(m_WindowHandle);
    if (WindowDisplayID == 0)
        return 0.0f;

    const SDL_DisplayMode* DisplayMode = SDL_GetCurrentDisplayMode(WindowDisplayID);
    if (!DisplayMode)
        return 0.0f;

    return DisplayMode->refresh_rate;
}

FNativeWindowHandle CWindow::GetNativeHandle() const
{
    FNativeWindowHandle NativeWindowHandle;
    NativeWindowHandle.SDLWindow = m_WindowHandle;

    #ifdef AMETHYST_PLATFORM_WIN64
        const SDL_PropertiesID WindowProperties = SDL_GetWindowProperties(m_WindowHandle);

        NativeWindowHandle.Platform = FNativeWindowHandle::EPlatform::Win32;
        NativeWindowHandle.Win32.Hwnd = SDL_GetPointerProperty(WindowProperties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
        NativeWindowHandle.Win32.HInstance = SDL_GetPointerProperty(WindowProperties, SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER, nullptr);
    #endif

    return NativeWindowHandle;
}
