#pragma once

#include <cstdint>

#if defined(WINPURE_STATIC)
#define WINPURE_API
#elif defined(WINPURECORE_EXPORTS)
#define WINPURE_API __declspec(dllexport)
#else
#define WINPURE_API __declspec(dllimport)
#endif

extern "C" {

struct WinPureScanResult {
    uint64_t totalBytes;
    uint32_t fileCount;
    uint32_t skippedCount;
};

struct WinPureCleanResult {
    uint64_t freedBytes;
    uint32_t deletedFiles;
    uint32_t skippedFiles;
    int32_t  statusCode; // 0 = OK, -1 = Unknown target
};

// Scans a cache target by ID without modifying files.
WINPURE_API int32_t __cdecl WinPure_ScanTarget(
    const wchar_t* targetId,
    WinPureScanResult* outResult
);

// Cleans a cache target by ID safely (skips files currently locked by Windows).
WINPURE_API int32_t __cdecl WinPure_CleanTarget(
    const wchar_t* targetId,
    WinPureCleanResult* outResult
);

// Retrieves free and total bytes for the Windows system drive (e.g. C:\).
WINPURE_API int32_t __cdecl WinPure_GetSystemDriveSpace(
    uint64_t* outFreeBytes,
    uint64_t* outTotalBytes
);

// Flushes the Windows DNS Resolver cache via dnsapi.dll.
WINPURE_API int32_t __cdecl WinPure_FlushDnsCache();

// Empties the Windows Recycle Bin silently.
WINPURE_API int32_t __cdecl WinPure_EmptyRecycleBin();

// Checks whether the current process has Administrator privileges.
WINPURE_API int32_t __cdecl WinPure_IsAdministrator();

// Retrieves current physical RAM usage percentage, available MB, and total MB.
WINPURE_API int32_t __cdecl WinPure_GetMemoryStatus(
    uint32_t* outLoadPercent,
    uint64_t* outAvailMb,
    uint64_t* outTotalMb
);

// Trims working sets of accessible processes to free standby/unused RAM.
WINPURE_API int32_t __cdecl WinPure_OptimizeRam(
    uint64_t* outFreedBytes,
    uint32_t* outTrimmedProcesses
);

// Counts currently running Windows processes via Toolhelp32 snapshot.
WINPURE_API int32_t __cdecl WinPure_GetProcessCount(
    uint32_t* outProcessCount
);

// Safely terminates known non-essential background updater/telemetry processes to reduce process count and RAM.
WINPURE_API int32_t __cdecl WinPure_ReduceProcesses(
    uint64_t* outFreedBytes,
    uint32_t* outStoppedProcesses
);

// Gracefully closes running browsers or desktop apps associated with a cache target before cleaning so cache files are not locked.
WINPURE_API int32_t __cdecl WinPure_CloseAppsForTarget(
    const wchar_t* targetId,
    uint32_t* outClosedCount
);

}
