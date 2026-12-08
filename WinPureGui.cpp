#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <cstdio>

#include "../WinPure.Core/WinPureCore.h"

namespace {

constexpr UINT WM_APP_ITEM_UPDATE = WM_APP + 1;
constexpr UINT WM_APP_PROGRESS    = WM_APP + 2;
constexpr UINT WM_APP_WORK_DONE   = WM_APP + 3;

constexpr int IDC_CHECK_BASE      = 100;
constexpr int IDC_LABEL_BASE      = 125;
constexpr int IDC_STATUS_BASE     = 150;
constexpr int IDC_RES_NAME_BASE   = 180;
constexpr int IDC_RES_VAL_BASE    = 210;

constexpr int IDC_BTN_NEXT        = 251;
constexpr int IDC_BTN_PREV        = 252;
constexpr int IDC_BTN_SEL_ALL     = 253;
constexpr int IDC_BTN_CLR_ALL     = 254;
constexpr int IDC_BTN_ADMIN       = 255;
constexpr int IDC_BTN_PRESET_SAFE = 256;
constexpr int IDC_BTN_PRESET_DEEP = 257;
constexpr int IDC_BTN_THEME       = 258;
constexpr int IDC_BTN_SCHEDULE    = 259;
constexpr int IDC_CHK_AUTOCLOSE   = 260;
constexpr int IDC_LBL_AUTOCLOSE   = 261;

constexpr int IDC_PROGRESS_BAR    = 290;
constexpr int IDC_SUMMARY_TEXT    = 301;
constexpr int IDC_DISK_TEXT       = 303;
constexpr int IDC_TITLE_TEXT      = 304;
constexpr int IDC_STEP_BANNER     = 305;
constexpr int IDC_WORK_HEADING    = 306;

struct TargetInfo {
    const wchar_t* id;
    const wchar_t* label;
    bool defaultChecked;
    bool deepChecked;
    std::wstring tagText;
    std::wstring resultText;
};

#ifdef WINPURE_PRO
std::vector<TargetInfo> g_targets = {
    { L"user_temp",        L"ملفات المستخدم المؤقتة (%TEMP%)",                      true,  true,  L"مجاني · آمن",     L"—" },
    { L"windows_temp",     L"ملفات ويندوز المؤقتة (Windows\\Temp)",                true,  true,  L"يفضل مسؤول",      L"—" },
    { L"browser_cache",    L"كاش المتصفحات (Chrome / Edge / Brave)",               true,  true,  L"مجاني · آمن",     L"—" },
    { L"apps_media_cache", L"كاش البرامج والألعاب (Discord / Spotify / Steam / Epic)", true, true, L"Pro · عميق",     L"—" },
    { L"thumb_shader",     L"كاش المصغرات والأيقونات و DirectX Shader",            true,  true,  L"آمن",             L"—" },
    { L"dns_cache",        L"تحديث ذاكرة DNS المؤقتة",                             true,  true,  L"شبكي فوري",       L"—" },
    { L"windows_update",   L"كاش تحديثات ويندوز القديمة (SoftwareDistribution)",    false, true,  L"Pro · مسؤول",     L"—" },
    { L"prefetch",         L"ملفات التحميل المسبق القديمة (Prefetch)",            false, true,  L"Pro · مسؤول",     L"—" },
    { L"delivery_wer",     L"تقارير الأعطال وتحسين التسليم (WER & CrashDumps)",    false, true,  L"Pro · مسؤول",     L"—" },
    { L"font_logs_cache",  L"سجلات النظام وذاكرة الخطوط (CBS & FontCache)",       false, true,  L"Pro · عميق",      L"—" },
    { L"ram_boost",        L"تقليل استهلاك الرامات (RAM Working-Set Trim)",  true,  true,  L"تحسين RAM",       L"—" },
    { L"process_reduce",   L"تقليل العمليات الخلفية (Process Reducer)",       true,  true,  L"Pro · بروسيس",    L"—" },
    { L"recycle_bin",      L"إفراغ سلة المحذوفات",                                 false, false, L"إفراغ فوري",      L"—" }
};
#else
std::vector<TargetInfo> g_targets = {
    { L"user_temp",        L"ملفات المستخدم المؤقتة (%TEMP%)",                      true,  true,  L"آمن",             L"—" },
    { L"windows_temp",     L"ملفات ويندوز المؤقتة (Windows\\Temp)",                true,  true,  L"يفضل مسؤول",      L"—" },
    { L"browser_cache",    L"كاش المتصفحات (Chrome / Edge / Brave)",               true,  true,  L"آمن",             L"—" },
    { L"thumb_shader",     L"كاش المصغرات والأيقونات و DirectX Shader",            true,  true,  L"آمن",             L"—" },
    { L"dns_cache",        L"تحديث ذاكرة DNS المؤقتة",                             true,  true,  L"شبكي فوري",       L"—" },
    { L"ram_boost",        L"تقليل استهلاك الرامات (RAM Working-Set Trim)",  true,  true,  L"تحسين RAM",       L"—" },
    { L"recycle_bin",      L"إفراغ سلة المحذوفات",                                 false, false, L"إفراغ فوري",      L"—" }
};
#endif

HWND g_hwndMain = nullptr;
HFONT g_fontTitle = nullptr;
HFONT g_fontNormal = nullptr;
HFONT g_fontSmall = nullptr;
HFONT g_fontBold = nullptr;
HBRUSH g_canvasBrush = nullptr;
HBRUSH g_cardBrush = nullptr;
CRITICAL_SECTION g_cs;

int g_currentStep = 1; // 1 = Select, 2 = Scan, 3 = Clean
bool g_isBusy = false;
bool g_darkMode = true;
#ifdef WINPURE_PRO
std::wstring g_summaryMessage = L"ABDOUX Pro · اختر المسارات ثم اضغط «التالي: فحص الكاش»";
#else
std::wstring g_summaryMessage = L"ABDOUX Free · اختر المسارات ثم اضغط «التالي: فحص الكاش»";
#endif

struct ThemePalette {
    COLORREF canvasBg;
    COLORREF cardBg;
    COLORREF cardBorder;
    COLORREF textPrimary;
    COLORREF textMuted;
    COLORREF btnBg;
    COLORREF btnHoverBg;
    COLORREF btnBorder;
    COLORREF accentBg;
    COLORREF accentPressedBg;
};

ThemePalette GetPalette() {
#ifdef WINPURE_PRO
    if (g_darkMode) {
        return ThemePalette{
            RGB(9, 13, 22),
            RGB(16, 22, 34),
            RGB(74, 58, 28),
            RGB(248, 250, 252),
            RGB(148, 163, 184),
            RGB(26, 34, 50),
            RGB(42, 52, 74),
            RGB(74, 58, 28),
            RGB(217, 119, 6),
            RGB(180, 83, 9)
        };
    }
    return ThemePalette{
        RGB(248, 246, 240),
        RGB(255, 255, 255),
        RGB(228, 214, 184),
        RGB(15, 23, 42),
        RGB(100, 116, 139),
        RGB(255, 255, 255),
        RGB(254, 243, 199),
        RGB(217, 195, 148),
        RGB(180, 83, 9),
        RGB(146, 64, 14)
    };
#else
    if (g_darkMode) {
        return ThemePalette{
            RGB(11, 16, 27),
            RGB(18, 25, 38),
            RGB(38, 50, 72),
            RGB(241, 245, 249),
            RGB(148, 163, 184),
            RGB(30, 41, 59),
            RGB(51, 65, 85),
            RGB(51, 65, 85),
            RGB(0, 120, 212),
            RGB(0, 95, 175)
        };
    }
    return ThemePalette{
        RGB(241, 245, 249),
        RGB(255, 255, 255),
        RGB(226, 232, 240),
        RGB(15, 23, 42),
        RGB(100, 116, 139),
        RGB(255, 255, 255),
        RGB(241, 245, 249),
        RGB(203, 213, 225),
        RGB(0, 103, 192),
        RGB(0, 82, 156)
    };
#endif
}

void ApplyDwmTitleBarTheme(HWND hwnd, bool dark) {
    HMODULE hDwm = LoadLibraryW(L"dwmapi.dll");
    if (!hDwm) return;
    FARPROC proc = GetProcAddress(hDwm, "DwmSetWindowAttribute");
    if (proc) {
        using DwmSetAttrFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
        DwmSetAttrFn fn = reinterpret_cast<DwmSetAttrFn>(reinterpret_cast<void*>(proc));
        BOOL useDark = dark ? TRUE : FALSE;
        fn(hwnd, 20, &useDark, sizeof(useDark));
    }
    FreeLibrary(hDwm);
}

void RebuildThemeBrushes() {
    ThemePalette p = GetPalette();
    if (g_canvasBrush) DeleteObject(g_canvasBrush);
    if (g_cardBrush) DeleteObject(g_cardBrush);
    g_canvasBrush = CreateSolidBrush(p.canvasBg);
    g_cardBrush = CreateSolidBrush(p.cardBg);
}

std::wstring FormatBytesAr(uint64_t bytes) {
    wchar_t buf[64];
    if (bytes < 1024ULL) {
        swprintf(buf, 64, L"%llu ب", static_cast<unsigned long long>(bytes));
    } else if (bytes < 1024ULL * 1024ULL) {
        swprintf(buf, 64, L"%.1f ك.ب", static_cast<double>(bytes) / 1024.0);
    } else if (bytes < 1024ULL * 1024ULL * 1024ULL) {
        swprintf(buf, 64, L"%.1f م.ب", static_cast<double>(bytes) / (1024.0 * 1024.0));
    } else {
        swprintf(buf, 64, L"%.2f ج.ب", static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0));
    }
    return buf;
}

