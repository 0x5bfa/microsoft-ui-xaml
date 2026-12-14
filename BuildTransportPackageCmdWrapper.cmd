set winui_echo=1
call init.cmd /verbose %1
call "%~dp0eng\build\Build.cmd" /pack /version %2
