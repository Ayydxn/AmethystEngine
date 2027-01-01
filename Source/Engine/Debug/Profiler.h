#pragma once

#define AMETHYST_ENABLE_PROFILING !AMETHYST_BUILD_DISTRIBUTION

#if AMETHYST_ENABLE_PROFILING
    #include <tracy/Tracy.hpp>
#endif

#if AMETHYST_ENABLE_PROFILING
    #define AMETHYST_PROFILE_MARK_FRAME FrameMark

    #define AMETHYST_PROFILE_FUNCTION(...) ZoneScoped##__VA_OPT__(N(__VA_ARGS__))
    #define AMETHYST_PROFILE_SCOPE(...) AMETHYST_PROFILE_FUNCTION(__VA_ARGS__)
    #define AMETHYST_PROFILE_SCOPE_DYNAMIC(Name) ZoneScoped; ZoneName(Name, strlen(Name))
    #define AMETHYST_PROFILE_THREAD(...) tracy::SetThreadName(__VA_ARGS__)
#else
    #define AMETHYST_PROFILE_MARK_FRAME

    #define AMETHYST_PROFILE_FUNCTION(...)
    #define AMETHYST_PROFILE_SCOPE(...)
    #define AMETHYST_PROFILE_SCOPE_DYNAMIC(Name)
    #define AMETHYST_PROFILE_THREAD(...)
#endif
