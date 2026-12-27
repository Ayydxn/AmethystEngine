-- libvorbis' Premake script uses this.
LibOggFolder = "%{ThirdPartyDir}/libogg"

project "libogg"
    location "%{IntermediateDir}/ProjectFiles"
    kind "StaticLib"
    language "C"

    files
    {
        "%{LibOggFolder}/Source/*.c",
        "%{LibOggFolder}/Source/*.h",

        "%{LibOggFolder}/Include/ogg/*.h"
    }

    includedirs
    {
        "%{LibOggFolder}/Include"
    }
