@echo off
setlocal
cd /d "%~dp0"
echo Building Lila VST3 for Windows x64
echo Requires Visual Studio 2022 with Desktop development with C++, CMake and Git.
where cmake >nul 2>&1
if errorlevel 1 (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
)
if defined VSROOT set "PATH=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%PATH%"
where cmake >nul 2>&1
if errorlevel 1 (
 echo CMake not found. Install Visual Studio 2022 C++ tools and CMake.
 goto failure
)
if defined LILA_JUCE_PATH (
 cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DLILA_JUCE_PATH=%LILA_JUCE_PATH%"
) else (
 cmake -S . -B build -G "Visual Studio 17 2022" -A x64
)
if errorlevel 1 goto failure
cmake --build build --config Release --target Lila_VST3 lila_dsp_tests
if errorlevel 1 goto failure
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto failure
if not exist "build\Lila_artefacts\Release\VST3\Lila.vst3" goto failure
if not exist dist mkdir dist
if exist "dist\Lila.vst3" (
 echo dist\Lila.vst3 already exists. Rename or remove your previous build, then rerun.
 goto failure
)
xcopy "build\Lila_artefacts\Release\VST3\Lila.vst3" "dist\Lila.vst3\" /E /I /Y
if errorlevel 1 goto failure
echo.
echo Build complete: dist\Lila.vst3
echo Copy the entire Lila.vst3 bundle to the Windows Common Files VST3 folder.
echo In FL Studio, open Options ^> Manage plugins and scan.
pause
exit /b 0
:failure
echo.
echo Build stopped. Check the first error above.
pause
exit /b 1