void UpdateDiskAndPrivLabel() {
    uint64_t freeBytes = 0;
    uint64_t totalBytes = 0;
    uint32_t ramLoad = 0;
    uint64_t ramAvailMb = 0;
    uint64_t ramTotalMb = 0;
    uint32_t procCount = 0;

    bool isAdmin = (WinPure_IsAdministrator() == 1);
    const wchar_t* privStr = isAdmin ? L"مسؤول" : L"عادي";
    bool hasDisk = (WinPure_GetSystemDriveSpace(&freeBytes, &totalBytes) == 0);
    bool hasRam = (WinPure_GetMemoryStatus(&ramLoad, &ramAvailMb, &ramTotalMb) == 0);
    bool hasProcs = (WinPure_GetProcessCount(&procCount) == 0);

    if (hasDisk && hasRam && hasProcs) {
        wchar_t diskBuf[220];
        swprintf(
            diskBuf,
            220,
            L"C: %ls متاح · RAM: %u%% · العمليات: %u · %ls",
            FormatBytesAr(freeBytes).c_str(),
            ramLoad,
            procCount,
            privStr
        );
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_DISK_TEXT), diskBuf);
    } else if (hasDisk) {
        wchar_t diskBuf[160];
        swprintf(
            diskBuf,
            160,
            L"القرص C: متاح %ls من %ls · %ls",
            FormatBytesAr(freeBytes).c_str(),
            FormatBytesAr(totalBytes).c_str(),
            privStr
        );
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_DISK_TEXT), diskBuf);
    } else {
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_DISK_TEXT), privStr);
    }
}

void RefreshStepVisibility() {
    bool isStep1 = (g_currentStep == 1);
    int step1Show = isStep1 ? SW_SHOW : SW_HIDE;
    int workShow = isStep1 ? SW_HIDE : SW_SHOW;

    ShowWindow(GetDlgItem(g_hwndMain, IDC_BTN_PRESET_SAFE), step1Show);
    ShowWindow(GetDlgItem(g_hwndMain, IDC_BTN_PRESET_DEEP), step1Show);
    ShowWindow(GetDlgItem(g_hwndMain, IDC_BTN_SEL_ALL), step1Show);
    ShowWindow(GetDlgItem(g_hwndMain, IDC_BTN_CLR_ALL), step1Show);
    ShowWindow(GetDlgItem(g_hwndMain, IDC_CHK_AUTOCLOSE), step1Show);
    ShowWindow(GetDlgItem(g_hwndMain, IDC_LBL_AUTOCLOSE), step1Show);

    ShowWindow(GetDlgItem(g_hwndMain, IDC_WORK_HEADING), workShow);
    ShowWindow(GetDlgItem(g_hwndMain, IDC_PROGRESS_BAR), workShow);

    for (int i = 0; i < static_cast<int>(g_targets.size()); ++i) {
        ShowWindow(GetDlgItem(g_hwndMain, IDC_CHECK_BASE + i), step1Show);
        ShowWindow(GetDlgItem(g_hwndMain, IDC_LABEL_BASE + i), step1Show);
        ShowWindow(GetDlgItem(g_hwndMain, IDC_STATUS_BASE + i), step1Show);

        ShowWindow(GetDlgItem(g_hwndMain, IDC_RES_NAME_BASE + i), workShow);
        ShowWindow(GetDlgItem(g_hwndMain, IDC_RES_VAL_BASE + i), workShow);
    }

    if (g_currentStep == 1) {
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_STEP_BANNER), L"الخطوة 1 من 3: تحديد مسارات الكاش");
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_BTN_NEXT), L"التالي: فحص الكاش");
        ShowWindow(GetDlgItem(g_hwndMain, IDC_BTN_PREV), SW_HIDE);
