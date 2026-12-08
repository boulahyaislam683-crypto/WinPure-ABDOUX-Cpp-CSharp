#define WIN32_LEAN_AND_MEAN
#include "WinPureCore.h"

#include <windows.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <shellapi.h>
#include <winsvc.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <cwchar>
#include <string>
#include <vector>

namespace {

std::wstring ExpandEnv(const wchar_t* input) {
    if (!input) return L"";
    DWORD needed = ExpandEnvironmentStringsW(input, nullptr, 0);
    if (needed == 0) return L"";
    std::wstring buffer(needed, L'\0');
    ExpandEnvironmentStringsW(input, &buffer[0], needed);
    if (!buffer.empty() && buffer.back() == L'\0') {
        buffer.pop_back();
    }
    return buffer;
}

std::wstring GetLocalAppData() {
    PWSTR rawPath = nullptr;
    std::wstring result;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &rawPath)) && rawPath) {
        result = rawPath;
        CoTaskMemFree(rawPath);
    } else {
        result = ExpandEnv(L"%LOCALAPPDATA%");
    }
    return result;
}

std::wstring GetRoamingAppData() {
    PWSTR rawPath = nullptr;
    std::wstring result;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &rawPath)) && rawPath) {
        result = rawPath;
        CoTaskMemFree(rawPath);
    } else {
        result = ExpandEnv(L"%APPDATA%");
    }
    return result;
}

void ScanDirectoryRecursive(const std::wstring& dirPath, WinPureScanResult& stats) {
    std::wstring searchPattern = dirPath + L"\\*";
    WIN32_FIND_DATAW ffd{};
    HANDLE hFind = FindFirstFileExW(
        searchPattern.c_str(),
        FindExInfoBasic,
        &ffd,
        FindExSearchNameMatch,
        nullptr,
        FIND_FIRST_EX_LARGE_FETCH
    );

    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        if (wcscmp(ffd.cFileName, L".") == 0 || wcscmp(ffd.cFileName, L"..") == 0) {
            continue;
        }

        std::wstring fullPath = dirPath + L"\\" + ffd.cFileName;
        if (ffd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
            continue;
        }

        if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            ScanDirectoryRecursive(fullPath, stats);
        } else {
            ULARGE_INTEGER fileSize{};
            fileSize.HighPart = ffd.nFileSizeHigh;
            fileSize.LowPart = ffd.nFileSizeLow;
            stats.totalBytes += fileSize.QuadPart;
            stats.fileCount += 1;
        }
    } while (FindNextFileW(hFind, &ffd));

    FindClose(hFind);
}

void CleanDirectoryRecursive(const std::wstring& dirPath, bool removeRoot, WinPureCleanResult& stats) {
    std::wstring searchPattern = dirPath + L"\\*";
    WIN32_FIND_DATAW ffd{};
    HANDLE hFind = FindFirstFileExW(
        searchPattern.c_str(),
        FindExInfoBasic,
        &ffd,
        FindExSearchNameMatch,
        nullptr,
        FIND_FIRST_EX_LARGE_FETCH
    );

    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        if (wcscmp(ffd.cFileName, L".") == 0 || wcscmp(ffd.cFileName, L"..") == 0) {
            continue;
        }

        std::wstring fullPath = dirPath + L"\\" + ffd.cFileName;
        if (ffd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
            continue;
        }

        if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            CleanDirectoryRecursive(fullPath, true, stats);
        } else {
            if (ffd.dwFileAttributes & FILE_ATTRIBUTE_READONLY) {
                SetFileAttributesW(fullPath.c_str(), ffd.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY);
            }
            ULARGE_INTEGER fileSize{};
            fileSize.HighPart = ffd.nFileSizeHigh;
            fileSize.LowPart = ffd.nFileSizeLow;

            if (DeleteFileW(fullPath.c_str())) {
                stats.freedBytes += fileSize.QuadPart;
                stats.deletedFiles += 1;
            } else {
                stats.skippedFiles += 1;
            }
        }
    } while (FindNextFileW(hFind, &ffd));

    FindClose(hFind);

    if (removeRoot) {
        RemoveDirectoryW(dirPath.c_str());
    }
}

