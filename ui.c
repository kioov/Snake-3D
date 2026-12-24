/* ================= интерфейс (высота экрана = 760 условных единиц) ================= */
typedef struct { float x, y, w, h; int id; wchar_t label[48], value[96]; } Item;
static Item items[48];
static int nitems;
static float UW = 1100;

enum { I_NONE, I_PLAY, I_OPTIONS, I_EXIT, I_RESUME, I_MENU, I_RESTART, I_BACK, I_DEFAULTS, I_GLOBE,
       I_DIFFICULTY, I_DIFF_EASY = 20, I_DIFF_NORMAL, I_DIFF_HARD, I_LANG = 50,
       I_TAB = 100, I_CFG = 200, I_KEY = 300 };

static void add(float x, float y, float w, float h, int id, const wchar_t *label, const wchar_t *value) {
    Item *it = &items[nitems++];
    it->x = x; it->y = y; it->w = w; it->h = h; it->id = id;
    wcsncpy(it->label, label, 47); it->label[47] = 0;
    wcsncpy(it->value, value, 95); it->value[95] = 0;
}

static const wchar_t *valueText(int c) {
    static wchar_t b[40];
    static const wchar_t *res[] = {L"1100 x 760", L"1280 x 720", L"1600 x 900", L"1920 x 1080"};
    static const wchar_t *fpsn[] = {L"60", L"120", L"144"};
    int v = cfg[c];
    if (c == C_SHIELDWALL) return T(v ? S_WALLWAIT : S_WALLTURN);
    if (c == C_FULL) return v ? T(S_BORDERLESS) : T(S_WINDOW);
    if (c == C_RES) return cfg[C_FULL] ? T(S_FULL) : res[v];
    if (c == C_FPS) return v < 3 ? fpsn[v] : T(S_NOLIMIT);
    if (c == C_GRASS) return T(S_G0 + v);
    if (c == C_SKIN) return T(S_SK0 + v);
    if (c >= C_MASTER && c <= C_AMB) { swprintf(b, 40, L"%d%%", v * 10); return b; }
    return v ? T(S_ON) : T(S_OFF);
}

static void buildUI(void) {
    float cx = UW / 2;
    nitems = 0;
    if (screen == SC_MENU) {
        add(cx - 170, 300, 340, 54, I_PLAY, T(S_PLAY), L"");
        add(cx - 170, 366, 340, 54, I_DIFFICULTY, T(S_DIFF), L"");
        add(cx - 170, 432, 340, 54, I_OPTIONS, T(S_OPTIONS), L"");
        add(cx - 170, 498, 340, 54, I_EXIT, T(S_EXIT), L"");
        add(UW - 100, 24, 72, 72, I_GLOBE, L"", L"");
    } else if (screen == SC_DIFFICULTY) {
        wchar_t details[96];
        for (int d = 0; d < 3; d++) {
            swprintf(details, 96, L"%ls: %d ms   %ls: %dx%d   %ls: %d-%d",
                     T(S_SPEED), (int)(diffSpeed[d] * 1000.0f), T(S_FIELD),
                     diffBoard[d], diffBoard[d], T(S_ROCKS), diffStartRocks[d], diffRockLimit[d]);
            add(cx - 350, 205 + d * 112, 700, 88, I_DIFF_EASY + d,
                T(S_EASY + d), details);
        }
        add(cx - 350, 540, 700, 50, I_CFG + C_SHIELDWALL, T(S_WALLSHIELD), valueText(C_SHIELDWALL));
        add(cx - 140, 610, 280, 54, I_BACK, T(S_BACK), L"");
    } else if (screen == SC_LANG) {
        for (int i = 0; i < LANGS; i++) add(cx - 180, 180 + i * 64, 360, 52, I_LANG + i, LANGNAME[i], L"");
        add(cx - 130, 594, 260, 50, I_BACK, T(S_BACK), L"");
    } else if (screen == SC_OPTIONS) {
        static const int first[] = {C_FULL, C_MSAA, C_MASTER}, last[] = {C_SHOWFPS, C_SKIN, C_AMB};
        for (int i = 0; i < 4; i++) add(cx - 410 + i * 208, 110, 196, 48, I_TAB + i, T(S_TAB0 + i), L"");
        if (tab < 3) {
            for (int c = first[tab], r = 0; c <= last[tab]; c++, r++)
                add(cx - 330, 190 + r * 52, 660, 44, I_CFG + c, T(S_C0 + c), valueText(c));
        } else for (int a = 0; a < A_COUNT; a++) for (int k = 0; k < 2; k++)
            add(cx - 90 + k * 210, 204 + a * 38, 196, 32, I_KEY + a * 2 + k, L"",
                waiting == a * 2 + k ? T(S_PRESS) : keyName(keys[a][k]));
        if (tab == 3) add(cx - 330, 660, 320, 50, I_DEFAULTS, T(S_DEFAULTS), L"");
        add(tab == 3 ? cx + 10 : cx - 160, 660, 320, 50, I_BACK, T(S_BACK), L"");
    } else if (dead) {
        add(cx - 250, 520, 240, 58, I_RESTART, T(S_AGAIN), L"");
        add(cx + 10, 520, 240, 58, I_MENU, T(S_TOMENU), L"");
    } else if (paused) {
        add(cx - 170, 245, 340, 54, I_RESUME, T(S_RESUME), L"");
        add(cx - 170, 310, 340, 54, I_RESTART, T(S_RESTARTP), L"");
        add(cx - 170, 375, 340, 54, I_DIFFICULTY, T(S_DIFF), L"");
        add(cx - 170, 440, 340, 54, I_OPTIONS, T(S_OPTIONS), L"");
        add(cx - 170, 505, 340, 54, I_MENU, T(S_MAINMENU), L"");
    }
    if (sel >= nitems) sel = 0;
}

