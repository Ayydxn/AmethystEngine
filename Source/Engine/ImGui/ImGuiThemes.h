#pragma once

#include <imgui.h>

struct FDarkThemeColors
{
    // Backgrounds
    static constexpr ImVec4 Background = { 0.12f, 0.12f, 0.18f, 1.00f };       // Base (#1e1e2e)
    static constexpr ImVec4 BackgroundDark = { 0.09f, 0.09f, 0.15f, 1.00f };   // Mantle (#181825)
    static constexpr ImVec4 BackgroundPopup = { 0.07f, 0.07f, 0.11f, 0.96f };  // Crust (#11111b)
    static constexpr ImVec4 TitleBar = { 0.09f, 0.09f, 0.15f, 1.00f };         // Mantle (#181825)
    static constexpr ImVec4 TitleBarActive = { 0.12f, 0.12f, 0.18f, 1.00f };   // Base (#1e1e2e)

    // Frames
    static constexpr ImVec4 FrameBg = { 0.19f, 0.20f, 0.27f, 1.00f };          // Surface0 (#313244)
    static constexpr ImVec4 FrameBgHovered = { 0.25f, 0.26f, 0.35f, 1.00f };   // Surface1
    static constexpr ImVec4 FrameBgActive = { 0.31f, 0.32f, 0.42f, 1.00f };    // Surface2

    // Buttons
    static constexpr ImVec4 Button = { 0.19f, 0.20f, 0.27f, 1.00f };           // Surface0
    static constexpr ImVec4 ButtonHovered = { 0.80f, 0.65f, 0.97f, 1.00f };    // Mauve (#cba6f7)
    static constexpr ImVec4 ButtonActive = { 0.70f, 0.55f, 0.87f, 1.00f };     // Mauve (pressed)

    // Headers
    static constexpr ImVec4 Header = { 0.19f, 0.20f, 0.27f, 1.00f };           // Surface0
    static constexpr ImVec4 HeaderHovered = { 0.25f, 0.26f, 0.35f, 1.00f };    // Surface1
    static constexpr ImVec4 HeaderActive = { 0.31f, 0.32f, 0.42f, 1.00f };     // Surface2

    // Tabs
    static constexpr ImVec4 Tab = { 0.12f, 0.12f, 0.18f, 1.00f };              // Base
    static constexpr ImVec4 TabHovered = { 0.31f, 0.32f, 0.42f, 1.00f };       // Surface2
    static constexpr ImVec4 TabActive = { 0.19f, 0.20f, 0.27f, 1.00f };        // Surface0
    static constexpr ImVec4 TabUnfocused = { 0.09f, 0.09f, 0.15f, 1.00f };     // Mantle
    static constexpr ImVec4 TabUnfocusedActive = { 0.12f, 0.12f, 0.18f, 1.00f }; // Base

    // Accent
    static constexpr ImVec4 Accent = { 0.71f, 0.75f, 1.00f, 1.00f };           // Lavender (#b4befe)
    static constexpr ImVec4 AccentHovered = { 0.80f, 0.65f, 0.97f, 1.00f };    // Mauve (#cba6f7)
    static constexpr ImVec4 AccentActive = { 0.45f, 0.78f, 0.93f, 1.00f };     // Sapphire (#74c7ec)

    // Borders
    static constexpr ImVec4 Border = { 0.19f, 0.20f, 0.27f, 1.00f };           // Surface0
    static constexpr ImVec4 Separator = { 0.31f, 0.32f, 0.42f, 1.00f };        // Surface2

    // Text
    static constexpr ImVec4 Text = { 0.80f, 0.84f, 0.96f, 1.00f };             // Text (#cdd6f4)
    static constexpr ImVec4 TextDisabled = { 0.42f, 0.45f, 0.55f, 1.00f };     // Surface1

    // Scrollbar
    static constexpr ImVec4 ScrollbarBg = { 0.09f, 0.09f, 0.15f, 1.00f };      // Mantle
    static constexpr ImVec4 ScrollbarGrab = { 0.31f, 0.32f, 0.42f, 1.00f };    // Surface2
    static constexpr ImVec4 ScrollbarGrabHover = { 0.37f, 0.38f, 0.51f, 1.00f };
    static constexpr ImVec4 ScrollbarGrabActive = { 0.42f, 0.45f, 0.55f, 1.00f };

    // Misc
    static constexpr ImVec4 CheckMark = { 0.71f, 0.75f, 1.00f, 1.00f };        // Lavender
    static constexpr ImVec4 SliderGrab = { 0.45f, 0.78f, 0.93f, 1.00f };       // Sapphire
    static constexpr ImVec4 SliderGrabActive = { 0.45f, 0.78f, 0.93f, 1.00f }; // Sapphire
    static constexpr ImVec4 ResizeGrip = { 0.71f, 0.75f, 1.00f, 0.25f };       // Lavender (25%)
    static constexpr ImVec4 ResizeGripHovered = { 0.71f, 0.75f, 1.00f, 0.67f };// Lavender (67%)
    static constexpr ImVec4 ResizeGripActive = { 0.71f, 0.75f, 1.00f, 0.95f }; // Lavender (95%)
};