void ScanMatchingFiles(const std::wstring& dirPath, const std::wstring& pattern, WinPureScanResult& stats) {
    std::wstring searchPattern = dirPath + L"\\" + pattern;
    WIN32_FIND_DATAW ffd{};
    HANDLE hFind = FindFirstFileW(searchPattern.c_str(), &ffd);
    if (hFind == INVALID_HANDLE_VALUE) return;

    do {
        if (!(ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            ULARGE_INTEGER fileSize{};
            fileSize.HighPart = ffd.nFileSizeHigh;
            fileSize.LowPart = ffd.nFileSizeLow;
            stats.totalBytes += fileSize.QuadPart;
            stats.fileCount += 1;
        }
    } while (FindNextFileW(hFind, &ffd));
    FindClose(hFind);
}

void CleanMatchingFiles(const std::wstring& dirPath, const std::wstring& pattern, WinPureCleanResult& stats) {
    std::wstring searchPattern = dirPath + L"\\" + pattern;
    WIN32_FIND_DATAW ffd{};
    HANDLE hFind = FindFirstFileW(searchPattern.c_str(), &ffd);
    if (hFind == INVALID_HANDLE_VALUE) return;

    do {
        if (!(ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            std::wstring fullPath = dirPath + L"\\" + ffd.cFileName;
            ULARGE_INTEGER fileSize{};
            fileSize.HighPart = ffd.nFileSizeHigh;
            fileSize.LowPart = ffd.nFileSizeLow;
            if (DeleteFileW(fullPath.c_str())) {
                stats.freedBytes += fileSize.QuadPart;
                stats.deletedFiles += 1;
            } else {
                stats.skippedFiles += 1;
            }
        }
    } while (FindNextFileW(hFind, &ffd));
    FindClose(hFind);
}

bool ControlWindowsService(const wchar_t* serviceName, bool startService) {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) return false;

    SC_HANDLE svc = OpenServiceW(
        scm,
        serviceName,
        SERVICE_START | SERVICE_STOP | SERVICE_QUERY_STATUS
    );
    if (!svc) {
        CloseServiceHandle(scm);
        return false;
    }

    bool ok = false;
    SERVICE_STATUS status{};
    if (startService) {
        ok = StartServiceW(svc, 0, nullptr) != 0 || GetLastError() == ERROR_SERVICE_ALREADY_RUNNING;
    } else {
        if (ControlService(svc, SERVICE_CONTROL_STOP, &status)) {
            for (int i = 0; i < 20; ++i) {
                if (!QueryServiceStatus(svc, &status) || status.dwCurrentState == SERVICE_STOPPED) {
                    break;
                }
                Sleep(250);
            }
            ok = (status.dwCurrentState == SERVICE_STOPPED);
        } else if (GetLastError() == ERROR_SERVICE_NOT_ACTIVE) {
            ok = true;
        }
    }

    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    return ok;
}

std::vector<std::wstring> ResolveTargetDirectories(const std::wstring& id) {
    std::wstring localApp = GetLocalAppData();
    std::wstring roamingApp = GetRoamingAppData();
    std::vector<std::wstring> paths;

    if (id == L"user_temp") {
        paths.push_back(ExpandEnv(L"%TEMP%"));
    } else if (id == L"windows_temp") {
        paths.push_back(ExpandEnv(L"%SystemRoot%\\Temp"));
    } else if (id == L"browser_cache") {
        paths.push_back(localApp + L"\\Google\\Chrome\\User Data\\Default\\Cache\\Cache_Data");
        paths.push_back(localApp + L"\\Google\\Chrome\\User Data\\Default\\Code Cache");
        paths.push_back(localApp + L"\\Google\\Chrome\\User Data\\Default\\GPUCache");
        paths.push_back(localApp + L"\\Microsoft\\Edge\\User Data\\Default\\Cache\\Cache_Data");
        paths.push_back(localApp + L"\\Microsoft\\Edge\\User Data\\Default\\Code Cache");
        paths.push_back(localApp + L"\\Microsoft\\Edge\\User Data\\Default\\GPUCache");
        paths.push_back(localApp + L"\\BraveSoftware\\Brave-Browser\\User Data\\Default\\Cache\\Cache_Data");
    } else if (id == L"apps_media_cache") {
        paths.push_back(roamingApp + L"\\discord\\Cache\\Cache_Data");
        paths.push_back(roamingApp + L"\\discord\\Code Cache");
        paths.push_back(roamingApp + L"\\discord\\GPUCache");
        paths.push_back(localApp + L"\\Spotify\\Storage");
        paths.push_back(localApp + L"\\Steam\\htmlcache\\Cache");
        paths.push_back(localApp + L"\\EpicGamesLauncher\\Saved\\webcache_4430");
    } else if (id == L"thumb_shader") {
        paths.push_back(localApp + L"\\D3DSCache");
        paths.push_back(localApp + L"\\NVIDIA\\DXCache");
        paths.push_back(localApp + L"\\AMD\\DxCache");
        paths.push_back(ExpandEnv(L"%ProgramData%\\NVIDIA Corporation\\NV_Cache"));
    } else if (id == L"windows_update") {
        paths.push_back(ExpandEnv(L"%SystemRoot%\\SoftwareDistribution\\Download"));
    } else if (id == L"delivery_wer") {
        paths.push_back(localApp + L"\\CrashDumps");
        paths.push_back(ExpandEnv(L"%ProgramData%\\Microsoft\\Windows\\WER\\ReportQueue"));
        paths.push_back(ExpandEnv(L"%SystemRoot%\\SoftwareDistribution\\DeliveryOptimization\\Cache"));
    } else if (id == L"font_logs_cache") {
        paths.push_back(localApp + L"\\FontCache");
        paths.push_back(ExpandEnv(L"%SystemRoot%\\Logs\\CBS"));
        paths.push_back(ExpandEnv(L"%SystemRoot%\\Logs\\DISM"));
    }

    return paths;
}

bool IsReducibleBackgroundProcess(const wchar_t* exeName) {
    if (!exeName) return false;
    static const wchar_t* kBloatList[] = {
        L"OneDrive.exe",
        L"MicrosoftEdgeUpdate.exe",
        L"GoogleUpdate.exe",
        L"AdobeUpdateService.exe",
        L"armsvc.exe",
        L"CompatTelRunner.exe",
        L"PhoneExperienceHost.exe",
        L"YourPhone.exe",
        L"GameBar.exe",
        L"GameBarFTServer.exe",
        L"XboxPcAppFT.exe",
        L"CCXProcess.exe",
        L"SpotifyWebHelper.exe",
        L"jusched.exe",
        L"OperaGXUpdate.exe"
    };
    for (const wchar_t* item : kBloatList) {
        if (_wcsicmp(exeName, item) == 0) {
            return true;
        }
    }
    return false;
}

void ScanReducibleProcesses(WinPureScanResult& stats) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (!IsReducibleBackgroundProcess(pe.szExeFile)) continue;
            stats.fileCount += 1;
            HANDLE hProc = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, pe.th32ProcessID);
            if (hProc) {
                PROCESS_MEMORY_COUNTERS pmc{};
                if (GetProcessMemoryInfo(hProc, &pmc, sizeof(pmc))) {
                    stats.totalBytes += static_cast<uint64_t>(pmc.WorkingSetSize);
                }
                CloseHandle(hProc);
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
}

