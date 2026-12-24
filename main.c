/* 3D-змейка: WinAPI + OpenGL + waveOut. Всё в одном файле, ресурсы создаются кодом. */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <xinput.h>
#include <mmsystem.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

/*PORTABLE*/
#define N 21                 /* maximum board width; active size depends on difficulty */
#define MAXLEN (N*N)
#define PI 3.14159265f

/* Единственный файл для компиляции: остальные части подключаются сюда по порядку. */
#include "strings.h"
#include "state.h"
#include "game.c"
#include "world.c"
#include "snake.c"
#include "effects.c"
#include "ui.c"
#include "input.c"
#include "audio.c"
#include "gamepad.c"
#include "config.c"
#include "discord.c"
#include "window.c"
