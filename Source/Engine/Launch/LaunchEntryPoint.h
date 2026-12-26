#pragma once

#include "Core/CoreTypes.h"
#include "Launch/LaunchEngineLoop.h"

// Declared here, but the "game project" itself must provide an implementation or else we get a linking error.
std::unique_ptr<CAmethystGame> CreateGameInstance(CEngineContext& EngineContext);

#ifdef AMETHYST_PLATFORM_WIN64

#define AMETHYST_DEFINE_D3D12_AGILITY_EXPORTS
#include "D3D12RHI/D3D12AgilityExports.h"

int32 WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPreviousInstance, PSTR lpCommandLine, int nCommandShow)
{
    return GuardedMain(__argc, __argv, &CreateGameInstance);
}

#else

int main(int ArgumentCount, char** Arguments)
{
    return GuardedMain(Arguments, ArgumentCount, &CreateGameInstance);
}

#endif
