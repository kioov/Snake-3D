/* ================= окно и шрифты ================= */
static HWND wnd;
static HDC dc;
static HFONT fonts[3][2];          /* [размер][0 - основной, 1 - корейский] */
static GLuint glyph[3][65536];
static short advance[3][65536];
static int fontH;

static void makeFonts(int h) {
    static const int size[3] = {18, 26, 66};
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 2; k++) {
            if (fonts[i][k]) DeleteObject(fonts[i][k]);
            fonts[i][k] = CreateFontW(-(size[i] * h / 760), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                      ANTIALIASED_QUALITY, 0, k ? L"Malgun Gothic" : L"Segoe UI");
        }
        for (int c = 0; c < 65536; c++)
            if (glyph[i][c]) { glDeleteLists(glyph[i][c], 1); glyph[i][c] = 0; }
    }
    fontH = h;
}

static void loadGlyph(int size, unsigned c) {
    if (glyph[size][c]) return;
    SelectObject(dc, fonts[size][c >= 0x1100 && c <= 0xD7FF]);
    SIZE sz;
    wchar_t ch = (wchar_t)c;
    GetTextExtentPoint32W(dc, &ch, 1, &sz);
    advance[size][c] = (short)sz.cx;
    glyph[size][c] = glGenLists(1);
    wglUseFontBitmapsW(dc, c, 1, glyph[size][c]);
}

static void drawText(int size, float x, float y, const wchar_t *s) {
    glRasterPos2f(x, y);
    for (; *s; s++) { loadGlyph(size, *s); glCallList(glyph[size][*s]); }
}

static float textW(int size, const wchar_t *s) {
    int w = 0;
    for (; *s; s++) { loadGlyph(size, *s); w += advance[size][*s]; }
    return w * 760.0f / fontH;
}

static void languageChanged(void) { SetWindowTextW(wnd, T(S_TITLE)); }

static void setVideo(void) {
    static const int res[4][2] = {{1100, 760}, {1280, 720}, {1600, 900}, {1920, 1080}};
    MONITORINFO mi = {sizeof(mi)};
    GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &mi);
    RECT m = mi.rcMonitor;
    if (cfg[C_FULL]) {
        SetWindowLongPtrW(wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(wnd, HWND_TOP, m.left, m.top, m.right - m.left, m.bottom - m.top, SWP_FRAMECHANGED);
    } else {
        RECT r = {0, 0, res[cfg[C_RES]][0], res[cfg[C_RES]][1]};
        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
        int w = r.right - r.left, h = r.bottom - r.top;
        RECT wa = mi.rcWork;
        if (w > wa.right - wa.left) w = wa.right - wa.left;
        if (h > wa.bottom - wa.top) h = wa.bottom - wa.top;
        SetWindowLongPtrW(wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(wnd, HWND_NOTOPMOST, wa.left + (wa.right - wa.left - w) / 2,
                     wa.top + (wa.bottom - wa.top - h) / 2, w, h, SWP_FRAMECHANGED);
    }
    BOOL (WINAPI *swap)(int) = (void *)wglGetProcAddress("wglSwapIntervalEXT");
    if (swap) swap(cfg[C_VSYNC]);
}

static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_KEYDOWN:
        if (!(lp & (1 << 30))) keyDown((int)wp);   /* без автоповтора */
        return 0;

    case WM_LBUTTONDOWN:
        /* In active gameplay the left mouse button grabs the camera. */
        if (screen == SC_PLAY && !paused && !dead && waiting < 0) {
            camDragging = 1;
            camLastX = GET_X_LPARAM(lp);
            camLastY = GET_Y_LPARAM(lp);
            SetCapture(h);
            SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_SIZEALL));
            return 0;
        }
        /* Otherwise it remains a normal menu/UI click. */
        {
            RECT rc; GetClientRect(h, &rc);
            if (rc.bottom > 0)
                mouse(GET_X_LPARAM(lp) * 760.0f / rc.bottom,
                      GET_Y_LPARAM(lp) * 760.0f / rc.bottom, 1, 1);
            return 0;
        }

    case WM_LBUTTONUP:
        if (camDragging) {
            camDragging = 0;
            ReleaseCapture();
            SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_ARROW));
            return 0;
        }
        return 0;

    case WM_MOUSEMOVE:
        if (camDragging) {
            int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
            camYaw += (x - camLastX) * 0.008f;
            camPitch += (camLastY - y) * 0.008f;
            camPitch = fmaxf(0.18f, fminf(1.38f, camPitch));
            if (camYaw > 2.0f * PI || camYaw < -2.0f * PI) camYaw = fmodf(camYaw, 2.0f * PI);
            camLastX = x; camLastY = y;
            return 0;
        }
        {
            RECT rc; GetClientRect(h, &rc);
            if (rc.bottom > 0)
                mouse(GET_X_LPARAM(lp) * 760.0f / rc.bottom,
                      GET_Y_LPARAM(lp) * 760.0f / rc.bottom, 0, 1);
            return 0;
        }

    case WM_RBUTTONDOWN: {
        RECT rc; GetClientRect(h, &rc);
        if (rc.bottom > 0)
            mouse(GET_X_LPARAM(lp) * 760.0f / rc.bottom,
                  GET_Y_LPARAM(lp) * 760.0f / rc.bottom, 1, -1);
        return 0;
    }

    case WM_MOUSEWHEEL:
        if (screen == SC_PLAY) {
            int notches = GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA;
            camDist *= powf(0.88f, (float)notches);
            camDist = fmaxf(0.55f, fminf(2.0f, camDist));
            return 0;
        }
        break;

    case WM_CAPTURECHANGED:
        camDragging = 0;
        return 0;

    case WM_KILLFOCUS:
        camDragging = 0;
        if (screen == SC_PLAY && !dead) { paused = 1; sel = 0; }
        return 0;
    case WM_CLOSE: case WM_DESTROY: running = 0; return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

