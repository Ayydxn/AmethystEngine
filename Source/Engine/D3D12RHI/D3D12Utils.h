#pragma once

#include "Core/CoreTypes.h"
#include "Logging/Logging.h"

// Evaluates the expression exactly once. Evaluates to true on success; on failure it logs and evaluates to false.
// Usage: if (!D3D12_CHECK(Device->CreateFence(...))) return false;
#define D3D12_CHECK(Expression) CD3D12Utils::CheckResult((Expression), #Expression, __FILE__, __LINE__)

class CD3D12Utils
{
public:
    // Formats an HRESULT as "0x887A0005 (DXGI_ERROR_DEVICE_REMOVED)". The common DXGI/D3D12 codes are named explicitly because the
    // OS message table doesn't reliably know about them; anything else falls back to the system-provided message.
    static std::string ConvertHResultToString(HRESULT Result);

    // Returns true if Result is a success code. Otherwise, logs the expression, the HRESULT and the call site, then returns false.
    static bool CheckResult(HRESULT Result, const char* Expression, const char* File, int32 Line);
};
