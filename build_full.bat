@echo off
setlocal
set "ROOT=%~dp0"
set "VCVARS=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
set "SDK_INC=%ROOT%deps\sdk\gtaiv-scripthook-sdk-main\ScriptHook"
set "SH_LIB=%ROOT%deps\ScriptHook_051.lib"
set "BUILD=%ROOT%build"

if not exist "%BUILD%" mkdir "%BUILD%"

call "%VCVARS%" || exit /b 1

cl /nologo /LD /O2 /MT /EHsc /W4 /DWIN32 /DNDEBUG ^
  /I"%SDK_INC%" /I"%ROOT%src" ^
  "%ROOT%src\Main.cpp" "%ROOT%src\Menu.cpp" "%ROOT%src\VehicleFeatures.cpp" "%ROOT%src\Features.cpp" "%ROOT%src\Favorites.cpp" "%ROOT%src\Logger.cpp" ^
  /Fo"%BUILD%\\" /Fd"%BUILD%\\LibertyTrainer.pdb" ^
  /Fe"%BUILD%\\LibertyTrainer.asi" ^
  /link /MACHINE:X86 /SUBSYSTEM:WINDOWS "%SH_LIB%" user32.lib

if errorlevel 1 (
  echo BUILD FAILED
  exit /b 1
)

echo BUILD OK: %BUILD%\LibertyTrainer.asi
endlocal
