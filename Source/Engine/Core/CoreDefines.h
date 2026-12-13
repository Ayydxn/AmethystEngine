#pragma once

#ifdef AMETHYST_EXPORT_LIBRARY
    #ifdef AMETHYST_PLATFORM_WIN64
        #define AMETHYST_API __declspec(dllexport)
    #else
        #define AMETHYST_API __attribute__((visibility("default")))
    #endif
#else
    #ifdef AMETHYST_PLATFORM_WIN64
        #define AMETHYST_API __declspec(dllimport)
    #else
        #define AMETHYST_API
    #endif
#endif
