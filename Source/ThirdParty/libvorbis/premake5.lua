local LibVorbisFolder = "%{ThirdPartyDir}/libvorbis"

project "libvorbis"
    location "%{IntermediateDir}/ProjectFiles"
    kind "StaticLib"
    language "C"

    files
    {
        "%{LibVorbisFolder}/Source/**.c",
        "%{LibVorbisFolder}/Source/**.h",

        "%{LibVorbisFolder}/Include/**.h"
    }

    includedirs
    {
        "%{LibVorbisFolder}/Include",
        "%{LibVorbisFolder}/Source",

        "%{LibOggFolder}/Include"
    }

    -- Standalone developer tools
    -- Each of these has its own mainfunction and the encoder, which we of course don't need.
    removefiles
    {
        LibVorbisFolder .. "/Source/barkmel.c",
        LibVorbisFolder .. "/Source/psytune.c",
        LibVorbisFolder .. "/Source/tone.c",
        LibVorbisFolder .. "/Source/vorbisenc.c"
    }

    filter "system:windows"
        disablewarnings { "4244", "4267", "4305" }
    filter {}