static void rect(float x, float y, float w, float h, float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x, y + h); glVertex2f(x + w, y + h); glVertex2f(x + w, y);
    glEnd();
}

static void label(int size, float x, float y, const wchar_t *s, float r, float g, float b) {
    glColor3f(0.05f, 0.08f, 0.03f);
    drawText(size, x + 2, y + 2, s);
    glColor3f(r, g, b);
    drawText(size, x, y, s);
}

/* если строка не помещается, берём шрифт поменьше */
static int fit(int size, const wchar_t *s, float maxw) {
    while (size > 0 && textW(size, s) > maxw) size--;
    return size;
}

static void center(int size, float y, const wchar_t *s, float r, float g, float b) {
    size = fit(size, s, UW - 40);
    label(size, UW / 2 - textW(size, s) / 2, y, s, r, g, b);
}

/* эллипс линиями */
static void oval(float x, float y, float rx, float ry) {
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 40; i++) glVertex2f(x + rx * cosf(i * PI / 20), y + ry * sinf(i * PI / 20));
    glEnd();
}

static void globe(float x, float y, float r, int hot) {
    glColor3f(hot ? 1.0f : 0.25f, hot ? 0.85f : 0.14f, hot ? 0.2f : 0.05f);
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i <= 40; i++) glVertex2f(x + (r + 6) * cosf(-i * PI / 20), y + (r + 6) * sinf(-i * PI / 20));
    glEnd();
    glColor3f(0.12f, 0.52f, 0.90f);
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i <= 40; i++) glVertex2f(x + r * cosf(-i * PI / 20), y + r * sinf(-i * PI / 20));
    glEnd();
    glColor3f(1, 1, 1);
    glLineWidth(2.5f);
    oval(x, y, r, r);
    oval(x, y, r * 0.45f, r);                       /* меридианы */
    glBegin(GL_LINES);                              /* экватор и параллели */
    glVertex2f(x, y - r); glVertex2f(x, y + r);
    glVertex2f(x - r, y); glVertex2f(x + r, y);
    for (int k = -1; k <= 1; k += 2) {
        glVertex2f(x - r * 0.84f, y + k * r * 0.54f); glVertex2f(x + r * 0.84f, y + k * r * 0.54f);
    }
    glEnd();
    glLineWidth(1);
}

/* деревянная табличка */
static void plank(float x, float y, float w, float h, int hot) {
    rect(x + 5, y + 6, w, h, 0, 0, 0, 0.35f);
    rect(x - 3, y - 3, w + 6, h + 6, hot ? 1.0f : 0.25f, hot ? 0.85f : 0.14f, hot ? 0.2f : 0.05f, 1);
    float k = hot ? 1.2f : 1.0f;
    rect(x, y, w, h, 0.55f * k, 0.34f * k, 0.15f * k, 1);
    rect(x, y, w, h * 0.18f, 0.72f * k, 0.50f * k, 0.25f * k, 1);
    rect(x, y + h * 0.62f, w, 2, 0.35f, 0.20f, 0.08f, 0.8f);
}

