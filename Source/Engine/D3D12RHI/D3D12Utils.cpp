#include "AmethystPCH.h"
#include "D3D12Utils.h"

#include <d3d12.h>

#include <format>
#include <string>
#include <string_view>
#include <system_error>

std::string CD3D12Utils::ConvertHResultToString(HRESULT Result)
{
    const char* Name = nullptr;

    switch (Result)
    {
        case DXGI_ERROR_DEVICE_REMOVED:           Name = "DXGI_ERROR_DEVICE_REMOVED"; break;
        case DXGI_ERROR_DEVICE_HUNG:              Name = "DXGI_ERROR_DEVICE_HUNG"; break;
        case DXGI_ERROR_DEVICE_RESET:             Name = "DXGI_ERROR_DEVICE_RESET"; break;
        case DXGI_ERROR_DRIVER_INTERNAL_ERROR:    Name = "DXGI_ERROR_DRIVER_INTERNAL_ERROR"; break;
        case DXGI_ERROR_INVALID_CALL:             Name = "DXGI_ERROR_INVALID_CALL"; break;
        case DXGI_ERROR_UNSUPPORTED:              Name = "DXGI_ERROR_UNSUPPORTED"; break;
        case DXGI_ERROR_NOT_FOUND:                Name = "DXGI_ERROR_NOT_FOUND"; break;
        case DXGI_ERROR_WAS_STILL_DRAWING:        Name = "DXGI_ERROR_WAS_STILL_DRAWING"; break;
        case D3D12_ERROR_ADAPTER_NOT_FOUND:       Name = "D3D12_ERROR_ADAPTER_NOT_FOUND"; break;
        case D3D12_ERROR_DRIVER_VERSION_MISMATCH: Name = "D3D12_ERROR_DRIVER_VERSION_MISMATCH"; break;
        default: break;
    }

    if (Name)
        return std::format("0x{:08X} ({})", static_cast<uint32>(Result), Name);

    return std::format("0x{:08X} ({})", static_cast<uint32>(Result), std::system_category().message(Result));
}

bool CD3D12Utils::CheckResult(HRESULT Result, const char* Expression, const char* File, int32 Line)
{
    if (SUCCEEDED(Result))
        return true;

    const std::string_view Path = File;
    const size_t LastSeparator = Path.find_last_of("\\/");
    const std::string_view FileName = (LastSeparator == std::string_view::npos) ? Path : Path.substr(LastSeparator + 1);

    ENGINE_LOG_ERROR_TAG("D3D12RHI", "{} failed with HRESULT {} [{}:{}]", Expression, ConvertHResultToString(Result), FileName, Line);
    return false;
}