#ifdef WINPURE_PRO
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_SUMMARY_TEXT), L"ABDOUX Pro · اختر المسارات ثم اضغط «التالي: فحص الكاش»");
#else
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_SUMMARY_TEXT), L"ABDOUX Free · اختر المسارات ثم اضغط «التالي: فحص الكاش»");
#endif
    } else if (g_currentStep == 2) {
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_STEP_BANNER), L"الخطوة 2 من 3: فحص الملفات وتقدير المساحة");
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_WORK_HEADING), L"نتائج الفحص لكل مسار محدد:");
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_BTN_NEXT), L"التالي: تنظيف الآن");
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_BTN_PREV), L"السابق");
        ShowWindow(GetDlgItem(g_hwndMain, IDC_BTN_PREV), SW_SHOW);
    } else {
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_STEP_BANNER), L"الخطوة 3 من 3: التنظيف وتقرير المساحة المحررة");
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_WORK_HEADING), L"تقرير التنظيف النهائي:");
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_BTN_NEXT), L"بدء تنظيف جديد");
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_BTN_PREV), L"السابق");
        ShowWindow(GetDlgItem(g_hwndMain, IDC_BTN_PREV), SW_SHOW);
    }

    RedrawWindow(g_hwndMain, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

struct WorkerTask {
    bool isCleanMode;
    bool autoCloseApps;
    std::vector<int> indices;
};

DWORD WINAPI WorkerThreadProc(LPVOID param) {
    WorkerTask* task = static_cast<WorkerTask*>(param);
    uint64_t totalBytes = 0;
    uint32_t totalFiles = 0;
    uint32_t totalClosedApps = 0;
    const int totalSteps = static_cast<int>(task->indices.size());
    int step = 0;

    for (int idx : task->indices) {
        const wchar_t* id = g_targets[idx].id;

        EnterCriticalSection(&g_cs);
        g_targets[idx].resultText = task->isCleanMode ? L"جاري التنظيف..." : L"جاري الفحص...";
        LeaveCriticalSection(&g_cs);
        PostMessageW(g_hwndMain, WM_APP_ITEM_UPDATE, static_cast<WPARAM>(idx), 0);

        if (!task->isCleanMode) {
            if (wcscmp(id, L"dns_cache") == 0 || wcscmp(id, L"recycle_bin") == 0) {
                EnterCriticalSection(&g_cs);
                g_targets[idx].resultText = L"جاهز للتنفيذ";
                LeaveCriticalSection(&g_cs);
            } else if (wcscmp(id, L"ram_boost") == 0) {
                uint32_t load = 0;
                uint64_t avail = 0;
                uint64_t total = 0;
                wchar_t msg[96];
                if (WinPure_GetMemoryStatus(&load, &avail, &total) == 0) {
                    swprintf(msg, 96, L"مستخدم %u%% · جاهز للتحرير", load);
                } else {
                    wcscpy(msg, L"جاهز لتحرير الذاكرة");
                }
                EnterCriticalSection(&g_cs);
                g_targets[idx].resultText = msg;
                LeaveCriticalSection(&g_cs);
            } else if (wcscmp(id, L"process_reduce") == 0) {
                WinPureScanResult res{};
                WinPure_ScanTarget(id, &res);
                totalBytes += res.totalBytes;

                wchar_t msg[96];
                if (res.fileCount > 0) {
                    swprintf(msg, 96, L"%u عملية قابلة للإيقاف (%ls)", res.fileCount, FormatBytesAr(res.totalBytes).c_str());
                } else {
                    wcscpy(msg, L"لا توجد عمليات زائدة نشطة");
                }
                EnterCriticalSection(&g_cs);
                g_targets[idx].resultText = msg;
                LeaveCriticalSection(&g_cs);
            } else {
                WinPureScanResult res{};
                WinPure_ScanTarget(id, &res);
                totalBytes += res.totalBytes;
                totalFiles += res.fileCount;

                wchar_t msg[96];
                swprintf(msg, 96, L"%ls (%u ملف)", FormatBytesAr(res.totalBytes).c_str(), res.fileCount);
                EnterCriticalSection(&g_cs);
                g_targets[idx].resultText = msg;
                LeaveCriticalSection(&g_cs);
            }
        } else {
            uint32_t closedApps = 0;
            if (task->autoCloseApps) {
                WinPure_CloseAppsForTarget(id, &closedApps);
                totalClosedApps += closedApps;
            }

            WinPureCleanResult res{};
            WinPure_CleanTarget(id, &res);
            totalBytes += res.freedBytes;
            if (wcscmp(id, L"ram_boost") != 0 && wcscmp(id, L"process_reduce") != 0) {
                totalFiles += res.deletedFiles;
            }

            std::wstring status;
            if (wcscmp(id, L"dns_cache") == 0 || wcscmp(id, L"recycle_bin") == 0) {
                status = (res.statusCode == 0) ? L"تم التنفيذ بنجاح" : L"تعذر التنفيذ";
            } else if (wcscmp(id, L"ram_boost") == 0) {
                wchar_t msg[128];
                swprintf(msg, 128, L"حُرر %ls (%u عملية)", FormatBytesAr(res.freedBytes).c_str(), res.deletedFiles);
                status = msg;
            } else if (wcscmp(id, L"process_reduce") == 0) {
                wchar_t msg[128];
                if (res.deletedFiles > 0) {
                    swprintf(msg, 128, L"أُوقفت %u عملية · حُرر %ls", res.deletedFiles, FormatBytesAr(res.freedBytes).c_str());
                } else {
                    wcscpy(msg, L"العمليات الخلفية نظيفة بالفعل");
                }
                status = msg;
            } else {
                wchar_t msg[160];
                if (closedApps > 0) {
                    swprintf(
                        msg,
                        160,
                        L"أُغلق %u تطبيق · حُرر %ls (%u ملف)",
                        closedApps,
                        FormatBytesAr(res.freedBytes).c_str(),
                        res.deletedFiles
                    );
                } else if (res.skippedFiles > 0) {
                    swprintf(
                        msg,
                        160,
                        L"حُرر %ls (%u ملف · تخطي %u)",
                        FormatBytesAr(res.freedBytes).c_str(),
                        res.deletedFiles,
                        res.skippedFiles
                    );
                } else {
                    swprintf(
                        msg,
                        160,
                        L"حُرر %ls (%u ملف)",
                        FormatBytesAr(res.freedBytes).c_str(),
                        res.deletedFiles
                    );
                }
                status = msg;
            }

            EnterCriticalSection(&g_cs);
            g_targets[idx].resultText = status;
            LeaveCriticalSection(&g_cs);
        }

        step += 1;
        int pct = (totalSteps > 0) ? (step * 100) / totalSteps : 100;
        PostMessageW(g_hwndMain, WM_APP_ITEM_UPDATE, static_cast<WPARAM>(idx), 0);
        PostMessageW(g_hwndMain, WM_APP_PROGRESS, static_cast<WPARAM>(pct), 0);
    }

    wchar_t finalBuf[180];
    if (!task->isCleanMode) {
        swprintf(
            finalBuf,
            180,
            L"اكتمل الفحص: قابل للتنظيف %ls في %u ملف.",
            FormatBytesAr(totalBytes).c_str(),
            totalFiles
        );
    } else if (totalClosedApps > 0) {
        swprintf(
            finalBuf,
            180,
            L"اكتمل التنظيف: أُغلق %u تطبيق وحُرر %ls (%u ملف).",
            totalClosedApps,
            FormatBytesAr(totalBytes).c_str(),
            totalFiles
        );
    } else {
        swprintf(
            finalBuf,
            180,
            L"اكتمل التنظيف: تم تحرير %ls وحذف %u ملف.",
            FormatBytesAr(totalBytes).c_str(),
            totalFiles
        );
    }

    EnterCriticalSection(&g_cs);
    g_summaryMessage = finalBuf;
    LeaveCriticalSection(&g_cs);

    delete task;
    PostMessageW(g_hwndMain, WM_APP_WORK_DONE, 0, 0);
    return 0;
}

void SetNavigationEnabled(bool enabled) {
    EnableWindow(GetDlgItem(g_hwndMain, IDC_BTN_NEXT), enabled ? TRUE : FALSE);
    EnableWindow(GetDlgItem(g_hwndMain, IDC_BTN_PREV), enabled ? TRUE : FALSE);
    InvalidateRect(GetDlgItem(g_hwndMain, IDC_BTN_NEXT), nullptr, FALSE);
    InvalidateRect(GetDlgItem(g_hwndMain, IDC_BTN_PREV), nullptr, FALSE);
}

std::vector<int> GetSelectedTargetIndices() {
    std::vector<int> indices;
    for (int i = 0; i < static_cast<int>(g_targets.size()); ++i) {
        LRESULT checked = SendMessageW(GetDlgItem(g_hwndMain, IDC_CHECK_BASE + i), BM_GETCHECK, 0, 0);
        if (checked == BST_CHECKED) {
            indices.push_back(i);
        }
    }
    return indices;
}

void StartStepWorker(bool isCleanMode) {
    if (g_isBusy) return;
    std::vector<int> indices = GetSelectedTargetIndices();
    if (indices.empty()) {
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_SUMMARY_TEXT), L"يرجى تحديد مسار واحد على الأقل.");
        return;
    }

    for (int i = 0; i < static_cast<int>(g_targets.size()); ++i) {
        bool selected = false;
        for (int idx : indices) {
            if (idx == i) { selected = true; break; }
        }
        g_targets[i].resultText = selected ? L"في الانتظار..." : L"غير محدد";
        SetWindowTextW(GetDlgItem(g_hwndMain, IDC_RES_VAL_BASE + i), g_targets[i].resultText.c_str());
    }

    g_currentStep = isCleanMode ? 3 : 2;
    RefreshStepVisibility();

    g_isBusy = true;
    SetNavigationEnabled(false);
    SendMessageW(GetDlgItem(g_hwndMain, IDC_PROGRESS_BAR), PBM_SETPOS, 5, 0);
    SetWindowTextW(
        GetDlgItem(g_hwndMain, IDC_SUMMARY_TEXT),
        isCleanMode ? L"جاري تنظيف المسارات المحددة..." : L"جاري فحص مسارات الكاش..."
    );

    bool autoCloseApps = (SendMessageW(GetDlgItem(g_hwndMain, IDC_CHK_AUTOCLOSE), BM_GETCHECK, 0, 0) == BST_CHECKED);
    WorkerTask* task = new WorkerTask{ isCleanMode, autoCloseApps, indices };
    HANDLE hThread = CreateThread(nullptr, 0, WorkerThreadProc, task, 0, nullptr);
    if (hThread) {
        CloseHandle(hThread);
    } else {
        delete task;
        g_isBusy = false;
        SetNavigationEnabled(true);
    }
}

