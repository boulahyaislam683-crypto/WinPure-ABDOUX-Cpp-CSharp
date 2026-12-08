@echo off
setlocal
echo Building WinPure (C++ Native Engine + C# WPF App)...

for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do set "MSBUILD=%%i"

if not defined MSBUILD (
    echo Error: MSBuild / Visual Studio 2022 Build Tools not found.
    echo Install Visual Studio 2022 with "Desktop development with C++" and ".NET desktop development".
    pause
    exit /b 1
)

"%MSBUILD%" "WinPure.Core\WinPure.Core.vcxproj" /p:Configuration=Release /p:Platform=x64 /m
if %errorlevel% neq 0 exit /b %errorlevel%

dotnet build "WinPure.App\WinPure.App.csproj" -c Release -o dist\WinPure
if %errorlevel% neq 0 exit /b %errorlevel%

copy /y "x64\Release\WinPure.Core.dll" "dist\WinPure\WinPure.Core.dll" >nul
echo.
echo Build succeeded! Executable ready at: dist\WinPure\WinPure.exe
pause
