<h1 align="center">⚒️ Building Amethyst Engine</h1>

<p align="center">This document provides comprehensive instructions for building the project from source.</p>
<p align="center">Please note that this will only contain instructions for whatever platforms are currently officially supported. For any other platforms, you'll have to figure it out yourself.</p>

---

## 📋 Table of Contents

- [Supported Platforms](#supported-platforms)
- [Prerequisites](#prerequisites)
- [Building The Project](#building-the-project)
- [Running the Game](#running-the-game)

## Supported Platforms

Below is a table listing all of the platforms that we target (or at least plan to) and their current support status.

Platforms that are at least partially supported should contain build instructions within this guide. Otherwise, as said earlier, it'll be on you to figure out how to get everything built.

| Platform | Support Status |
|----------|--------|
| 🪟 Windows 10/11 | ✅ Supported |
| 🍎 macOS | 🚧 Unsupported |
| 🐧 Linux | 🚧 Unsupported |
| 🤖 Android | 🚧 Unsupported |
| 📱 iOS | 🚧 Unsupported |

## Prerequisites

### 🌐 Common (All Platforms)

| Tool | Version | Download Link | Notes |
| :--- | :--- | :--- | :--- |
| **Git** | Latest | [Download](https://git-scm.com/) | Self-explanatory. |
| **Python** | 3.8+ | [Download](https://www.python.org/downloads/) | The script used to download the original game's assets is written in Python.|

### 🪟 Windows 10/11

| Tool                   | Version      | Download Link | Notes                                                                               |
|------------------------|--------------|---------------|-------------------------------------------------------------------------------------|
| **Visual Studio 2026** | Community+   | [Download](https://visualstudio.microsoft.com/downloads/) | **Required:** Desktop development with C++ workload (**MSVC v145 toolset**) and Windows 10/11 SDK. |
| **JetBrains Rider (Optional)**             | 2025.3 or later | [Download](https://www.jetbrains.com/rider/) | Alternative IDE to Visual Studio, but you'll still need MSVC and the Windows SDK from Visual Studio installed.                                        |

## Building The Project

Building the project on every supported platform follows the same core steps with some differences for specific platforms: **Clone the repository, run the setup script and build.**

### Step 1 - Clone the Repository

```batch
git clone https://github.com/Ayydxn/AmethystEngine.git
cd AmethystEngine
```

### Step 2 - Download Game Assets and Generate Project Files

You can now run the automated setup script for your platform. All this does is fetch the original game's assets that it needs from the official repositories and generates the project files needed for building.

#### 🪟 Windows 10/11

```batch
.\Setup.bat
```

---

If you want to run these steps individually (or need to redownload the assets/re-generate project files later), you can run the following:

##### 📥 Download Game Assets

```batch
py -3 Scripts\funkin_assets_downloader.py # Windows
```

This script does take some command line arguments:

* `--force`: Forces a redownload of all assets even if they're up to date.
* `--only`: Only downloads the assets from the specified repository. Must be either "assets" or "art".

##### ⚙️ Generate Project Files

```batch
.\GenerateProjectFiles.bat # Windows
```

You'll have to run this once you've edited any Premake files for the changes to apply.

---

### Step 3 - Building

#### 🪟 Windows 10/11 (Visual Studio / MSBuild)

You can open the solution file in your IDE and build the solution as you would for anything else using Visual Studio.

Alternatively, you can build from the command line via the VS Developer Command Prompt/Powershell by running the following command:

```batch
msbuild /m AmethystEngine.slnx
```

**NOTE:** This uses the solution's default configuration, which is typically Debug. To build a specific configuration, you'll need to pass a value for `/p:Configuration` (for example, `/p:Configuration=Development`). Refer to the [engine architecture outline](EngineArchitecture.md) for all available build configurations.

Compiled binaries are output to `Binaries/Win64/<Configuration>`. (e.g., `Binaries/Win64/Distribution`)

## Running the Game

Once you've built the game, you should be able to run it like any other application with (hopefully) no issues!