void ApplyPreset(bool deepMode) {
    for (int i = 0; i < static_cast<int>(g_targets.size()); ++i) {
        bool check = deepMode ? g_targets[i].deepChecked : g_targets[i].defaultChecked;
        SendMessageW(
            GetDlgItem(g_hwndMain, IDC_CHECK_BASE + i),
            BM_SETCHECK,
            check ? BST_CHECKED : BST_UNCHECKED,
            0
        );
    }
}

void RelaunchAsAdmin() {
    wchar_t exePath[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) == 0) return;

    HINSTANCE res = ShellExecuteW(g_hwndMain, L"runas", exePath, nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(res) > 32) {
        PostQuitMessage(0);
    }
}

#ifdef WINPURE_PRO
void RegisterWeeklyAutoClean() {
    wchar_t exePath[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) == 0) return;

    wchar_t params[MAX_PATH + 160]{};
    swprintf(
        params,
        MAX_PATH + 160,
        L"/create /tn \"ABDOUX_WinPure_Pro_Weekly\" /tr \"\\\"%ls\\\" --auto-clean\" /sc weekly /d SUN /st 12:00 /f",
        exePath
    );

    HINSTANCE res = ShellExecuteW(g_hwndMain, L"open", L"schtasks.exe", params, nullptr, SW_HIDE);
    if (reinterpret_cast<INT_PTR>(res) > 32) {
        MessageBoxW(
            g_hwndMain,
            L"تم تفعيل التنظيف التلقائي الأسبوعي بنجاح (كل يوم أحد الساعة 12:00 ظهراً).",
            L"ABDOUX WinPure Pro",
            MB_OK | MB_ICONINFORMATION
        );
    } else {
        MessageBoxW(
            g_hwndMain,
            L"تعذر تسجيل المهمة التلقائية. جرب تشغيل التطبيق كمسؤول.",
            L"ABDOUX WinPure Pro",
            MB_OK | MB_ICONWARNING
        );
    }
}
#endif

void DrawRoundedCard(HDC hdc, RECT rc) {
    ThemePalette p = GetPalette();
    HBRUSH fillBrush = CreateSolidBrush(p.cardBg);
    HPEN borderPen = CreatePen(PS_SOLID, 1, p.cardBorder);
    HGDIOBJ oldBrush = SelectObject(hdc, fillBrush);
    HGDIOBJ oldPen = SelectObject(hdc, borderPen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 12, 12);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(fillBrush);
    DeleteObject(borderPen);
}

void DrawStyledButton(LPDRAWITEMSTRUCT dis, bool isPrimary) {
    ThemePalette p = GetPalette();
    bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;

    COLORREF bg = isPrimary
        ? (disabled ? RGB(100, 116, 139) : pressed ? p.accentPressedBg : p.accentBg)
        : (pressed ? p.btnHoverBg : p.btnBg);
    COLORREF border = isPrimary ? bg : p.btnBorder;
    COLORREF textCol = isPrimary
        ? RGB(255, 255, 255)
        : (disabled ? p.textMuted : p.textPrimary);

    HBRUSH brush = CreateSolidBrush(bg);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldB = SelectObject(dis->hDC, brush);
    HGDIOBJ oldP = SelectObject(dis->hDC, pen);
    RoundRect(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right, dis->rcItem.bottom, 8, 8);
    SelectObject(dis->hDC, oldB);
    SelectObject(dis->hDC, oldP);
    DeleteObject(brush);
    DeleteObject(pen);

    wchar_t label[128]{};
    GetWindowTextW(dis->hwndItem, label, 128);

    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, textCol);
    HGDIOBJ oldFont = SelectObject(dis->hDC, isPrimary ? g_fontBold : g_fontSmall);
    DrawTextW(dis->hDC, label, -1, &dis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dis->hDC, oldFont);
}

