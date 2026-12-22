@echo off
rem version.dll を作る（python と ziglang が要る）。 build.bat test でテスト用の test.exe も作る
setlocal
if not exist "%~dp0work\tmp" mkdir "%~dp0work\tmp"
if not exist "%~dp0test" mkdir "%~dp0test"
cd /d "%~dp0src"
set "ZIG_GLOBAL_CACHE_DIR=%~dp0work\tmp\zig"
set "ZIG_LOCAL_CACHE_DIR=%~dp0work\tmp\zig"
set "TMP=%~dp0work\tmp"
set "TEMP=%~dp0work\tmp"
set "PYTHONUTF8=1"
python ..\tools\gen_proxy.py || exit /b 1
python -m ziglang rc /c65001 -fo ..\build\version.res version.rc || exit /b 1
python -m ziglang cc -target x86_64-windows-gnu -O2 -shared -s -Wall -Wno-unused-function -Wno-empty-body -o ..\build\version.dll iwdjp.c ..\build\proxy.c ..\build\version.def ..\build\version.res -lkernel32 -luser32 || exit /b 1
if /i "%~1"=="test" python -m ziglang cc -target x86_64-windows-gnu -O2 -municode -Wno-unused-function -Wno-empty-body -Wl,--image-base=0x180000000 -o ..\test\test.exe test.c -lkernel32 -luser32 || exit /b 1
echo built