static void drawItem(int i) {
    Item *it = &items[i];
    int hot = i == sel;
    if (it->id == I_GLOBE) { globe(it->x + it->w / 2, it->y + it->h / 2, it->w / 2 - 6, hot); return; }
    if (it->id >= I_TAB && it->id < I_CFG && it->id - I_TAB == tab) hot = 1;
    if (it->id >= I_LANG && it->id < I_LANG + LANGS && it->id - I_LANG == lang) hot = 1;
    if (it->id >= I_DIFF_EASY && it->id <= I_DIFF_HARD && it->id - I_DIFF_EASY == difficulty) hot = 1;
    plank(it->x, it->y, it->w, it->h, hot);
    float ty = it->y + it->h / 2 + 9;
    int z;
    if (it->id >= I_DIFF_EASY && it->id <= I_DIFF_HARD) {
        z = fit(1, it->label, it->w - 24);
        label(z, it->x + 24, it->y + 35, it->label, 1, 0.96f, 0.75f);
        z = fit(0, it->value, it->w - 48);
        label(z, it->x + 24, it->y + 67, it->value, 0.95f, 0.91f, 0.73f);
    } else if (it->id >= I_KEY) {
        z = fit(0, it->value, it->w - 8);
        label(z, it->x + it->w / 2 - textW(z, it->value) / 2, it->y + it->h / 2 + 6,
              it->value, 1, 1, waiting == it->id - I_KEY ? 0.2f : 0.95f);
    } else if (it->id >= I_CFG) {
        wchar_t v[48];
        swprintf(v, 48, L"<  %ls  >", it->value);
        label(fit(1, it->label, it->w - 270), it->x + 20, ty, it->label, 1, 0.96f, 0.85f);
        z = fit(1, v, 230);
        label(z, it->x + it->w - 130 - textW(z, v) / 2, ty, v, 1, 0.9f, 0.3f);
    } else {
        z = fit(1, it->label, it->w - 16);
        label(z, it->x + it->w / 2 - textW(z, it->label) / 2, ty, it->label, 1, hot ? 1 : 0.96f, hot ? 0.6f : 0.85f);
    }
}