void ToggleDarkMode() {
    g_darkMode = !g_darkMode;
    RebuildThemeBrushes();
    ApplyDwmTitleBarTheme(g_hwndMain, g_darkMode);

    SetWindowTextW(
        GetDlgItem(g_hwndMain, IDC_BTN_THEME),
        g_darkMode ? L"الوضع الفاتح" : L"الوضع الداكن"
    );

    ThemePalette p = GetPalette();
    HWND hProg = GetDlgItem(g_hwndMain, IDC_PROGRESS_BAR);
    SendMessageW(hProg, PBM_SETBARCOLOR, 0, static_cast<LPARAM>(p.accentBg));
    SendMessageW(hProg, PBM_SETBKCOLOR, 0, static_cast<LPARAM>(p.btnBorder));

    RedrawWindow(g_hwndMain, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE);
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_hwndMain = hwnd;
            RebuildThemeBrushes();
            ApplyDwmTitleBarTheme(hwnd, g_darkMode);

            g_fontTitle = CreateFontW(-21, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_fontBold = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_fontNormal = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_fontSmall = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            // Top Card (14..108) with embedded ABDOUX icon
            HICON hCardIcon = static_cast<HICON>(LoadImageW(
                GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR));
            HWND hIconCtrl = CreateWindowW(L"STATIC", nullptr,
                WS_CHILD | WS_VISIBLE | SS_ICON | SS_CENTERIMAGE, 30, 28, 48, 48, hwnd,
                nullptr, nullptr, nullptr);
            if (hCardIcon) {
                SendMessageW(hIconCtrl, STM_SETIMAGE, IMAGE_ICON, reinterpret_cast<LPARAM>(hCardIcon));
            }

#ifdef WINPURE_PRO
            HWND hTitle = CreateWindowW(L"STATIC", L"صافي ويندوز البريميوم — ABDOUX Pro",
#else
            HWND hTitle = CreateWindowW(L"STATIC", L"صافي ويندوز المجاني — ABDOUX Free",
#endif
                WS_CHILD | WS_VISIBLE, 88, 22, 336, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TITLE_TEXT)), nullptr, nullptr);
            SendMessageW(hTitle, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontTitle), TRUE);

            HWND hStepBanner = CreateWindowW(L"STATIC", L"الخطوة 1 من 3: تحديد مسارات الكاش",
                WS_CHILD | WS_VISIBLE, 88, 54, 336, 20, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STEP_BANNER)), nullptr, nullptr);
            SendMessageW(hStepBanner, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontBold), TRUE);

            HWND hDisk = CreateWindowW(L"STATIC", L"جاري فحص مساحة القرص والذاكرة...",
                WS_CHILD | WS_VISIBLE, 88, 78, 415, 20, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_DISK_TEXT)), nullptr, nullptr);
            SendMessageW(hDisk, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);

            bool isAdmin = (WinPure_IsAdministrator() == 1);
            HWND hThemeBtn = CreateWindowW(L"BUTTON", L"الوضع الفاتح",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                isAdmin ? 544 : 434, 24, 102, 30, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_THEME)), nullptr, nullptr);
            SendMessageW(hThemeBtn, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);

            if (!isAdmin) {
                HWND hAdminBtn = CreateWindowW(L"BUTTON", L"تشغيل كمسؤول",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                    542, 24, 104, 30, hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_ADMIN)), nullptr, nullptr);
                SendMessageW(hAdminBtn, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);
            }

#ifdef WINPURE_PRO
            HWND hScheduleBtn = CreateWindowW(L"BUTTON", L"جدولة أسبوعية",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                532, 62, 114, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_SCHEDULE)), nullptr, nullptr);
            SendMessageW(hScheduleBtn, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);
#endif

            // Middle Card - Step 1 Controls
            HWND hPresetSafe = CreateWindowW(L"BUTTON", L"قياسي آمن",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                32, 134, 96, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_PRESET_SAFE)), nullptr, nullptr);
            SendMessageW(hPresetSafe, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);

            HWND hPresetDeep = CreateWindowW(L"BUTTON", L"تنظيف شامل",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                134, 134, 96, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_PRESET_DEEP)), nullptr, nullptr);
            SendMessageW(hPresetDeep, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);

            HWND hSelAll = CreateWindowW(L"BUTTON", L"تحديد الكل",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                448, 134, 96, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_SEL_ALL)), nullptr, nullptr);
            SendMessageW(hSelAll, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);

            HWND hClrAll = CreateWindowW(L"BUTTON", L"إلغاء الكل",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                550, 134, 96, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_CLR_ALL)), nullptr, nullptr);
            SendMessageW(hClrAll, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);

            // Step 2 & 3 Heading + Progress Bar
            HWND hWorkHead = CreateWindowW(L"STATIC", L"نتائج الفحص:",
                WS_CHILD, 32, 134, 400, 22, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_WORK_HEADING)), nullptr, nullptr);
            SendMessageW(hWorkHead, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontBold), TRUE);

            ThemePalette p = GetPalette();
            HWND hProgress = CreateWindowW(
                PROGRESS_CLASSW,
                nullptr,
                WS_CHILD | PBS_SMOOTH,
                32, 162, 614, 10,
                hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PROGRESS_BAR)),
                nullptr,
                nullptr
            );
            SendMessageW(hProgress, PBM_SETRANGE32, 0, 100);
            SendMessageW(hProgress, PBM_SETPOS, 0, 0);
            SendMessageW(hProgress, PBM_SETBARCOLOR, 0, static_cast<LPARAM>(p.accentBg));
            SendMessageW(hProgress, PBM_SETBKCOLOR, 0, static_cast<LPARAM>(p.btnBorder));

            int yStep1 = 172;
            int yWork = 186;
            for (int i = 0; i < static_cast<int>(g_targets.size()); ++i) {
                // Step 1 row
                HWND hChk = CreateWindowW(
                    L"BUTTON", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                    32, yStep1 + 3, 20, 20, hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_CHECK_BASE + i)),
                    nullptr, nullptr
                );
                if (g_targets[i].defaultChecked) {
                    SendMessageW(hChk, BM_SETCHECK, BST_CHECKED, 0);
                }

                HWND hLbl = CreateWindowW(
                    L"STATIC", g_targets[i].label,
                    WS_CHILD | WS_VISIBLE | SS_NOTIFY,
                    58, yStep1 + 2, 410, 22, hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LABEL_BASE + i)),
                    nullptr, nullptr
                );
                SendMessageW(hLbl, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontNormal), TRUE);

                HWND hTag = CreateWindowW(
                    L"STATIC", g_targets[i].tagText.c_str(),
                    WS_CHILD | WS_VISIBLE | SS_LEFT,
                    480, yStep1 + 3, 166, 20, hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STATUS_BASE + i)),
                    nullptr, nullptr
                );
                SendMessageW(hTag, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);

                // Step 2/3 result row
                HWND hResName = CreateWindowW(
                    L"STATIC", g_targets[i].label,
                    WS_CHILD,
                    32, yWork, 390, 22, hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_RES_NAME_BASE + i)),
                    nullptr, nullptr
                );
                SendMessageW(hResName, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontNormal), TRUE);

                HWND hResVal = CreateWindowW(
                    L"STATIC", L"—",
                    WS_CHILD | SS_LEFT,
                    430, yWork, 216, 22, hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_RES_VAL_BASE + i)),
                    nullptr, nullptr
                );
                SendMessageW(hResVal, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);