/* ищем формат пикселей со сглаживанием через временное окно */
static int findMsaaFormat(HINSTANCE inst, PIXELFORMATDESCRIPTOR *pfd) {
    HWND tmp = CreateWindowW(L"STATIC", L"", WS_POPUP, 0, 0, 8, 8, NULL, NULL, inst, NULL);
    HDC d = GetDC(tmp);
    SetPixelFormat(d, ChoosePixelFormat(d, pfd), pfd);
    HGLRC rc = wglCreateContext(d);
    wglMakeCurrent(d, rc);
    BOOL (WINAPI *choose)(HDC, const int *, const float *, UINT, int *, UINT *) =
        (void *)wglGetProcAddress("wglChoosePixelFormatARB");
    int fmt = 0;
    UINT n = 0;
    const int attr[] = {0x2001, 1, 0x2010, 1, 0x2011, 1, 0x2013, 0x202B, 0x2014, 32, 0x2022, 24,
                        0x2023, 8, 0x2041, 1, 0x2042, 4, 0};
    if (!choose || !choose(d, attr, NULL, 1, &fmt, &n) || !n) fmt = 0;
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(rc);
    ReleaseDC(tmp, d);
    DestroyWindow(tmp);
    return fmt;
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prevInst, LPSTR cmd, int show) {
    (void)prevInst; (void)cmd; (void)show;
    SetProcessDPIAware();
    loadConfig();
    PIXELFORMATDESCRIPTOR pfd = {sizeof(pfd), 1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;                          /* для теней */
    int msaa = findMsaaFormat(inst, &pfd);

    WNDCLASSW wc = {0};
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));   /* значок в окне и на панели задач */
    wc.lpszClassName = L"Snake3D";
    RegisterClassW(&wc);
    wnd = CreateWindowW(L"Snake3D", T(S_TITLE), WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 760, NULL, NULL, inst, NULL);
    dc = GetDC(wnd);
    if (!msaa || !SetPixelFormat(dc, msaa, &pfd))
        SetPixelFormat(dc, ChoosePixelFormat(dc, &pfd), &pfd);
    HGLRC gl = wglCreateContext(dc);
    if (!gl || !wglMakeCurrent(dc, gl)) {
        MessageBoxW(wnd, T(S_GLERR), T(S_TITLE), MB_ICONERROR);
        return 1;
    }
    InitializeCriticalSection(&lock);
    buildSounds();
    buildModels();
    srand((unsigned)time(NULL));
    reset();
    setVideo();
    CreateThread(NULL, 0, audioThread, NULL, 0, NULL);
    padInit();
    discordInit();
    timeBeginPeriod(1);

    LARGE_INTEGER freq, last, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    while (running) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (applyVideo) { applyVideo = 0; setVideo(); }
        if (rebuild) { rebuild = 0; unsigned r = rand(); buildModels(); srand(r ^ (unsigned)time(NULL)); }
        static const int limit[4] = {60, 120, 144, 0};
        double frame;
        for (;;) {
            QueryPerformanceCounter(&now);
            frame = (double)(now.QuadPart - last.QuadPart) / freq.QuadPart;
            if (!limit[cfg[C_FPS]] || frame >= 1.0 / limit[cfg[C_FPS]]) break;
            Sleep(1);
        }
        last = now;
        if (frame > 0) fps += ((float)(1.0 / frame) - fps) * 0.05f;
        discordTick(frame > 0.1 ? 0.1f : (float)frame);
        padPoll(frame > 0.1 ? 0.1f : (float)frame, GetForegroundWindow() == wnd);
        update(frame > 0.1 ? 0.1f : (float)frame);

        RECT rc;
        GetClientRect(wnd, &rc);
        if (rc.bottom < 1 || rc.right < 1) { Sleep(20); continue; }
        if (rc.bottom != fontH) makeFonts(rc.bottom);
        render3d(rc.right, rc.bottom);
        renderUI(rc.right, rc.bottom);
        SwapBuffers(dc);
    }
    motor(0);
    saveConfig();
    timeEndPeriod(1);
    return 0;
}
