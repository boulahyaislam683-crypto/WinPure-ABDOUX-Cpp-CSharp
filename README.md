# صافي ويندوز (WinPure) — تطبيق C++ و C# لتنظيف كاش ويندوز

## البنية البرمجية
- **WinPure.Core (C++17 Win32 DLL)**: محرك فحص وتنظيف عالي السرعة يتعامل مباشرة مع واجهات Windows API (`FindFirstFileExW`, `DeleteFileW`, `DnsFlushResolverCache`, `SHEmptyRecycleBinW`, وخدمة `wuauserv`).
- **WinPure.App (C# .NET 8 WPF)**: واجهة سطح مكتب عربية بسيطة وخفيفة تتصل بمحرك C++ عبر `P/Invoke` (`DllImport("WinPure.Core.dll")`).

## متطلبات البناء على ويندوز
1. Visual Studio 2022 (أو Build Tools) مع حزمتي:
   - Desktop development with C++
   - .NET desktop development (.NET 8 SDK)
2. افتح `WinPure.sln` واختر `Release | x64` ثم اضغط Build، أو شغّل `build.bat` مباشرة للحصول على `dist\WinPure\WinPure.exe`.
