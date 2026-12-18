#pragma once

#if defined(AMETHYST_DEFINE_D3D12_AGILITY_EXPORTS)
    extern "C"
    {
        __declspec(dllexport) extern const UINT D3D12SDKVersion = 621;
        __declspec(dllexport) extern const char* D3D12SDKPath = ".\\D3D12\\";
    }

    #undef AMETHYST_DEFINE_D3D12_AGILITY_EXPORTS
#endif