struct EnumCloseData {
    const std::vector<DWORD>* pids;
    uint32_t postedCount;
};

BOOL CALLBACK ClosePidWindowsProc(HWND hwnd, LPARAM lParam) {
    EnumCloseData* data = reinterpret_cast<EnumCloseData*>(lParam);
    if (!data || !data->pids) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    for (DWORD targetPid : *data->pids) {
        if (pid == targetPid && IsWindowVisible(hwnd)) {
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
            data->postedCount += 1;
            break;
        }
    }
    return TRUE;
}

uint32_t CloseProcessGroup(const wchar_t* const* names, size_t nameCount) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    const DWORD selfPid = GetCurrentProcessId();
    std::vector<DWORD> matchingPids;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (pe.th32ProcessID == 0 || pe.th32ProcessID == selfPid) continue;
            for (size_t i = 0; i < nameCount; ++i) {
                if (_wcsicmp(pe.szExeFile, names[i]) == 0) {
                    matchingPids.push_back(pe.th32ProcessID);
                    break;
                }
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);

    if (matchingPids.empty()) return 0;

    EnumCloseData enumData{ &matchingPids, 0 };
    EnumWindows(ClosePidWindowsProc, reinterpret_cast<LPARAM>(&enumData));
    if (enumData.postedCount > 0) {
        Sleep(500);
    }

    uint32_t closedCount = 0;
    for (DWORD pid : matchingPids) {
        HANDLE hProc = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, pid);
        if (!hProc) continue;

        DWORD waitRes = WaitForSingleObject(hProc, 80);
        if (waitRes == WAIT_TIMEOUT) {
            if (TerminateProcess(hProc, 0)) {
                WaitForSingleObject(hProc, 300);
                closedCount += 1;
            }
        } else if (waitRes == WAIT_OBJECT_0) {
            closedCount += 1;
        }
        CloseHandle(hProc);
    }
    return closedCount;
}

} // namespace

