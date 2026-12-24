@echo off
windres snake.rc -O coff -o snake.res
gcc -O2 -s -finput-charset=UTF-8 main.c snake.res -o Snake3D.exe -mwindows -static -lopengl32 -lglu32 -lwinmm -lgdi32
if errorlevel 1 (echo Build failed) else (echo Done: Snake3D.exe)
pause
