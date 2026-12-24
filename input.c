/* ================= ввод ================= */
static void setTab(int t) { tab = (t + 4) % 4; sel = tab; }

static void activate(int i, int delta) {
    if (i < 0 || i >= nitems) return;
    int id = items[i].id;
    sfx(SFX_CLICK);
    if (id >= I_KEY) { waiting = id - I_KEY; return; }
    if (id >= I_CFG) {
        int c = id - I_CFG, v = cfg[c] + delta;
        if (c >= C_MASTER && c <= C_AMB) v = v < 0 ? 0 : v > 10 ? 10 : v;
        else v = (v + cfgMax[c] + 1) % (cfgMax[c] + 1);
        cfg[c] = v;
        if (c == C_FULL || c == C_RES || c == C_VSYNC) applyVideo = 1;
        if (c == C_GRASS) rebuild = 1;
        saveConfig();
        return;
    }
    if (id >= I_TAB) { setTab(id - I_TAB); return; }
    if (id >= I_LANG) { lang = id - I_LANG; languageChanged(); saveConfig(); return; }
    if (id >= I_DIFF_EASY && id <= I_DIFF_HARD) {
        difficulty = id - I_DIFF_EASY;
        applyDifficulty();
        rebuild = 1;
        saveConfig();
        screen = backTo == SC_PLAY ? SC_PLAY : SC_MENU;
        reset();
        sel = 0;
        return;
    }
    switch (id) {
    case I_PLAY: case I_RESTART: screen = SC_PLAY; reset(); break;
    case I_OPTIONS: backTo = screen; screen = SC_OPTIONS; tab = 0; break;
    case I_BACK: screen = screen == SC_LANG ? SC_MENU : backTo; break;
    case I_GLOBE: screen = SC_LANG; sel = lang; return;
    case I_DIFFICULTY: backTo = screen; screen = SC_DIFFICULTY; sel = difficulty; return;
    case I_RESUME: paused = 0; break;
    case I_MENU: screen = SC_MENU; reset(); break;
    case I_EXIT: running = 0; break;
    case I_DEFAULTS: memcpy(keys, defKeys, sizeof(keys)); saveConfig(); return;
    }
    sel = 0;
}

static int bound(int a, int k) { return k && (keys[a][0] == k || keys[a][1] == k); }

static void keyDown(int k) {
    if (waiting >= 0) {
        int a = waiting / 2, s = waiting % 2;
        if (k == VK_DELETE) keys[a][s] = 0;
        else if (k != VK_ESCAPE && k != VK_F11) {
            for (int i = 0; i < A_COUNT; i++) for (int j = 0; j < 2; j++)
                if (keys[i][j] == k) keys[i][j] = keys[a][s];   /* клавиши меняются местами */
            keys[a][s] = k;
        }
        waiting = -1; saveConfig(); return;
    }
    if (k == VK_F11) { cfg[C_FULL] = !cfg[C_FULL]; applyVideo = 1; saveConfig(); return; }
    if (screen == SC_PLAY && !dead && !paused) {
        if (bound(A_UP, k)) turn(0, -1);
        else if (bound(A_DOWN, k)) turn(0, 1);
        else if (bound(A_LEFT, k)) turn(-1, 0);
        else if (bound(A_RIGHT, k)) turn(1, 0);
        else if (bound(A_CAML, k)) { camYaw = fmodf(camYaw - 0.1f, 2.0f * PI); }
        else if (bound(A_CAMR, k)) { camYaw = fmodf(camYaw + 0.1f, 2.0f * PI); }
        else if (bound(A_ZIN, k)) { if (camDist > 0.55f) camDist -= 0.08f; }
        else if (bound(A_ZOUT, k)) { if (camDist < 2.0f) camDist += 0.08f; }
        else if (bound(A_MUTE, k)) muted = !muted;
        else if (bound(A_RESTART, k) && k != VK_RETURN && k != VK_SPACE) reset();
        else if (bound(A_PAUSE, k) || k == VK_ESCAPE) { paused = 1; sel = 0; }
        return;
    }
    if (k == VK_ESCAPE) {
        if (screen == SC_DIFFICULTY) screen = backTo;
        else if (screen == SC_LANG) screen = SC_MENU;
        else if (screen == SC_OPTIONS) screen = backTo;
        else if (screen == SC_PLAY && dead) { screen = SC_MENU; reset(); }
        else if (screen == SC_PLAY) paused = 0;
        sel = 0; return;
    }
    if (screen == SC_PLAY && paused && bound(A_PAUSE, k)) { paused = 0; return; }
    if (screen == SC_PLAY && dead) {
        if (deadT < 0.6f) return;                  /* чтобы не пропустить экран случайно */
        if (bound(A_RESTART, k)) { reset(); return; }
    }
    buildUI();
    if (!nitems) return;
    int id = items[sel].id;
    int left = k == VK_LEFT || k == 'A', right = k == VK_RIGHT || k == 'D';
    if (k == VK_UP || k == 'W') { sel = (sel + nitems - 1) % nitems; sfx(SFX_MOVE); }
    else if (k == VK_DOWN || k == 'S' || k == VK_TAB) { sel = (sel + 1) % nitems; sfx(SFX_MOVE); }
    else if (k == VK_RETURN || k == VK_SPACE) activate(sel, 1);
    else if (left || right) {
        int d = right ? 1 : -1;
        if (id >= I_KEY || id == I_RESTART || id == I_MENU) { sel = (sel + nitems + d) % nitems; sfx(SFX_MOVE); }
        else if (id >= I_CFG) activate(sel, d);
        else if (id >= I_TAB) { setTab(tab + d); sfx(SFX_MOVE); }
    }
}

static void mouse(float x, float y, int click, int delta) {
    if (waiting >= 0) return;
    buildUI();
    for (int i = 0; i < nitems; i++) {
        Item *it = &items[i];
        if (x < it->x || x > it->x + it->w || y < it->y || y > it->y + it->h) continue;
        if (sel != i && !click) sfx(SFX_MOVE);
        sel = i;
        if (click) {
            if (it->id >= I_CFG && it->id < I_KEY && x < it->x + it->w - 130) delta = -delta;
            activate(i, delta);
        }
        return;
    }
}
