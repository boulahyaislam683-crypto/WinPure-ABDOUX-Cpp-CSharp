using System;
using System.Runtime.InteropServices;

namespace WinPure.App.Interop;

[StructLayout(LayoutKind.Sequential)]
public struct WinPureScanResult
{
    public ulong TotalBytes;
    public uint FileCount;
    public uint SkippedCount;
}

[StructLayout(LayoutKind.Sequential)]
public struct WinPureCleanResult
{
    public ulong FreedBytes;
    public uint DeletedFiles;
    public uint SkippedFiles;
    public int StatusCode;
}

internal static class NativeCore
{
    private const string DllName = "WinPure.Core.dll";

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    public static extern int WinPure_ScanTarget(string targetId, out WinPureScanResult outResult);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    public static extern int WinPure_CleanTarget(string targetId, out WinPureCleanResult outResult);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int WinPure_GetSystemDriveSpace(out ulong outFreeBytes, out ulong outTotalBytes);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int WinPure_FlushDnsCache();

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int WinPure_EmptyRecycleBin();

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int WinPure_IsAdministrator();

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int WinPure_GetMemoryStatus(out uint outLoadPercent, out ulong outAvailMb, out ulong outTotalMb);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int WinPure_OptimizeRam(out ulong outFreedBytes, out uint outTrimmedProcesses);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int WinPure_GetProcessCount(out uint outProcessCount);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int WinPure_ReduceProcesses(out ulong outFreedBytes, out uint outStoppedProcesses);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    public static extern int WinPure_CloseAppsForTarget(string targetId, out uint outClosedCount);
}