extern "C" {

WINPURE_API int32_t __cdecl WinPure_ScanTarget(
    const wchar_t* targetId,
    WinPureScanResult* outResult
) {
    if (!targetId || !outResult) return -1;
    *outResult = WinPureScanResult{};
    std::wstring id(targetId);

    if (id == L"dns_cache" || id == L"recycle_bin" || id == L"ram_boost") {
        return 0;
    }

    if (id == L"process_reduce") {
        ScanReducibleProcesses(*outResult);
        return 0;
    }

    if (id == L"prefetch") {
        ScanMatchingFiles(ExpandEnv(L"%SystemRoot%\\Prefetch"), L"*.pf", *outResult);
        return 0;
    }

    if (id == L"thumb_shader") {
        std::wstring explorerDir = GetLocalAppData() + L"\\Microsoft\\Windows\\Explorer";
        ScanMatchingFiles(explorerDir, L"thumbcache_*.db", *outResult);
        ScanMatchingFiles(explorerDir, L"iconcache_*.db", *outResult);
    }

    auto dirs = ResolveTargetDirectories(id);
    for (const auto& dir : dirs) {
        if (!dir.empty()) {
            ScanDirectoryRecursive(dir, *outResult);
        }
    }
    return 0;
}

WINPURE_API int32_t __cdecl WinPure_CleanTarget(
    const wchar_t* targetId,
    WinPureCleanResult* outResult
) {
    if (!targetId || !outResult) return -1;
    *outResult = WinPureCleanResult{};
    std::wstring id(targetId);

    if (id == L"dns_cache") {
        outResult->statusCode = WinPure_FlushDnsCache();
        return outResult->statusCode;
    }

    if (id == L"recycle_bin") {
        outResult->statusCode = WinPure_EmptyRecycleBin();
        return outResult->statusCode;
    }

    if (id == L"ram_boost") {
        uint64_t freedRam = 0;
        uint32_t procs = 0;
        outResult->statusCode = WinPure_OptimizeRam(&freedRam, &procs);
        outResult->freedBytes = freedRam;
        outResult->deletedFiles = procs;
        return outResult->statusCode;
    }

    if (id == L"process_reduce") {
        uint64_t freedBytes = 0;
        uint32_t stopped = 0;
        outResult->statusCode = WinPure_ReduceProcesses(&freedBytes, &stopped);
        outResult->freedBytes = freedBytes;
        outResult->deletedFiles = stopped;
        return outResult->statusCode;
    }

    if (id == L"prefetch") {
        CleanMatchingFiles(ExpandEnv(L"%SystemRoot%\\Prefetch"), L"*.pf", *outResult);
        return 0;
    }

    bool stopUpdateServices = (id == L"windows_update");
    if (stopUpdateServices) {
        ControlWindowsService(L"wuauserv", false);
        ControlWindowsService(L"bits", false);
    }

    if (id == L"thumb_shader") {
        std::wstring explorerDir = GetLocalAppData() + L"\\Microsoft\\Windows\\Explorer";
        CleanMatchingFiles(explorerDir, L"thumbcache_*.db", *outResult);
        CleanMatchingFiles(explorerDir, L"iconcache_*.db", *outResult);
    }

    auto dirs = ResolveTargetDirectories(id);
    for (const auto& dir : dirs) {
        if (!dir.empty()) {
            CleanDirectoryRecursive(dir, false, *outResult);
        }
    }

    if (stopUpdateServices) {
        ControlWindowsService(L"bits", true);
        ControlWindowsService(L"wuauserv", true);
    }

    outResult->statusCode = 0;
    return 0;
}

WINPURE_API int32_t __cdecl WinPure_GetSystemDriveSpace(
    uint64_t* outFreeBytes,
    uint64_t* outTotalBytes
) {
    if (!outFreeBytes || !outTotalBytes) return -1;
    *outFreeBytes = 0;
    *outTotalBytes = 0;

    std::wstring sysDrive = ExpandEnv(L"%SystemDrive%\\");
    if (sysDrive.empty() || sysDrive == L"%SystemDrive%\\") {
        sysDrive = L"C:\\";
    }

    ULARGE_INTEGER freeAvail{};
    ULARGE_INTEGER totalBytes{};
    ULARGE_INTEGER totalFree{};
    if (GetDiskFreeSpaceExW(sysDrive.c_str(), &freeAvail, &totalBytes, &totalFree)) {
        *outFreeBytes = freeAvail.QuadPart;
        *outTotalBytes = totalBytes.QuadPart;
        return 0;
    }
    return -1;
}

WINPURE_API int32_t __cdecl WinPure_FlushDnsCache() {
    HMODULE hDns = LoadLibraryW(L"dnsapi.dll");
    if (!hDns) return -1;

    FARPROC proc = GetProcAddress(hDns, "DnsFlushResolverCache");
    int32_t result = -1;
    if (proc) {
        using DnsFlushFn = BOOL(WINAPI*)();
        DnsFlushFn flushFn = reinterpret_cast<DnsFlushFn>(reinterpret_cast<void*>(proc));
        if (flushFn()) {
            result = 0;
        }
    }
    FreeLibrary(hDns);
    return result;
}

WINPURE_API int32_t __cdecl WinPure_EmptyRecycleBin() {
    HRESULT hr = SHEmptyRecycleBinW(
        nullptr,
        nullptr,
        SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND
    );
    // S_OK or E_UNEXPECTED (already empty on modern Windows) counts as clean
    return (SUCCEEDED(hr) || hr == E_UNEXPECTED) ? 0 : -1;
}

WINPURE_API int32_t __cdecl WinPure_IsAdministrator() {
    BOOL isAdmin = FALSE;
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    PSID adminGroup = nullptr;

    if (AllocateAndInitializeSid(
            &ntAuth, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS,
            0, 0, 0, 0, 0, 0, &adminGroup)) {
        CheckTokenMembership(nullptr, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    return isAdmin ? 1 : 0;
}

WINPURE_API int32_t __cdecl WinPure_GetMemoryStatus(
    uint32_t* outLoadPercent,
    uint64_t* outAvailMb,
    uint64_t* outTotalMb
) {
    if (!outLoadPercent || !outAvailMb || !outTotalMb) return -1;
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (!GlobalMemoryStatusEx(&ms)) return -1;
    *outLoadPercent = static_cast<uint32_t>(ms.dwMemoryLoad);
    *outAvailMb = static_cast<uint64_t>(ms.ullAvailPhys / (1024ULL * 1024ULL));
    *outTotalMb = static_cast<uint64_t>(ms.ullTotalPhys / (1024ULL * 1024ULL));
    return 0;
}

WINPURE_API int32_t __cdecl WinPure_OptimizeRam(
    uint64_t* outFreedBytes,
    uint32_t* outTrimmedProcesses
) {
    if (!outFreedBytes || !outTrimmedProcesses) return -1;
    *outFreedBytes = 0;
    *outTrimmedProcesses = 0;

    DWORD pids[2048]{};
    DWORD bytesReturned = 0;
    if (!EnumProcesses(pids, sizeof(pids), &bytesReturned)) {
        return -1;
    }

    const DWORD count = bytesReturned / sizeof(DWORD);
    const DWORD selfPid = GetCurrentProcessId();
    for (DWORD i = 0; i < count; ++i) {
        if (pids[i] == 0 || pids[i] == selfPid) continue;
        HANDLE hProc = OpenProcess(
            PROCESS_QUERY_INFORMATION | PROCESS_SET_QUOTA,
            FALSE,
            pids[i]
        );
        if (!hProc) continue;

        PROCESS_MEMORY_COUNTERS beforeMem{};
        PROCESS_MEMORY_COUNTERS afterMem{};
        bool hadBefore = GetProcessMemoryInfo(hProc, &beforeMem, sizeof(beforeMem)) != 0;
        if (EmptyWorkingSet(hProc)) {
            *outTrimmedProcesses += 1;
            if (hadBefore && GetProcessMemoryInfo(hProc, &afterMem, sizeof(afterMem))) {
                if (beforeMem.WorkingSetSize > afterMem.WorkingSetSize) {
                    *outFreedBytes += static_cast<uint64_t>(
                        beforeMem.WorkingSetSize - afterMem.WorkingSetSize
                    );
                }
            }
        }
        CloseHandle(hProc);
    }
    return 0;
}

WINPURE_API int32_t __cdecl WinPure_GetProcessCount(uint32_t* outProcessCount) {
    if (!outProcessCount) return -1;
    *outProcessCount = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return -1;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            *outProcessCount += 1;
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return 0;
}

WINPURE_API int32_t __cdecl WinPure_ReduceProcesses(
    uint64_t* outFreedBytes,
    uint32_t* outStoppedProcesses
) {
    if (!outFreedBytes || !outStoppedProcesses) return -1;
    *outFreedBytes = 0;
    *outStoppedProcesses = 0;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return -1;

    const DWORD selfPid = GetCurrentProcessId();
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (pe.th32ProcessID == 0 || pe.th32ProcessID == selfPid) continue;
            if (!IsReducibleBackgroundProcess(pe.szExeFile)) continue;

            HANDLE hProc = OpenProcess(
                PROCESS_QUERY_INFORMATION | PROCESS_TERMINATE,
                FALSE,
                pe.th32ProcessID
            );
            if (!hProc) continue;

            PROCESS_MEMORY_COUNTERS pmc{};
            uint64_t memBytes = 0;
            if (GetProcessMemoryInfo(hProc, &pmc, sizeof(pmc))) {
                memBytes = static_cast<uint64_t>(pmc.WorkingSetSize);
            }

            if (TerminateProcess(hProc, 0)) {
                *outStoppedProcesses += 1;
                *outFreedBytes += memBytes;
            }
            CloseHandle(hProc);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return 0;
}

WINPURE_API int32_t __cdecl WinPure_CloseAppsForTarget(
    const wchar_t* targetId,
    uint32_t* outClosedCount
) {
    if (!targetId || !outClosedCount) return -1;
    *outClosedCount = 0;
    std::wstring id(targetId);

    if (id == L"browser_cache") {
        static const wchar_t* kBrowsers[] = {
            L"chrome.exe",
            L"msedge.exe",
            L"brave.exe",
            L"firefox.exe",
            L"opera.exe",
            L"vivaldi.exe"
        };
        *outClosedCount = CloseProcessGroup(kBrowsers, sizeof(kBrowsers) / sizeof(kBrowsers[0]));
        return 0;
    }

    if (id == L"apps_media_cache") {
        static const wchar_t* kApps[] = {
            L"Discord.exe",
            L"Spotify.exe",
            L"steam.exe",
            L"steamwebhelper.exe",
            L"EpicGamesLauncher.exe",
            L"EpicWebHelper.exe"
        };
        *outClosedCount = CloseProcessGroup(kApps, sizeof(kApps) / sizeof(kApps[0]));
        return 0;
    }

    return 0;
}

}
