#include "AmethystPCH.h"
#include "Core/CoreTypes.h"
#include "Launch/LaunchEngineLoop.h"

#define AMETHYST_DEFINE_D3D12_AGILITY_EXPORTS
#include "D3D12RHI/D3D12AgilityExports.h"

int32 WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPreviousInstance, PSTR lpCommandLine, int nCommandShow)
{
    return GuardedMain(__argc, __argv);
}
