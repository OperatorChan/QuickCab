@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if not exist build\gui.lib call ui-build.cmd || exit /b 1
cl /nologo /utf-8 /O2 /MT /std:c++20 /W4 /EHsc /Brepro /Fo:build\QuickCab.obj /LD QuickCab.cpp /Fe:build\QuickCab.dll /link /Brepro build\gui.lib user32.lib || exit /b 1
cl /nologo /utf-8 /O2 /MT /std:c++20 /W4 /EHsc /Fo:build\tests.obj tests.cpp /Fe:build\tests.exe /link build\gui.lib user32.lib || exit /b 1
build\tests.exe %* || exit /b 1
copy /y build\QuickCab.dll ..\mods\QuickCab\QuickCab.dll >nul || exit /b 1
echo QuickCab built.
