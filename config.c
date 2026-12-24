/* ================= настройки на диске ================= */
static void configPath(wchar_t *path) {
    const wchar_t *base = _wgetenv(L"APPDATA");
    swprintf(path, MAX_PATH, L"%ls\\Snake3D", base ? base : L".");
    CreateDirectoryW(path, NULL);
    wcscat(path, L"\\settings.txt");
}

static void saveConfig(void) {
    wchar_t path[MAX_PATH];
    configPath(path);
    FILE *f = _wfopen(path, L"w");
    if (!f) return;
    fprintf(f, "%d\n", best);
    for (int i = 0; i < C_AMB; i++) fprintf(f, "%d ", cfg[i]);
    fprintf(f, "\n");
    for (int i = 0; i < A_COUNT; i++) fprintf(f, "%d %d ", keys[i][0], keys[i][1]);
    fprintf(f, "\n%d\n%d\n%d\n%d\n", lang, difficulty, cfg[C_AMB], cfg[C_SHIELDWALL]);
    fclose(f);
}

static void loadConfig(void) {
    wchar_t path[MAX_PATH];
    memcpy(keys, defKeys, sizeof(keys));
    configPath(path);
    FILE *f = _wfopen(path, L"r");
    if (!f) return;
    int v, k;
    if (fscanf(f, "%d", &best) != 1) best = 0;
    for (int i = 0; i < C_AMB; i++)
        if (fscanf(f, "%d", &v) == 1 && v >= 0 && v <= cfgMax[i]) cfg[i] = v;
    for (int i = 0; i < A_COUNT * 2; i++)
        if (fscanf(f, "%d", &k) == 1 && k >= 0 && k < 256) keys[i / 2][i % 2] = k;
    if (fscanf(f, "%d", &v) == 1 && v >= 0 && v < LANGS) lang = v;
    if (fscanf(f, "%d", &v) == 1 && v >= 0 && v <= 2) difficulty = v;
    if (fscanf(f, "%d", &v) == 1 && v >= 0 && v <= 10) cfg[C_AMB] = v;
    if (fscanf(f, "%d", &v) == 1 && v >= 0 && v <= 1) cfg[C_SHIELDWALL] = v;
    fclose(f);
    applyDifficulty();
}

static const wchar_t *keyName(int vk) {
    static wchar_t b[40];
    switch (vk) {
    case 0: return L"---";
    case VK_UP: return T(S_KUP);
    case VK_DOWN: return T(S_KDOWN);
    case VK_LEFT: return T(S_KLEFT);
    case VK_RIGHT: return T(S_KRIGHT);
    case VK_SPACE: return T(S_KSPACE);
    case VK_RETURN: return L"Enter";
    case VK_OEM_PLUS: return L"+";
    case VK_OEM_MINUS: return L"-";
    case VK_ADD: return L"Num +";
    case VK_SUBTRACT: return L"Num -";
    }
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) { b[0] = vk; b[1] = 0; return b; }
    LONG sc = MapVirtualKeyW(vk, 0) << 16;
    if (vk >= VK_PRIOR && vk <= VK_DELETE) sc |= 1 << 24;
    if (!GetKeyNameTextW(sc, b, 40)) swprintf(b, 40, L"#%d", vk);
    return b;
}

