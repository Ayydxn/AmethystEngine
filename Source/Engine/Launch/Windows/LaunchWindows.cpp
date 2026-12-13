#include "AmethystPCH.h"
#include "Core/CoreTypes.h"
#include "Launch/LaunchEngineLoop.h"

int32 WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPreviousInstance, PSTR lpCommandLine, int nCommandShow)
{
    return GuardedMain(__argc, __argv);
}