static void renderUI(int w, int h) {
    UW = 760.0f * w / h;
    buildUI();
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, UW, 760, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    float cx = UW / 2;
    wchar_t s[128];

    if (screen == SC_MENU) {
        rect(0, 0, UW, 760, 0, 0.08f, 0, 0.25f);
        plank(cx - 380, 100, 760, 170, 0);
        const wchar_t *t = T(S_TITLE);
        static const float rainbow[5][3] = {{0.3f,0.7f,1}, {0.3f,0.9f,1}, {0.5f,1,0.4f}, {1,0.9f,0.2f}, {1,0.45f,0.25f}};
        float x = cx - textW(2, t) / 2;
        for (int i = 0; t[i]; i++) {                  /* разноцветные прыгающие буквы */
            wchar_t ch[2] = {t[i], 0};
            const float *c = rainbow[i % 5];
            label(2, x, 190 + 6 * sinf(total * 3 + i * 0.7f), ch, c[0], c[1], c[2]);
            x += textW(2, ch);
        }
        center(fit(1, T(S_SUB), 720), 244, T(S_SUB), 1, 0.93f, 0.7f);
        swprintf(s, 128, T(S_BEST), best);
        center(1, 610, s, 1, 0.9f, 0.3f);
        center(0, 735, T(S_HINT), 1, 1, 1);
    } else if (screen == SC_DIFFICULTY) {
        rect(0, 0, UW, 760, 0.02f, 0.10f, 0.04f, 0.72f);
        rect(cx - 390, 105, 780, 585, 0.12f, 0.07f, 0.03f, 0.86f);
        center(1, 150, T(S_DIFF), 1, 0.86f, 0.25f);
    } else if (screen == SC_LANG) {
        rect(0, 0, UW, 760, 0.02f, 0.10f, 0.04f, 0.6f);
        rect(cx - 260, 40, 520, 640, 0.12f, 0.07f, 0.03f, 0.85f);
        globe(cx, 98, 34, 0);
        center(1, 165, T(S_LANGUAGE), 1, 0.85f, 0.25f);
    } else if (screen == SC_OPTIONS) {
        rect(0, 0, UW, 760, 0.02f, 0.10f, 0.04f, 0.6f);
        rect(cx - 430, 30, 860, 700, 0.12f, 0.07f, 0.03f, 0.75f);
        center(1, 78, T(S_SETTINGS), 1, 0.85f, 0.25f);
        if (tab == 3) {
            label(0, cx - 75, 192, T(S_PRIMARY), 0.8f, 1, 0.7f);
            label(0, cx + 135, 192, T(S_SECONDARY), 0.8f, 1, 0.7f);
            for (int a = 0; a < A_COUNT; a++) label(0, cx - 330, 226 + a * 38, T(S_A0 + a), 1, 0.96f, 0.85f);
            center(0, 642, T(waiting >= 0 ? S_WAITHINT : S_PICKHINT), 1, 0.9f, 0.4f);
            center(0, 724, T(S_PADHINT), 0.8f, 1, 0.7f);
        }
    } else {
        swprintf(s, 128, T(S_HUD), score, best);
        rect(12, 12, textW(1, s) + 30, 42, 0.2f, 0.11f, 0.04f, 0.75f);
        label(1, 27, 42, s, 1, 0.92f, 0.5f);
        swprintf(s, 128, L"%ls: %ls   %ls: %dx%d   %ls: %d/%d",
                 T(S_DIFF), T(S_EASY + difficulty), T(S_FIELD), boardN, boardN,
                 T(S_ROCKS), nrocks, rockLimit);
        label(fit(0, s, UW - 54), 27, 72, s, 0.94f, 0.91f, 0.72f);
        wchar_t effects[128] = L"";
        if (slowTimer > 0.0f) { swprintf(s, 128, L"%ls %.0fs  ", T(S_SLOW), slowTimer); wcscat(effects, s); }
        if (shieldTimer > 0.0f) { swprintf(s, 128, L"%ls %.0fs  ", T(S_SHIELD), shieldTimer); wcscat(effects, s); }
        if (magnetTimer > 0.0f) { swprintf(s, 128, L"%ls %.0fs  ", T(S_MAGNET), magnetTimer); wcscat(effects, s); }
        if (effects[0]) label(fit(0, effects, UW - 54), 27, 96, effects, 0.60f, 0.92f, 1.0f);
        if (!dead && !paused) {                       /* полоски-таймеры над головой */
            float left[3] = {slowTimer, shieldTimer, magnetTimer}, full[3] = {8, 12, 12};
            int type[3] = {BONUS_SLOW, BONUS_SHIELD, BONUS_MAGNET}, row = 0;
            for (int i = 0; i < 3; i++) if (left[i] > 0) {
                float y = headY - 24 - 22 * row++, x = headX - 46;
                const float *c = fxColor[type[i]];
                rect(x - 3, y - 3, 98, 16, 0.08f, 0.05f, 0.03f, 0.75f);
                rect(x, y, 92 * left[i] / full[i], 10, c[0], c[1], c[2], 1);
                swprintf(s, 128, L"%d", (int)ceilf(left[i]));
                label(0, x + 102, y + 11, s, c[0], c[1], c[2]);
            }
        }
        if (eatT < 1.0f && !dead) center(1, 125 - eatT * 30, eatText, 1, 0.95f, 0.2f);
        if (dead) {
            float a = deadT * 2 < 1 ? deadT * 2 : 1;
            if (won) rect(0, 0, UW, 760, 0.9f, 0.65f, 0, 0.45f * a);
            else {
                rect(0, 0, UW, 760, 0.65f, 0, 0, 0.45f * a);
                for (int i = 0; i < 14; i++)   /* красная кайма */
                    { rect(0, i * 8.0f, UW, 8, 0.3f, 0, 0, 0.6f * (1 - i / 14.0f));
                      rect(0, 752 - i * 8.0f, UW, 8, 0.3f, 0, 0, 0.6f * (1 - i / 14.0f)); }
            }
            rect(cx - 320, 190, 640, 420, 0.16f, 0.01f, 0.01f, 0.85f);
            rect(cx - 320, 190, 640, 8, 1, 0.2f, 0.1f, 1);
            rect(cx - 320, 602, 640, 8, 1, 0.2f, 0.1f, 1);
            float pulse = 0.15f + 0.15f * sinf(total * 6);
            center(2, 290, won ? T(S_WIN) : overTitle, 1, won ? 0.85f : pulse, 0.1f);
            center(1, 355, won ? T(S_WINTEXT) : overText, 1, 0.82f, 0.75f);
            swprintf(s, 128, T(S_EATEN), score);
            center(1, 420, s, 1, 1, 1);
            if (newRecord) center(1, 468, T(S_NEWREC), 1, 0.85f, 0.1f);
            else { swprintf(s, 128, T(S_SHORT), best - score); center(0, 465, s, 1, 0.6f, 0.5f); }
        } else if (paused) {
            rect(0, 0, UW, 760, 0, 0.05f, 0.1f, 0.5f);
            center(2, 215, T(S_PAUSED), 0.6f, 0.9f, 1);
        }
    }
    for (int i = 0; i < nitems; i++) drawItem(i);
    if (cfg[C_SHOWFPS]) { swprintf(s, 128, L"FPS: %d", (int)(fps + 0.5f)); label(0, UW - 110, 750, s, 0.8f, 1, 0.5f); }
    glDisable(GL_BLEND);
}

