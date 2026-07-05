@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" > NUL
cd /d "c:\nnameuy's project\RhythmDash"
set CMAKE="C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
%CMAKE% -S . -B out/build/debug -G Ninja -DCMAKE_PREFIX_PATH="C:/Qt/6.11.1/msvc2022_64" -DCMAKE_BUILD_TYPE=Debug 2>&1
echo ========== CONFIGURE DONE ==========
%CMAKE% --build out/build/debug 2>&1 | findstr /i /c:"error" /c:"warning C"
echo ========== BUILD DONE ==========