struct FLightThemeColors
{
    // Backgrounds
    static constexpr ImVec4 Background = { 0.941f, 0.941f, 0.941f, 1.0f };
    static constexpr ImVec4 BackgroundDark = { 0.882f, 0.882f, 0.882f, 1.0f };
    static constexpr ImVec4 BackgroundPopup = { 0.980f, 0.980f, 0.980f, 1.0f };
    static constexpr ImVec4 TitleBar = { 0.863f, 0.863f, 0.863f, 1.0f };
    static constexpr ImVec4 TitleBarActive = { 0.800f, 0.800f, 0.800f, 1.0f };

    // Frames
    static constexpr ImVec4 FrameBg = { 0.863f, 0.863f, 0.863f, 1.0f };
    static constexpr ImVec4 FrameBgHovered = { 0.800f, 0.800f, 0.800f, 1.0f };
    static constexpr ImVec4 FrameBgActive = { 0.737f, 0.737f, 0.737f, 1.0f };

    // Buttons
    static constexpr ImVec4 Button = { 0.843f, 0.843f, 0.843f, 1.0f };
    static constexpr ImVec4 ButtonHovered = { 0.765f, 0.765f, 0.765f, 1.0f };
    static constexpr ImVec4 ButtonActive = { 0.686f, 0.686f, 0.686f, 1.0f };

    // Headers
    static constexpr ImVec4 Header = { 0.835f, 0.835f, 0.835f, 1.0f };
    static constexpr ImVec4 HeaderHovered = { 0.765f, 0.765f, 0.765f, 1.0f };
    static constexpr ImVec4 HeaderActive = { 0.706f, 0.706f, 0.706f, 1.0f };

    // Tabs
    static constexpr ImVec4 Tab = { 0.835f, 0.835f, 0.835f, 1.0f };
    static constexpr ImVec4 TabHovered = { 0.745f, 0.745f, 0.745f, 1.0f };
    static constexpr ImVec4 TabActive = { 0.941f, 0.941f, 0.941f, 1.0f };
    static constexpr ImVec4 TabUnfocused = { 0.863f, 0.863f, 0.863f, 1.0f };
    static constexpr ImVec4 TabUnfocusedActive = { 0.902f, 0.902f, 0.902f, 1.0f };

    // Accent
    static constexpr ImVec4 Accent = { 0.820f, 0.360f, 0.050f, 1.0f };
    static constexpr ImVec4 AccentHovered = { 0.900f, 0.440f, 0.100f, 1.0f };
    static constexpr ImVec4 AccentActive = { 0.710f, 0.290f, 0.020f, 1.0f };

    // Borders
    static constexpr ImVec4 Border = { 0.725f, 0.725f, 0.725f, 1.0f };
    static constexpr ImVec4 Separator = { 0.784f, 0.784f, 0.784f, 1.0f };

    // Text
    static constexpr ImVec4 Text = { 0.118f, 0.118f, 0.118f, 1.0f };
    static constexpr ImVec4 TextDisabled = { 0.502f, 0.502f, 0.502f, 1.0f };

    // Scrollbar
    static constexpr ImVec4 ScrollbarBg = { 0.902f, 0.902f, 0.902f, 1.0f };
    static constexpr ImVec4 ScrollbarGrab = { 0.725f, 0.725f, 0.725f, 1.0f };
    static constexpr ImVec4 ScrollbarGrabHover = { 0.627f, 0.627f, 0.627f, 1.0f };
    static constexpr ImVec4 ScrollbarGrabActive = { 0.529f, 0.529f, 0.529f, 1.0f };

    // Misc
    static constexpr ImVec4 CheckMark = { 0.820f, 0.360f, 0.050f, 1.0f };
    static constexpr ImVec4 SliderGrab = { 0.627f, 0.627f, 0.627f, 1.0f };
    static constexpr ImVec4 SliderGrabActive = { 0.820f, 0.360f, 0.050f, 1.0f };
    static constexpr ImVec4 ResizeGrip = { 0.820f, 0.360f, 0.050f, 0.25f };
    static constexpr ImVec4 ResizeGripHovered = { 0.820f, 0.360f, 0.050f, 0.67f };
    static constexpr ImVec4 ResizeGripActive = { 0.820f, 0.360f, 0.050f, 0.95f };
};

class CImGuiThemes
{
public:
    static void ApplyDarkModeTheme();
    static void ApplyLightModeTheme();
};
