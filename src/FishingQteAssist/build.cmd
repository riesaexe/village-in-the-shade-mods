@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
cl /nologo /utf-8 /std:c++17 /O2 /MT /W4 /LD probe.cpp /link /out:FishingQteProbe.dll