#ifdef WINPURE_PRO
                yStep1 += 23;
                yWork += 22;
            }

            // Auto-close running apps checkbox (Step 1)
            HWND hAutoChk = CreateWindowW(
                L"BUTTON", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                32, 483, 20, 20, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_CHK_AUTOCLOSE)),
                nullptr, nullptr
            );
            SendMessageW(hAutoChk, BM_SETCHECK, BST_CHECKED, 0);

            HWND hAutoLbl = CreateWindowW(
                L"STATIC", L"إغلاق المتصفحات والتطبيقات تلقائياً قبل التنظيف (لتنظيف 100% دون قفل)",
                WS_CHILD | WS_VISIBLE | SS_NOTIFY,
                58, 482, 588, 22, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LBL_AUTOCLOSE)),
                nullptr, nullptr
            );
            SendMessageW(hAutoLbl, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontBold), TRUE);

            // Bottom Wizard Footer Card (532..606)
            HWND hNext = CreateWindowW(L"BUTTON", L"التالي: فحص الكاش",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                32, 551, 160, 36, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_NEXT)), nullptr, nullptr);
            SendMessageW(hNext, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontBold), TRUE);

            HWND hPrev = CreateWindowW(L"BUTTON", L"السابق",
                WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                200, 551, 96, 36, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_PREV)), nullptr, nullptr);
            SendMessageW(hPrev, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontNormal), TRUE);

            HWND hSummary = CreateWindowW(
                L"STATIC", g_summaryMessage.c_str(),
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                310, 559, 338, 22, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SUMMARY_TEXT)),
                nullptr, nullptr
            );
            SendMessageW(hSummary, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);
#else
                yStep1 += 32;
                yWork += 29;
            }

            // Auto-close running apps checkbox (Step 1)
            HWND hAutoChk = CreateWindowW(
                L"BUTTON", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                32, 439, 20, 20, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_CHK_AUTOCLOSE)),
                nullptr, nullptr
            );
            SendMessageW(hAutoChk, BM_SETCHECK, BST_CHECKED, 0);

            HWND hAutoLbl = CreateWindowW(
                L"STATIC", L"إغلاق المتصفحات تلقائياً قبل التنظيف (لتفادي قفل ملفات الكاش)",
                WS_CHILD | WS_VISIBLE | SS_NOTIFY,
                58, 438, 588, 22, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LBL_AUTOCLOSE)),
                nullptr, nullptr
            );
            SendMessageW(hAutoLbl, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontBold), TRUE);

            // Bottom Wizard Footer Card (492..566)
            HWND hNext = CreateWindowW(L"BUTTON", L"التالي: فحص الكاش",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                32, 511, 160, 36, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_NEXT)), nullptr, nullptr);
            SendMessageW(hNext, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontBold), TRUE);

            HWND hPrev = CreateWindowW(L"BUTTON", L"السابق",
                WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                200, 511, 96, 36, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_PREV)), nullptr, nullptr);
            SendMessageW(hPrev, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontNormal), TRUE);

            HWND hSummary = CreateWindowW(
                L"STATIC", g_summaryMessage.c_str(),
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                310, 519, 338, 22, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SUMMARY_TEXT)),
                nullptr, nullptr
            );
            SendMessageW(hSummary, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);
#endif

            UpdateDiskAndPrivLabel();
            RefreshStepVisibility();
            return 0;
        }

        case WM_ERASEBKGND: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            RECT rc{};
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, g_canvasBrush);
            return 1;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            DrawRoundedCard(hdc, RECT{ 16, 14, 664, 108 });
#ifdef WINPURE_PRO
            DrawRoundedCard(hdc, RECT{ 16, 120, 664, 520 });
            DrawRoundedCard(hdc, RECT{ 16, 532, 664, 606 });
#else
            DrawRoundedCard(hdc, RECT{ 16, 120, 664, 480 });
            DrawRoundedCard(hdc, RECT{ 16, 492, 664, 566 });
