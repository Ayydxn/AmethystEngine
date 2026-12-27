#include "AmethystPCH.h"
#include "WindowsPlatformMisc.h"

#include <format>
#include <string>
#include <string_view>

namespace
{
    using FRtlGetVersion = LONG(NTAPI*)(PRTL_OSVERSIONINFOW);

    constexpr const wchar_t* GCurrentVersionKey = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";

    std::string ReadCurrentVersionString(const wchar_t* ValueName)
    {
        wchar_t Value[64] = {};
        DWORD SizeInBytes = sizeof(Value);

        // RegGetValueW opens and closes the key itself, checks the type and always null-terminates
        if (RegGetValueW(HKEY_LOCAL_MACHINE, GCurrentVersionKey, ValueName, RRF_RT_REG_SZ, nullptr, Value, &SizeInBytes) != ERROR_SUCCESS)
            return {};

        char Utf8Value[192] = {};
        if (WideCharToMultiByte(CP_UTF8, 0, Value, -1, Utf8Value, sizeof(Utf8Value), nullptr, nullptr) == 0)
            return {};

        return Utf8Value;
    }

    DWORD ReadUpdateBuildRevision()
    {
        DWORD Revision = 0;
        DWORD SizeInBytes = sizeof(Revision);

        if (RegGetValueW(HKEY_LOCAL_MACHINE, GCurrentVersionKey, L"UBR", RRF_RT_REG_DWORD, nullptr, &Revision, &SizeInBytes) != ERROR_SUCCESS)
            return 0;

        return Revision;
    }

    std::string_view GetProductName(const RTL_OSVERSIONINFOEXW& VersionInfo)
    {
        if (VersionInfo.wProductType != VER_NT_WORKSTATION)
            return "Windows Server";

        // Windows 11 still reports a major version of 10, so the build number is what tells them apart
        return VersionInfo.dwBuildNumber >= 22000 ? "Windows 11" : "Windows 10";
    }

    std::string_view GetEditionName(const RTL_OSVERSIONINFOEXW& VersionInfo)
    {
        DWORD ProductType = 0;
        if (!GetProductInfo(VersionInfo.dwMajorVersion, VersionInfo.dwMinorVersion, 0, 0, &ProductType))
            return {};

        switch (ProductType)
        {
            case PRODUCT_CORE:
            case PRODUCT_CORE_N:
                return "Home";

            case PRODUCT_CORE_SINGLELANGUAGE:       return "Home Single Language";

            case PRODUCT_PROFESSIONAL:
            case PRODUCT_PROFESSIONAL_N:
                return "Pro";

            case PRODUCT_PRO_WORKSTATION:           return "Pro for Workstations";
            case PRODUCT_EDUCATION:                 return "Education";
            case PRODUCT_ENTERPRISE:                return "Enterprise";
            case PRODUCT_ENTERPRISE_S:              return "Enterprise LTSC";

            case PRODUCT_STANDARD_SERVER:
            case PRODUCT_STANDARD_SERVER_CORE:
                return "Standard";

            case PRODUCT_DATACENTER_SERVER:
            case PRODUCT_DATACENTER_SERVER_CORE:
                return "Datacenter";

            default:                                return {};
        }
    }
}

std::string CWindowsPlatformMisc::GetOperatingSystemVersion()
{
    const HMODULE NtDll = GetModuleHandleW(L"ntdll.dll");
    const auto RtlGetVersion = NtDll ? reinterpret_cast<FRtlGetVersion>(GetProcAddress(NtDll, "RtlGetVersion")) : nullptr;

    RTL_OSVERSIONINFOEXW VersionInfo = {};
    VersionInfo.dwOSVersionInfoSize = sizeof(VersionInfo);

    if (!RtlGetVersion || RtlGetVersion(reinterpret_cast<PRTL_OSVERSIONINFOW>(&VersionInfo)) != 0)
        return "Windows (Unknown Version)";

    std::string Result(GetProductName(VersionInfo));

    if (const std::string_view Edition = GetEditionName(VersionInfo); !Edition.empty())
        Result += std::format(" {}", Edition);

    // e.g. 24H2. Older releases of Windows 10 only have ReleaseId
    std::string DisplayVersion = ReadCurrentVersionString(L"DisplayVersion");
    if (DisplayVersion.empty())
        DisplayVersion = ReadCurrentVersionString(L"ReleaseId");

    if (!DisplayVersion.empty())
        Result += std::format(" {}", DisplayVersion);

    Result += std::format(" [{}.{}.{}.{}]", VersionInfo.dwMajorVersion, VersionInfo.dwMinorVersion, VersionInfo.dwBuildNumber, ReadUpdateBuildRevision());

    return Result;
}
