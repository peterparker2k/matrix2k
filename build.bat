@echo off
rem Builds Release\matrix_reloaded.scr without Code::Blocks.
rem Set MINGW to your MinGW-w64 folder.
setlocal
cd /d "%~dp0"
set MINGW=D:\programs\CodeBlocks\MinGW
set PATH=%MINGW%\bin;%PATH%
set CFLAGS=-O2 -W -fexceptions -DWIN32 -DNDEBUG -D_WINDOWS -D_MBCS
set OBJ=Release\obj
if exist %OBJ% rmdir /s /q %OBJ%
mkdir %OBJ%
if exist Release\matrix_reloaded.scr del Release\matrix_reloaded.scr
(
echo === Build started %DATE% %TIME% ===
g++ --version
for %%F in (src\*.cpp src\Matrix\*.cpp) do (
  echo Compiling %%F
  g++ %CFLAGS% -c %%F -o %OBJ%\%%~nF.o
)
echo Compiling resources
windres --include-dir=res --include-dir=src -J rc -O coff -i res\ScreenSaver.rc -o %OBJ%\ScreenSaver.res
echo Linking
g++ -s -static -mwindows -o Release\matrix_reloaded.scr %OBJ%\*.o %OBJ%\ScreenSaver.res -lkernel32 -luser32 -lgdi32 -lwinmm
if exist Release\matrix_reloaded.scr (echo === BUILD OK: Release\matrix_reloaded.scr ===) else (echo === BUILD FAILED ===)
) > build.log 2>&1
type build.log
pause
