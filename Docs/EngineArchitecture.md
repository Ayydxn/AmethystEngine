<h1 align="center">🏗️ Amethyst Engine Architecture Outline</h1>

<p align="center">This document provides a full walkthrough of how Amethyst Engine is structured, starting at the build system and how everything is built, all the way up to getting a frame rendered on your screen.</p>

---

## 📋 Table of Contents

1. [Build System](#1-build-system)
   * 1.1 [Project Layout](#11-project-layout)
   * 1.2 [Dependencies](#12-dependencies)
   * 1.3 [Build Configuration](#13-build-configuration)
2. [Source Code Layout](#2-source-code-layout)
3. [Core Foundation](#3-core-foundation)
4. [The Entry Point](#4-the-entry-point)
5. [The Engine Loop](#5-the-engine-loop)
6. [The Application and Game Window](#6-the-application-and-game-window)
7. [Engine Context](#7-engine-context)
8. [The Game Layer](#8-the-game-layer)
9. [Events](#9-events)
10. [Input System](#10-input-system)
11. [Rendering](#11-rendering)
    * 11.1 [The RHI](#111-the-rhi)
    * 11.2 [Shaders and Pipelines](#112-shaders-and-pipelines)
    * 11.3 [Textures](#113-textures)
12. [Dear ImGui](#12-dear-imgui)
13. [The Lifecycle of One Frame](#13-the-lifecycle-of-one-frame)

---

## 1. Build System

Amethyst Engine uses [Premake](https://premake.github.io/) as its build system. Why not use something more "industry standard" like CMake, you might ask? Mainly personal preference and simplicity. CMake is highly verbose, and I've consistently had more problems than success when working with it.

Premake is more lightweight and a lot easier to set up, uses a really simple language in Lua and is very extensible. Additionally, using the Lua standard library within Premake scripts is allowed, so adding whatever custom functionality we may need is straightforward.

### 1.1 Project Layout

From here on, you'll need to be able to easily distinguish between the "engine" and the "game" when these terms are used. "Engine" refers to Amethyst Engine (located in `Source/Engine`), which is the core game engine that the Friday Night Funkin' "Game" (located in `Source/Game`) is built on. Then, whenever you see a general term like "project", it'll usually refer to the two of them together.

The project uses a straightforward three-tier dependency flow between third-party dependencies, the engine and the game as seen below.

```mermaid
flowchart TD
    Dependencies["Third-Party Dependencies (SDL3, ImGui, Slang, spdlog, glm, etc.)"]
    Dependencies-->Engine["Amethyst Engine\n(Shared Library)"]
    Engine-->Game["Friday Night Funkin'\n(Game Executable)"]
```

Preferably, each link in this chain should only reference things from the link before it. So, for example, our code in the Game project shouldn't be referencing and using SDL3 types and functions directly. It always should use whatever wrapper that the engine provides such as `CWindow::Maximize()` over directly calling `SDL_MaximizeWindow()` whenever possible.

This can't be enforced all the time however as seen with how game code references and uses GLM types and functions directly as it's the main math library that is used.

### 1.2 Dependencies

Dependencies are always vendored into the project with them being placed in their own separate folder inside `Source/ThirdParty`. This is because I find this workflow a lot simpler over using and managing something like Git submodules or a package manager.

This, however, does mean that you should avoid editing vendored dependency files such as header files by any means necessary. Doing that will cause deviations from the main, upstream source code and can make updating those dependencies later on challenging.

Before dependencies can actually be used, they first must be registered inside our [dependencies Premake script](../Build/Dependencies.lua).

```lua
-- Dependency Registration Example --

Register("MyDependency", {
    IncludePaths = { ThirdPartyFolder .. "MyDependency/Include" },

    Platforms = {
        Windows = {
            LibraryPaths = { ThirdPartyFolder .. "MyDependency/Lib/Win64" },
            Links = { ThirdPartyFolder .. "MyDependency/Lib/Win64/MyDependency.lib" }
        }
    }
})
```

For dependencies which are built from source alongside the engine and game and linked in from the built library, you'll want to declare a link on itself like this.

```lua
Register("ImGui", {
    IncludePaths = { ThirdPartyFolder .. "ImGui" },

    -- Allows dependents to link against the ImGui project.
    -- You could also declare the link in the dependent project itself,
    -- but this is preferred as it keeps everything in one place.
    Links = { "ImGui" }
})
```

Then individual projects must use either the `Include` or `IncludeDependencies` functions to actually make use of it.

```lua
-- Somewhere in a project's premake5.lua file

Include("MyDependency")

-- Alternatively if including multiple dependencies
IncludeDependencies({ "MyDependency", "SomeOtherDependency" })

-- Or you can use every dependency registered prior to calling this
IncludeAllDependencies()
```

Below is a table of the third-party dependencies that are currently used by the project. (Note that depending on when you're reading this, this may be out of date. You can refer to our aforementioned dependencies Premake script or the contents of the `Source/ThirdParty` folder)

| Dependency | Used For |
|---------|----------|
| [SDL3](https://wiki.libsdl.org/SDL3/FrontPage) | Windowing and Input |
| [spdlog](https://github.com/gabime/spdlog)| Logging |
| [GLM](https://github.com/g-truc/glm) | Math |
| [Slang](https://shader-slang.org/) | The main shader language |
| [DirectX 12 Agility SDK](https://devblogs.microsoft.com/directx/gettingstarted-dx12agility/) | Used over the Windows provided D3D12 runtime for stability and newer features |
| [D3D12 Memory Allocator](https://gpuopen.com/d3d12-memory-allocator/) | Simplifies memory allocation and management in D3D12 |
| [Dear ImGui](https://github.com/ocornut/imgui) | Debug and Tooling UI |
| [stb_image](https://github.com/nothings/stb/tree/master) | Image decoding |
| [Khronos Texture](https://github.com/khronosgroup/ktx-software) | KTX2 texture compression |

### 1.3 Build Configuration

These are the main build configurations that are available for use during development. They each also provide their own macro, so you can optionally compile code depending on the active configuration.

| Configuration Name | Macro  | Purpose |
|------------------- |---|--------         |
| Debug | `AMETHYST_BUILD_DEBUG`   | Provides maximum debugging capabilities, hence the name. Optimizations are disabled and full debug symbols are generated for accurate line-by-line debugging.         |
| Development | `AMETHYST_BUILD_DEVELOPMENT`  | Combines the production-speed code optimization as you would see in something like Distribution with full debug symbols, allowing you to trace real-world latency while keeping the debugger attachable.         |
| Release | `AMETHYST_BUILD_RELEASE`  | Similar to Development, but now with Link Time Optimization enabled. Debug symbols are still active here.         |
| Distribution | `AMETHYST_BUILD_DISTRIBUTION`   | Optimizes code for absolute maximum runtime performance and minimum input latency. These builds are meant for end users/players and should **not** be used for full-fledged debugging in any capacity.         |

In addition to those, here are some other important macros that you should be aware of.

| Definition | Meaning |
|------------|---------|
| `AMETHYST_API` | A wrapper macro over the platform specific convention for importing/exporting symbols. |
| `AMETHYST_EXPORT_LIBRARY` | Its definition controls what `AMETHYST_API` expands to. (e.g. either `__declspec(dllexport)` or `__declspec(dllimport)` on Windows) |
| `AMETHYST_PLATFORM_WIN64` | We're currently building for 64-bit Windows 10/11. |
| `AMETHYST_PLATFORM_MAC` | We're currently building for MacOS. |
| `AMETHYST_PLATFORM_LINUX` | We're currently building for Linux.|

---

## 2. Source Code Layout

```
Source/
├── Engine/
│   ├── Application/   Application and window
│   ├── Asset/         Asset manager
│   ├── Core/          Core game engine definitions/functional (e.g Custom types, event system, logging, frame pacing)
│   ├── D3D12RHI/      DirectX 12 rendering backend
│   ├── Engine/        Game engine utilities
│   ├── External/      Third-party implementation files
│   ├── ImGui/         ImGui utilites
│   ├── Input/         Input system
│   ├── Launch/        Entry point and engine loop
│   ├── RHICore/       graphics API-independent interfaces
│   ├── Renderer/      High-level rendering API
│   └── Utils/         General utilities
└── Game/              The Friday Night Funkin' game
```

Game assets that are loaded at runtime live in `Assets/` in the assets directory, outside of `Source/`. This also includes the original Friday Night Funkin' [game assets](https://github.com/FunkinCrew/funkin.assets/tree/main) and [art](https://github.com/FunkinCrew/funkin.art/tree/main) that you download during initial project setup.

On which note, the reason why we do that to get the game assets is to avoid any potential legal problems that come with the licensing and redistribution of those assets. As such, they **must never** be committed to this repository or distributed as part of game builds. They **must always** be obtained from The Funkin' Crew's official, public GitHub repositories containing them.

---

## 3. Core Foundation

Some important core functionality/definitions that you need to be aware of.

* **Types and Exports** - `Core/CoreTypes.h` defines `int8` to `int64` and `uint8` to `uint64`. `Core/CoreDefines.h` defines the `AMETHYST_API` macro.
* **Precompiled Header** - The globally used precompiled header file is `AmethystPCH.h`. It looks as you would expect any PCH to with it holding common standard headers, some core headers and some platform specific headers (like `Windows.h` on Windows).
* **Logging** - Done using the `CLogging` class which wraps spdlog with two loggers, one for the engine and one for the game.
* **Assertions** - `assert*` macros are active in non-Distribution builds only. `verify*` macros are always active.
* **Command Line Arguments** - Command line argument parsing is done using the `CCommandLine` class. It keeps only arguments that start with `-`. It offers `Flag("windowed")` and typed `Value("ResolutionX", &Width)` for `-Name=Value` arguments.
* **Paths** (`CPaths`) resolves and stores some important directories used by the engine and game when either of them are trying to read or write files.

---

## 4. The Entry Point

Alright, with all that foundation stuff out the way, now we can begin going through how exactly we go from the main function to the game itself. So, of course, let's start at the main function itself.

The game doesn't declare and implement its own main function. It's actually defined by the engine and provided to the game.

`Launch/LaunchEntryPoint.h` defines the main function and this is what game clients include to get a main function.

The flowchart below describes the entire game engine loop lifecycle.

```mermaid
flowchart TD
    WinMain(["WinMain<br/>(Windows)"])
    Main(["main<br/>(other platforms)"])
    GuardedMain["GuardedMain<br/><i>LaunchEngineLoop.cpp</i>"]
    Create["Create CAmethystEngineLoop"]
    Init["PreInitialize/Initialize"]
    InitOk{"Succeeded?"}
    Running{"Was shutdown requested?"}
    Tick["Tick"]
    ShutdownFail["Shutdown"]
    ShutdownOk["Shutdown"]
    ReturnFail(["Return 1"])
    ReturnOk(["Return 0"])

    WinMain --> GuardedMain
    Main --> GuardedMain
    GuardedMain --> Create --> Init --> InitOk

    InitOk -->|No| ShutdownFail --> ReturnFail
    InitOk -->|Yes| Running

    Running -->|No| Tick
    Tick --> Running
    Running -->|Yes| ShutdownOk --> ReturnOk
```

Both main functions pass `GuardedMain` a pointer to `CreateGameInstance` which is a function that the engine declares and each game client defines either manually or using the `IMPLEMENT_AMETHYST_GAME` macro.

```cpp
// Using the macro
IMPLEMENT_AMETHYST_GAME(CMyAmethystGame)

// Or writing it out manually
std::unique_ptr<CAmethystGame> CreateGameInstance(CEngineContext& EngineContext)
{
    return std::make_unique<CMyAmethystGame>(EngineContext);
}
```

This is what allows the engine to create instances of CAmethystGame subclasses that it knows nothing about. If `CreateGameInstance` isn't implemented whether through the macro or manually, builds will fail at link.

`GuardedMain` returns `1` if startup fails and `0` after a normal exit. It calls `Shutdown` in both cases.

---

## 5. The Engine Loop

`CAmethystEngineLoop` (`Launch/AmethystEngineLoop.cpp/.h`) is what drives the lifecycle and loop of both the game and the engine. It's responsible for initializing core engine systems, creating the application and its window, creating the game instance, ticking, rendering and shutting down the game and those engine systems. 

### PreInitialize

Parses the command line, resolves paths, then starts logging.

### Initialize

1. Selects the RHI backend.
2. Initializes the application which initializes SDL and creates the window.
3. Initializes the engine context.
4. Registers its own event listeners for window resizes, minimizes and closes.
5. Creates the game instance and initializes it.
6. Starts the frame pacer.

### Tick

One pass of the loop:

1. Sleep until the next tick or render is due.
2. Pump SDL events. This happens on every pass.
3. If a **tick** is due, poll gamepads, tick the game instance, then advance the input state.
4. If a **render** is due and the window is not minimized, begin the frame and present after all render commands have been submitted.
5. Publish frame statistics.

### Shutdown

Waits for the GPU, destroys the game, then shuts down the engine context, application and logging, in that order. The game goes first so its GPU resources are released while the RHI still exists.

### Frame Pacing

The `CFramePacer` class is our way of controlling how many times per second the engine and game are allowed to tick or render. More details on it can be found in the comments in its header file.

| Action | Rate |
|------|------|
| Tick | 240 times per second |
| Render | Capped at 240 by default, but can be uncapped |

It sleeps for most of the wait using a high-resolution timer available to us on the current platform, then spins for the last 2 ms for precision. It has no accumulator, so missed ticks are not made up, and `Tick` always receives a delta of 1/240 s.

---

## 6. The Application and Game Window

`CApplication` is the class that initializes SDL, creates and owns the game window and pumps SDL event messages. For each SDL event it forwards a copy to ImGui, handles gamepad events itself and passes everything else to `CWindow`.

`CWindow` wraps an SDL window and translates SDL events into engine events. You can look at the `FWindowDescription` struct to see the default values used when creating a window.

The game window always uses high pixel density, so it stores and provides two versions of its "size":

- `GetWidth` / `GetHeight`: Logical screen coordinates.
- `GetPixelWidth` / `GetPixelHeight`: The size of the backing pixel buffer. This is what something like a swap chain would use.

It also exposes `GetNativeHandle()` for getting the native window handle on the current platform as well as the raw `SDL_Window` pointer.

---

## 7. Engine Context

The previous sections would've mentioned this a few times, and you're probably wondering what an "engine context" even is. Put simply, "engine context" refers to the class `CEngineContext` which is responsible for the ownership, initialization and shutdown of core engine systems like the input system and renderer. It is also the means by which both the engine itself and the game access and use these systems. 

---

## 8. The Game Layer

As discussed earlier, the `CAmethystGame` class is the base class that all clients of the engine use to implement their game. It provides the following methods for writing game logic in, all of which have default implementations.

| Method | Called | Purpose |
|--------|--------|---------|
| `Initialize()` | Once after engine initialization| Load resources, configs, initialize game systems, etc. Return `false` to abort startup. |
| `Tick(DeltaTime)` | 240 times a second | Game simulation. Return `ETickResult::Exit` to quit. |
| `Render()` | Each rendered frame | Drawing only. |

It also provides the `GetEngineContext()` method as a way of getting access to the engine systems.

---

## 9. Events

The event system is located inside of `Engine/Core/Events`. To create a new event, you extend the `IEvent` interface and use the `SET_CLASS_EVENT_TYPE` and `SET_CLASS_EVENT_CATEGORY` macros to give it a type and category. If a type or category that best fits your event doesn't exist, you'll have to add it to the `EEventType` or `EEventCategory` enums.

`CEventBroadcaster` sends each event to listeners with ordered priority, **lowest first**. A listener can mark an event handled to stop it from propagating further.

`CEventDispatcher` routes an event to a handler for its concrete type:

```cpp
CEventDispatcher Dispatcher(Event);
Dispatcher.Dispatch<CWindowCloseEvent>([this](CWindowCloseEvent&)
{
    bIsShutdownRequested = true;
    return true; // Handled. Doesn't propagate to other listeners.
});
```

There is no event queue meaning that the delivery of events is immediate.

---

## 10. Input System

The input system lives entirely within the `CInputSystem` class. Its primary job is to listen for events and keep state that the game can poll.

It provides:
* Functions for checking whether a key, mouse button or gamepad button was just pressed, is being held or was just released.
* Functions for getting the current mouse position, per-tick movement and scrolling
* Polling up to 4 gamepads at once with support for dead zones.
* Named input actions and axes that can be bound to keys, mouse buttons or gamepad controls.
* Timestamped inputs which are presses and releases since the last tick, each with a nanosecond timestamp.

"Pressed" and "Released" states last until the end of the next tick, so the game sees them even though events arrive between ticks.

---

## 11. Rendering

Time for my personal favorite system within any game engine: **the renderer.**

Despite the fact that we have SDL3 as a dependency, and we could use APIs like SDL_Renderer or even SDL_GPU, we instead opt to implement the renderer ourselves so that we can have full control over everything that happens and leave room in the future for potential optimizations and integrating newer graphics API features.

Currently, we only target desktop and mobile graphics APIs like Vulkan and DirectX, but this approach allows us to integrate support for any other graphics API that we want like those you would use when writing homebrew games for legacy consoles like the 3DS.

Amethyst's renderer is split into three main layers:
1. The high-level rendering API (Classes like `CRenderer` and `CRenderer2D`)
2. The RHI which defines abstractions for graphics API concepts like textures and buffers
3. Per-graphics API implementations of those RHI abstractions.

```mermaid
flowchart TD
    Renderer["High-level Renderer\n(CRenderer, CRenderer2D)"]
    RHI["RHI\n(Base interfaces)"]
    
    Renderer-->RHI
    RHI-->VulkanRHI["Vulkan RHI"]
    RHI-->D3D11RHI["DirectX 11 RHI"]
    RHI-->D3D12RHI["DirectX 12 RHI"]
    RHI-->MetalRHI["Metal RHI"]
```

At the highest level, the main thing you need to know is that the game primarily uses a bindless 2D batch renderer which is implemented in the `CRenderer2D` class. 

### 11.1 The RHI

In case you're unfamiliar, a RHI, which stands for Render Hardware Interface, is an abstraction layer which graphics applications like game engines use to decouple graphics concepts like vertex buffers from their actual implementation. The main goal of any RHI is to be able to describe the same exact scene to it and no matter which graphics API backend you use, you see the same thing on your screen every time. 

All of the RHI interfaces can be found in the `RHICore/` folder.  Most RHI interfaces are expected to provide a free-form factory function for creating instances of them and an implementation of said interface exists for every available graphics API that we target. (Refer to the `ERHIBackend` enum in `RHITypes.h` for those aforementioned graphics APIs).

### 11.2 Shaders and Pipelines

All of our shaders are written in [**Slang**](https://shader-slang.org/). They are located in the `Assets/Shaders/` folder.

Shader compilation mainly happens in the `CShaderCompiler` class which handles creating a Slang session, destroying that at shutdown down and providing functions to compile shaders either from a file or a string. It also handles determining what bytecode format shaders compile down to based on the active graphics API.

When a shader is compiled for the first time, two main things happen:
1. Using Slang's reflection API, reflection is performed on the compiled bytecode to see what resources it declares and uses like uniform buffers. This reflection is fed to the graphics API so that it may use it during the creation of graphics or compute pipelines. For example, Vulkan would use this information when setting up a `VkPipelineLayout`.
2. The shader bytecode and its reflection data is cached on disk so that it may be used later. The cache file is stored on a per-graphics API basis (refer to `CPaths::GetShaderCacheDirectory`), so that you don't have to recompile every shader each time you switch graphics APIs. Otherwise, they would cancel each other out by overwriting the same files since they share the same folder. Additionally, the cache can also be invalidated by changing a shader's source code or changing the format/layout of the cache file (refer to the `CShaderCache` class).

Some of the other classes you should be aware of are:

* `CShaderCache` - The entire shader caching system.
* `CShaderLibrary` - Stores shaders by name and lets you retrieve them for use later.
* `CShaderReflection` - The entire shader reflection system.
* `CGraphicsPipelineManager` - Creates graphics pipelines from an `FGraphicsPipelineDescription` and reuses one when an identical description already exists. Also allows for retrieving pipelines by name.

### 11.3 Textures

Textures are handled similarly to shaders. We have dedicated systems for loading them in and optionally caching them on disk.

That last part probably makes you wonder, "how do you cache a texture?" The answer is that Amethyst uses something called [Khronos Texture (KTX)](https://www.khronos.org/ktx/). Instead of storing raw image files that need to be decoded on the CPU, we use KTX to convert and compress them into a GPU-native format. This lets us save on both disk space and VRAM all while the texture still retains nearly all of its original visual quality.

This is especially useful for a vector art, spritesheet based game like Friday Night Funkin'. However, for textures that need to stay completely uncompressed like anything containing pixel art, we avoid this process entirely.

Additionally, a texture's cache filename includes a hash of its relative path in the assets directory, and the file itself stores a hash of its contents. So, updating a texture's image automatically triggers a rebuild of its cache file.

Textures are loaded using the `CTextureImporter` class which is located in the engine's `Asset` folder. Its functions produce instances of the `FTextureData` struct which is then supplied to the RHI's `CreateTexture` function. It is also responsible for handling the reading and writing of texture cache files when loading them.

```mermaid
flowchart TD
    A[Image File] --> B[Compute Source Hash]
    B --> C{Valid .aetc Cache?}
    C -- Yes --> D[Transcode to BC7]
    C -- No --> E["Decode Image (stb_image)"]
    E --> F[Pad to Multiple of 4]
    F --> G["Compress (KTX2: UASTC + Zstd)"]
    G --> H[Write .aetc Cache]
    G --> D
    D --> I[Output BC7 FTextureData]

```

When importing textures, you can configure whether they are loaded with linear or nearest filtering:

- **Linear** - Textures are compressed to BC7 by default. The original size is kept as the "content size" so padding is never drawn.
- **Nearest** - Used for textures that must never be compressed like pixel art. You can also set `bShouldCompress` to false for the same behavior.

---

## 12. Dear ImGui

ImGui is used for debug UI and displaying other information that only really matters to developers like performance statistics and profiling data. Additionally, we use the [docking branch](https://github.com/ocornut/imgui/tree/docking) of ImGui.

ImGui is built from source alongside everything else and linked in as a static library. The necessary backends that are needed on each platform are also compiled in as well. 

In relation to ImGui, there's only really two things that you need to know about:
1. The `ImGui` folder inside the engine project mainly just contains ImGui utilities such as for fonts and theming.
2. The `IImGuiRenderer` interface in `RHICore` is where ImGui gets initialized. Graphics APIs also have to implement this interface so that it can be used for rendering ImGui.

---

## 13. The Lifecycle of One Frame

```
CAmethystEngineLoop::Tick
 ├─ FramePacer.WaitForNextDeadline
 ├─ Application.PumpMessages          SDL → events → ImGui, input, loop
 ├─ [tick due]   Game::Tick
 └─ [render due] Renderer.BeginFrame  apply resize, wait for frame, clear
                 Game::Render         Renderer2D batches and draws
                 ImGui
                 Renderer.EndFrame    submit and present
```
