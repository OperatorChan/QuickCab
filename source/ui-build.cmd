@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /O2 /MT /std:c++20 /W1 /EHsc /Brepro /DNDEBUG /Iimgui /DIMGUI_USER_CONFIG="\"../imconfig_game.h\"" /c /Fobuild\ imgui\imgui.cpp imgui\imgui_draw.cpp imgui\imgui_tables.cpp imgui\imgui_widgets.cpp || exit /b 1
lib /nologo /out:build\gui.lib build\imgui.obj build\imgui_draw.obj build\imgui_tables.obj build\imgui_widgets.obj || exit /b 1
exit /b 0