#endif
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DRAWITEM: {
            LPDRAWITEMSTRUCT dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
            if (dis) {
                DrawStyledButton(dis, dis->CtlID == IDC_BTN_NEXT);
                return TRUE;
            }
            break;
        }

        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            HWND ctrl = reinterpret_cast<HWND>(lParam);
            int id = GetDlgCtrlID(ctrl);
            ThemePalette p = GetPalette();
            SetBkColor(hdc, p.cardBg);
            bool isAccent = (id == IDC_STEP_BANNER || id == IDC_LBL_AUTOCLOSE);
            bool isMuted = (id == IDC_DISK_TEXT || id == IDC_SUMMARY_TEXT ||
                            (id >= IDC_STATUS_BASE && id < IDC_STATUS_BASE + 20) ||
                            (id >= IDC_RES_VAL_BASE && id < IDC_RES_VAL_BASE + 20));
            SetTextColor(hdc, isAccent ? p.accentBg : (isMuted ? p.textMuted : p.textPrimary));
            return reinterpret_cast<LRESULT>(g_cardBrush);
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_LBL_AUTOCLOSE) {
                HWND hChk = GetDlgItem(hwnd, IDC_CHK_AUTOCLOSE);
                LRESULT cur = SendMessageW(hChk, BM_GETCHECK, 0, 0);
                SendMessageW(hChk, BM_SETCHECK, (cur == BST_CHECKED) ? BST_UNCHECKED : BST_CHECKED, 0);
                return 0;
            }
            if (id >= IDC_LABEL_BASE && id < IDC_LABEL_BASE + static_cast<int>(g_targets.size())) {
                int idx = id - IDC_LABEL_BASE;
                HWND hChk = GetDlgItem(hwnd, IDC_CHECK_BASE + idx);
                LRESULT cur = SendMessageW(hChk, BM_GETCHECK, 0, 0);
                SendMessageW(hChk, BM_SETCHECK, (cur == BST_CHECKED) ? BST_UNCHECKED : BST_CHECKED, 0);
                return 0;
            }

            if (id == IDC_BTN_NEXT) {
                if (g_currentStep == 1) {
                    StartStepWorker(false);
                } else if (g_currentStep == 2) {
                    StartStepWorker(true);
                } else {
                    g_currentStep = 1;
                    RefreshStepVisibility();
                }
            } else if (id == IDC_BTN_PREV) {
                if (!g_isBusy && g_currentStep > 1) {
                    g_currentStep -= 1;
                    RefreshStepVisibility();
                }
            } else if (id == IDC_BTN_SEL_ALL) {
                for (int i = 0; i < static_cast<int>(g_targets.size()); ++i) {
                    SendMessageW(GetDlgItem(hwnd, IDC_CHECK_BASE + i), BM_SETCHECK, BST_CHECKED, 0);
                }
            } else if (id == IDC_BTN_CLR_ALL) {
                for (int i = 0; i < static_cast<int>(g_targets.size()); ++i) {
                    SendMessageW(GetDlgItem(hwnd, IDC_CHECK_BASE + i), BM_SETCHECK, BST_UNCHECKED, 0);
                }
            } else if (id == IDC_BTN_PRESET_SAFE) {
                ApplyPreset(false);
            } else if (id == IDC_BTN_PRESET_DEEP) {
                ApplyPreset(true);
            } else if (id == IDC_BTN_THEME) {
                ToggleDarkMode();
            } else if (id == IDC_BTN_ADMIN) {
                RelaunchAsAdmin();
#ifdef WINPURE_PRO
            } else if (id == IDC_BTN_SCHEDULE) {
                RegisterWeeklyAutoClean();
#endif
            }
            return 0;
        }

        case WM_APP_ITEM_UPDATE: {
            int idx = static_cast<int>(wParam);
            if (idx >= 0 && idx < static_cast<int>(g_targets.size())) {
                std::wstring text;
                EnterCriticalSection(&g_cs);
                text = g_targets[idx].resultText;
                LeaveCriticalSection(&g_cs);
                SetWindowTextW(GetDlgItem(g_hwndMain, IDC_RES_VAL_BASE + idx), text.c_str());
            }
            return 0;
        }

        case WM_APP_PROGRESS: {
            SendMessageW(GetDlgItem(hwnd, IDC_PROGRESS_BAR), PBM_SETPOS, wParam, 0);
            return 0;
        }

        case WM_APP_WORK_DONE: {
            g_isBusy = false;
            SetNavigationEnabled(true);
            SendMessageW(GetDlgItem(hwnd, IDC_PROGRESS_BAR), PBM_SETPOS, 100, 0);
            UpdateDiskAndPrivLabel();
            std::wstring summary;
            EnterCriticalSection(&g_cs);
            summary = g_summaryMessage;
            LeaveCriticalSection(&g_cs);
            SetWindowTextW(GetDlgItem(hwnd, IDC_SUMMARY_TEXT), summary.c_str());
            return 0;
        }

        case WM_DESTROY: {
            if (g_canvasBrush) DeleteObject(g_canvasBrush);
            if (g_cardBrush) DeleteObject(g_cardBrush);
            if (g_fontTitle) DeleteObject(g_fontTitle);
            if (g_fontBold) DeleteObject(g_fontBold);
            if (g_fontNormal) DeleteObject(g_fontNormal);
            if (g_fontSmall) DeleteObject(g_fontSmall);
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

#ifdef WINPURE_PRO
namespace ProGate {
constexpr int IDC_GATE_INPUT  = 401;
constexpr int IDC_GATE_ERR    = 402;
constexpr int IDC_GATE_OK     = 403;
constexpr int IDC_GATE_CANCEL = 404;

bool g_gatePassed = false;
bool g_gateDone = false;
bool g_gateErrorVisible = false;
HWND g_hwndGate = nullptr;
HBRUSH g_gateCanvasBrush = nullptr;
HBRUSH g_gateCardBrush = nullptr;
HBRUSH g_gateInputBrush = nullptr;
HFONT g_gateTitleFont = nullptr;
HFONT g_gateBodyFont = nullptr;
HFONT g_gateBoldFont = nullptr;

std::wstring TrimWide(const std::wstring& s) {
    size_t start = 0;
    while (start < s.size() && iswspace(s[start])) ++start;
    size_t end = s.size();
    while (end > start && iswspace(s[end - 1])) --end;
    return s.substr(start, end - start);
}

void TryValidateGateCode() {
    wchar_t raw[128]{};
    GetWindowTextW(GetDlgItem(g_hwndGate, IDC_GATE_INPUT), raw, 128);
    std::wstring code = TrimWide(raw);
    if (_wcsicmp(code.c_str(), L"ABDOUX") == 0) {
        g_gatePassed = true;
        g_gateDone = true;
        DestroyWindow(g_hwndGate);
    } else {
        g_gateErrorVisible = true;
        HWND hErr = GetDlgItem(g_hwndGate, IDC_GATE_ERR);
        SetWindowTextW(hErr, L"كود الدخول غير صحيح. أدخل كود ABDOUX للمتابعة.");
        ShowWindow(hErr, SW_SHOW);
        HWND hInp = GetDlgItem(g_hwndGate, IDC_GATE_INPUT);
        SetFocus(hInp);
        SendMessageW(hInp, EM_SETSEL, 0, -1);
    }
}

LRESULT CALLBACK ProGateWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_hwndGate = hwnd;
            ApplyDwmTitleBarTheme(hwnd, true);
            g_gateCanvasBrush = CreateSolidBrush(RGB(9, 13, 22));
            g_gateCardBrush = CreateSolidBrush(RGB(16, 22, 34));
            g_gateInputBrush = CreateSolidBrush(RGB(22, 30, 46));

            g_gateTitleFont = CreateFontW(-18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_gateBoldFont = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_gateBodyFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            HWND hHead = CreateWindowW(L"STATIC", L"تفعيل النسخة البريميوم — ABDOUX Pro",
                WS_CHILD | WS_VISIBLE, 28, 24, 384, 26, hwnd, nullptr, nullptr, nullptr);
            SendMessageW(hHead, WM_SETFONT, reinterpret_cast<WPARAM>(g_gateTitleFont), TRUE);

            HWND hSub = CreateWindowW(L"STATIC", L"أدخل كود الدخول لفتح مميزات البريميوم:",
                WS_CHILD | WS_VISIBLE, 28, 56, 384, 20, hwnd, nullptr, nullptr, nullptr);
            SendMessageW(hSub, WM_SETFONT, reinterpret_cast<WPARAM>(g_gateBodyFont), TRUE);

            HWND hInput = CreateWindowExW(
                WS_EX_CLIENTEDGE,
                L"EDIT",
                L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | ES_CENTER,
                28, 88, 384, 30,
                hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GATE_INPUT)),
                nullptr,
                nullptr
            );
            SendMessageW(hInput, WM_SETFONT, reinterpret_cast<WPARAM>(g_gateBoldFont), TRUE);
            SendMessageW(hInput, EM_SETLIMITTEXT, 64, 0);

            HWND hErr = CreateWindowW(L"STATIC", L"",
                WS_CHILD, 28, 124, 384, 20, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GATE_ERR)), nullptr, nullptr);
            SendMessageW(hErr, WM_SETFONT, reinterpret_cast<WPARAM>(g_gateBodyFont), TRUE);

            HWND hOk = CreateWindowW(L"BUTTON", L"دخول إلى Pro",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                28, 158, 160, 34, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GATE_OK)), nullptr, nullptr);
            SendMessageW(hOk, WM_SETFONT, reinterpret_cast<WPARAM>(g_gateBoldFont), TRUE);

            HWND hCancel = CreateWindowW(L"BUTTON", L"إلغاء",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                198, 158, 96, 34, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GATE_CANCEL)), nullptr, nullptr);
            SendMessageW(hCancel, WM_SETFONT, reinterpret_cast<WPARAM>(g_gateBodyFont), TRUE);

            SetFocus(hInput);
            return 0;
        }
        case WM_ERASEBKGND: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            RECT rc{};
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, g_gateCanvasBrush);
            return 1;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            HBRUSH fillBrush = CreateSolidBrush(RGB(16, 22, 34));
            HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(74, 58, 28));
            HGDIOBJ oldB = SelectObject(hdc, fillBrush);
            HGDIOBJ oldP = SelectObject(hdc, borderPen);
            RoundRect(hdc, 12, 12, 428, 208, 12, 12);
            SelectObject(hdc, oldB);
            SelectObject(hdc, oldP);
            DeleteObject(fillBrush);
            DeleteObject(borderPen);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DRAWITEM: {
            LPDRAWITEMSTRUCT dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
            if (dis) {
                bool isPrimary = (dis->CtlID == IDC_GATE_OK);
                bool pressed = (dis->itemState & ODS_SELECTED) != 0;
                COLORREF bg = isPrimary
                    ? (pressed ? RGB(180, 83, 9) : RGB(217, 119, 6))
                    : (pressed ? RGB(42, 52, 74) : RGB(26, 34, 50));
                COLORREF border = isPrimary ? bg : RGB(74, 58, 28);
                COLORREF textCol = isPrimary ? RGB(255, 255, 255) : RGB(226, 232, 240);

                HBRUSH brush = CreateSolidBrush(bg);
                HPEN pen = CreatePen(PS_SOLID, 1, border);
                HGDIOBJ oldB = SelectObject(dis->hDC, brush);
                HGDIOBJ oldP = SelectObject(dis->hDC, pen);
                RoundRect(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right, dis->rcItem.bottom, 8, 8);
                SelectObject(dis->hDC, oldB);
                SelectObject(dis->hDC, oldP);
                DeleteObject(brush);
                DeleteObject(pen);

                wchar_t label[64]{};
                GetWindowTextW(dis->hwndItem, label, 64);
                SetBkMode(dis->hDC, TRANSPARENT);
                SetTextColor(dis->hDC, textCol);
                HGDIOBJ oldFont = SelectObject(dis->hDC, isPrimary ? g_gateBoldFont : g_gateBodyFont);
                DrawTextW(dis->hDC, label, -1, &dis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(dis->hDC, oldFont);
                return TRUE;
            }
            break;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            HWND ctrl = reinterpret_cast<HWND>(lParam);
            int id = GetDlgCtrlID(ctrl);
            SetBkColor(hdc, RGB(16, 22, 34));
            SetTextColor(hdc, (id == IDC_GATE_ERR) ? RGB(248, 113, 113) : RGB(241, 245, 249));
            return reinterpret_cast<LRESULT>(g_gateCardBrush);
        }
        case WM_CTLCOLOREDIT: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetBkColor(hdc, RGB(22, 30, 46));
            SetTextColor(hdc, RGB(251, 191, 36));
            return reinterpret_cast<LRESULT>(g_gateInputBrush);
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_GATE_OK || id == IDOK) {
                TryValidateGateCode();
                return 0;
            }
            if (id == IDC_GATE_CANCEL || id == IDCANCEL) {
                g_gatePassed = false;
                g_gateDone = true;
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CLOSE: {
            g_gatePassed = false;
            g_gateDone = true;
            DestroyWindow(hwnd);
            return 0;
        }
        case WM_DESTROY: {
            if (g_gateCanvasBrush) DeleteObject(g_gateCanvasBrush);
            if (g_gateCardBrush) DeleteObject(g_gateCardBrush);
            if (g_gateInputBrush) DeleteObject(g_gateInputBrush);
            if (g_gateTitleFont) DeleteObject(g_gateTitleFont);
            if (g_gateBoldFont) DeleteObject(g_gateBoldFont);
            if (g_gateBodyFont) DeleteObject(g_gateBodyFont);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool PromptForProAccessCode(HINSTANCE hInstance) {
    const wchar_t* gateClass = L"WinPureABDOUXProGateClass";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = ProGateWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR));
    wc.hIconSm = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    wc.lpszClassName = gateClass;
    RegisterClassExW(&wc);

    RECT rc = { 0, 0, 440, 220 };
    AdjustWindowRectEx(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE, WS_EX_LAYOUTRTL);
    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;
    int posX = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int posY = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    HWND hwnd = CreateWindowExW(
        WS_EX_LAYOUTRTL,
        gateClass,
        L"تفعيل ABDOUX Pro",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        posX, posY, winW, winH,
        nullptr, nullptr, hInstance, nullptr
    );
    if (!hwnd) return false;

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg{};
    while (!g_gateDone && GetMessageW(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN) {
            TryValidateGateCode();
            continue;
        }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            g_gatePassed = false;
            g_gateDone = true;
            DestroyWindow(hwnd);
            continue;
        }
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return g_gatePassed;
}
} // namespace ProGate
#endif

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR lpCmdLine, int nCmdShow) {
#ifdef WINPURE_PRO
    if (lpCmdLine && wcsstr(lpCmdLine, L"--auto-clean") != nullptr) {
        WinPureCleanResult dummy{};
        for (const auto& t : g_targets) {
            if (t.deepChecked) {
                uint32_t closedApps = 0;
                WinPure_CloseAppsForTarget(t.id, &closedApps);
                WinPure_CleanTarget(t.id, &dummy);
            }
        }
        return 0;
    }
#else
    (void)lpCmdLine;
#endif

    INITCOMMONCONTROLSEX icex{};
    icex.dwSize = sizeof(icex);
    icex.dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES | ICC_PROGRESS_CLASS;
    InitCommonControlsEx(&icex);

#ifdef WINPURE_PRO
    if (!ProGate::PromptForProAccessCode(hInstance)) {
        return 0;
    }
#endif

    InitializeCriticalSection(&g_cs);

#ifdef WINPURE_PRO
    const wchar_t* className = L"WinPureABDOUXProWizardClass";
    const wchar_t* windowTitle = L"صافي ويندوز البريميوم — ABDOUX Pro";
    RECT rc = { 0, 0, 680, 620 };
#else
    const wchar_t* className = L"WinPureABDOUXFreeWizardClass";
    const wchar_t* windowTitle = L"صافي ويندوز المجاني — ABDOUX Free";
    RECT rc = { 0, 0, 680, 580 };
#endif

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR));
    wc.hIconSm = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    wc.hbrBackground = nullptr;
    wc.lpszClassName = className;

    RegisterClassExW(&wc);

    AdjustWindowRectEx(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE, WS_EX_LAYOUTRTL);

    HWND hwnd = CreateWindowExW(
        WS_EX_LAYOUTRTL,
        className,
        windowTitle,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!hwnd) {
        DeleteCriticalSection(&g_cs);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    DeleteCriticalSection(&g_cs);
    return static_cast<int>(msg.wParam);
}
