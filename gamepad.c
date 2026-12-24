/* ================= геймпад (XInput) ================= */
typedef DWORD (WINAPI *PadGet)(DWORD, XINPUT_STATE *);
typedef DWORD (WINAPI *PadSet)(DWORD, XINPUT_VIBRATION *);
static PadGet padGet;
static PadSet padSet;
static int padIndex = -1;
static float rumbleLeft;

static void padInit(void) {
    static const wchar_t *dll[] = {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"};
    for (int i = 0; i < 3 && !padGet; i++) {
        HMODULE m = LoadLibraryW(dll[i]);
        if (!m) continue;
        padGet = (PadGet)(void *)GetProcAddress(m, "XInputGetState");
        padSet = (PadSet)(void *)GetProcAddress(m, "XInputSetState");
    }
}

static void motor(float power) {
    if (padIndex < 0 || !padSet) return;
    XINPUT_VIBRATION v = {(WORD)(power * 65535), (WORD)(power * 45000)};
    padSet(padIndex, &v);
}

static void rumble(float power, float sec) { motor(power); rumbleLeft = sec; }

static float axis(SHORT v) {                       /* с мёртвой зоной */
    float a = v / 32767.0f;
    return fabsf(a) < 0.28f ? 0 : a;
}

static void padPoll(float dt, int focused) {
    static WORD held;
    static float retry, repeat;
    static int lastDir;
    if (rumbleLeft > 0 && (rumbleLeft -= dt) <= 0) motor(0);
    if (!padGet) return;

    XINPUT_STATE s;
    if (padIndex < 0) {                            /* ищем геймпад раз в секунду */
        if ((retry -= dt) > 0) return;
        retry = 1.0f;
        for (int i = 0; i < 4 && padIndex < 0; i++)
            if (padGet(i, &s) == ERROR_SUCCESS) padIndex = i;
        if (padIndex < 0) return;
    }
    if (padGet(padIndex, &s) != ERROR_SUCCESS) {
        padIndex = -1; held = 0;
        if (screen == SC_PLAY && !dead) paused = 1;
        return;
    }
    if (!focused) { motor(0); return; }

    XINPUT_GAMEPAD *g = &s.Gamepad;
    WORD pressed = g->wButtons & ~held;
    held = g->wButtons;

    float lx = axis(g->sThumbLX), ly = axis(g->sThumbLY);
    int d = 0;                                     /* 1 вверх, 2 вниз, 3 влево, 4 вправо */
    if (g->wButtons & XINPUT_GAMEPAD_DPAD_UP) d = 1;
    else if (g->wButtons & XINPUT_GAMEPAD_DPAD_DOWN) d = 2;
    else if (g->wButtons & XINPUT_GAMEPAD_DPAD_LEFT) d = 3;
    else if (g->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) d = 4;
    else if (fabsf(lx) > 0.5f || fabsf(ly) > 0.5f)
        d = fabsf(ly) >= fabsf(lx) ? (ly > 0 ? 1 : 2) : (lx < 0 ? 3 : 4);

    if (waiting >= 0) {                            /* назначение клавиши: B отменяет */
        if (pressed & XINPUT_GAMEPAD_B) keyDown(VK_ESCAPE);
        lastDir = d;
        return;
    }

    int playing = screen == SC_PLAY && !dead && !paused;
    if (playing) {
        static const int dx[5] = {0, 0, 0, -1, 1}, dz[5] = {0, -1, 1, 0, 0};
        if (d && d != lastDir) turn(dx[d], dz[d]);
        if (pressed & XINPUT_GAMEPAD_START) keyDown(VK_ESCAPE);
        camYaw = fmodf(camYaw + axis(g->sThumbRX) * 2.2f * dt, 2 * PI);
        camPitch = fmaxf(0.18f, fminf(1.38f, camPitch + axis(g->sThumbRY) * 1.3f * dt));
        camDist = fmaxf(0.55f, fminf(2.0f, camDist + (g->bLeftTrigger - g->bRightTrigger) / 255.0f * 1.2f * dt));
    } else {
        repeat -= dt;
        if (d && (d != lastDir || repeat <= 0)) {
            static const int key[5] = {0, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT};
            repeat = d != lastDir ? 0.4f : 0.14f;
            keyDown(key[d]);
        }
        if (pressed & XINPUT_GAMEPAD_A) keyDown(VK_RETURN);
        if (pressed & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) keyDown(VK_ESCAPE);
        if (screen == SC_OPTIONS && (pressed & XINPUT_GAMEPAD_LEFT_SHOULDER)) setTab(tab - 1);
        if (screen == SC_OPTIONS && (pressed & XINPUT_GAMEPAD_RIGHT_SHOULDER)) setTab(tab + 1);
    }
    lastDir = d;
}

