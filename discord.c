/* ================= статус в Discord (Rich Presence) =================
   Игра пишет в локальный канал, который открывает сам Discord на этом компьютере.
   Всё идёт в отдельном потоке: если Discord закрыт, игра этого не замечает. */
#define DISCORD_APP_ID "1585628361026441268"

static CRITICAL_SECTION discordLock;
static char discordActivity[1024];          /* то, что должно быть в профиле сейчас */
static long long discordStart;

static void utf8json(const wchar_t *in, char *out, int size) {
    char tmp[256];
    if (!WideCharToMultiByte(CP_UTF8, 0, in, -1, tmp, sizeof(tmp), NULL, NULL)) tmp[0] = 0;
    int n = 0;
    for (char *p = tmp; *p && n < size - 3; p++) {
        if (*p == '"' || *p == '\\') out[n++] = '\\';
        out[n++] = *p;
    }
    out[n] = 0;
}

/* фразы для профиля: en, ru, fr, sah, es, ko */
enum { D_MENU, D_HUNT, D_BIG, D_KING, D_SHIELD, D_MAGNET, D_SLOW, D_PAUSE, D_DEAD, D_WIN, D_RECORD,
       D_EASY, D_MEDIUM, D_HARD };
static const wchar_t *const DTEXT[][LANGS] = {
    {L"🌿 Relaxing on the meadow", L"🌿 Отдыхает на лугу", L"🌿 Se repose dans le pré", L"🌿 Ходуһаҕа сынньанар", L"🌿 Descansando en el prado", L"🌿 풀밭에서 쉬는 중"},
    {L"🐍 Hunting for apples", L"🐍 Охотится за яблоками", L"🐍 Chasse les pommes", L"🐍 Дьаабылыка бултуур", L"🐍 Cazando manzanas", L"🐍 사과 사냥 중"},
    {L"🐍 Growing big and long", L"🐍 Уже здоровенная змея", L"🐍 Devient un grand serpent", L"🐍 Улахан моҕой буолла", L"🐍 Ya es una gran serpiente", L"🐍 쑥쑥 자라는 중"},
    {L"👑 King of the meadow", L"👑 Хозяин всего луга", L"👑 Roi du pré", L"👑 Ходуһа тойоно", L"👑 Rey del prado", L"👑 풀밭의 왕"},
    {L"🛡️ Unstoppable with a shield", L"🛡️ Несётся под щитом", L"🛡️ Fonce avec un bouclier", L"🛡️ Калканнаах сүүрэр", L"🛡️ Imparable con escudo", L"🛡️ 방패로 돌진 중"},
    {L"🧲 Pulling apples with a magnet", L"🧲 Притягивает яблоки магнитом", L"🧲 Attire les pommes", L"🧲 Дьаабылыканы тардар", L"🧲 Atrae manzanas con imán", L"🧲 자석으로 사과 끌기"},
    {L"❄️ Crawling in slow motion", L"❄️ Ползёт как в замедленном кино", L"❄️ Rampe au ralenti", L"❄️ Бытааннык сыылар", L"❄️ A cámara lenta", L"❄️ 느릿느릿 기어가는 중"},
    {L"⏸️ Taking a break", L"⏸️ Переводит дух", L"⏸️ Fait une pause", L"⏸️ Тыын ылар", L"⏸️ Tomando un descanso", L"⏸️ 잠깐 쉬는 중"},
    {L"💥 Oops, crashed!", L"💥 Ой, врезался!", L"💥 Aïe, un crash !", L"💥 Ок, охсулунна!", L"💥 ¡Ay, se estrelló!", L"💥 앗, 충돌!"},
    {L"🎉 Conquered the whole meadow!", L"🎉 Покорил весь луг!", L"🎉 A conquis tout le pré !", L"🎉 Ходуһаны барытын кыайда!", L"🎉 ¡Conquistó el prado!", L"🎉 풀밭 정복!"},
    {L"🔥 Setting a new record!", L"🔥 Ставит новый рекорд!", L"🔥 En route pour un record !", L"🔥 Саҥа рекорду олохтуур!", L"🔥 ¡Batiendo su récord!", L"🔥 신기록 도전 중!"},
    {L"🟢 Easy", L"🟢 Легко", L"🟢 Facile", L"🟢 Чэпчэки", L"🟢 Fácil", L"🟢 쉬움"},
    {L"🟡 Normal", L"🟡 Нормально", L"🟡 Normal", L"🟡 Орто", L"🟡 Normal", L"🟡 보통"},
    {L"🔴 Hard", L"🔴 Сложно", L"🔴 Difficile", L"🔴 Ыарахан", L"🔴 Difícil", L"🔴 어려움"}};

/* вызывается из главного цикла: описывает, что происходит в игре */
static void discordTick(float dt) {
    static float wait;
    static int wasAlive;
    if ((wait -= dt) > 0) return;
    wait = 1.0f;

    int inGame = screen == SC_PLAY || (screen == SC_OPTIONS && backTo == SC_PLAY);
    int alive = inGame && !dead;
    if (alive && !wasAlive) discordStart = (long long)time(NULL);   /* таймер считает текущий заход */
    wasAlive = alive;

    int id = D_MENU;
    if (inGame) {
        if (dead) id = won ? D_WIN : D_DEAD;
        else if (paused || screen != SC_PLAY) id = D_PAUSE;
        else if (shieldTimer > 0) id = D_SHIELD;
        else if (magnetTimer > 0) id = D_MAGNET;
        else if (slowTimer > 0) id = D_SLOW;
        else if (newRecord) id = D_RECORD;
        else id = len >= 25 ? D_KING : len >= 12 ? D_BIG : D_HUNT;
    }

    wchar_t state[128];
    if (inGame) swprintf(state, 128, L"🍎 %d  •  🏆 %d  •  %ls", score, best, DTEXT[D_EASY + difficulty][lang]);
    else swprintf(state, 128, L"🏆 %d  •  %ls", best, DTEXT[D_EASY + difficulty][lang]);

    char d[300], s[300], title[100];
    utf8json(DTEXT[id][lang], d, sizeof(d));
    utf8json(state, s, sizeof(s));
    utf8json(T(S_TITLE), title, sizeof(title));
    EnterCriticalSection(&discordLock);
    snprintf(discordActivity, sizeof(discordActivity),
        "{\"details\":\"%s\",\"state\":\"%s\",\"timestamps\":{\"start\":%lld},"
        "\"assets\":{\"large_image\":\"icon\",\"large_text\":\"%s  %dx%d\"}}",
        d, s, discordStart, title, boardN, boardN);
    LeaveCriticalSection(&discordLock);
}

static int discordSend(HANDLE pipe, int op, const char *json) {
    char buf[1400];
    int len = (int)strlen(json);
    if (len > (int)sizeof(buf) - 8) return 0;
    memcpy(buf, &op, 4);
    memcpy(buf + 4, &len, 4);
    memcpy(buf + 8, json, len);
    DWORD done;
    return WriteFile(pipe, buf, len + 8, &done, NULL) && done == (DWORD)(len + 8);
}

/* вычитывает ответы; 0 - соединение закрыто */
static int discordDrain(HANDLE pipe) {
    char buf[512];
    DWORD avail, got;
    for (;;) {
        if (!PeekNamedPipe(pipe, NULL, 0, NULL, &avail, NULL)) return 0;
        if (!avail) return 1;
        if (!ReadFile(pipe, buf, avail < sizeof(buf) ? avail : sizeof(buf), &got, NULL)) return 0;
    }
}

static DWORD WINAPI discordThread(LPVOID arg) {
    (void)arg;
    HANDLE pipe = INVALID_HANDLE_VALUE;
    char last[1024] = "", now[1024], msg[1300];
    int nonce = 0;
    for (;;) {
        if (pipe == INVALID_HANDLE_VALUE) {
            for (int i = 0; i < 10 && pipe == INVALID_HANDLE_VALUE; i++) {
                wchar_t name[64];
                swprintf(name, 64, L"\\\\.\\pipe\\discord-ipc-%d", i);
                pipe = CreateFileW(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
            }
            if (pipe == INVALID_HANDLE_VALUE) { Sleep(15000); continue; }   /* Discord не запущен */
            last[0] = 0;
            if (!discordSend(pipe, 0, "{\"v\":1,\"client_id\":\"" DISCORD_APP_ID "\"}")) goto broken;
            Sleep(2000);                                                    /* ждём приветствие */
        }
        if (!discordDrain(pipe)) goto broken;
        EnterCriticalSection(&discordLock);
        strcpy(now, discordActivity);
        LeaveCriticalSection(&discordLock);
        if (now[0] && strcmp(now, last)) {
            snprintf(msg, sizeof(msg),
                "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":%s},\"nonce\":\"%d\"}",
                GetCurrentProcessId(), now, ++nonce);
            if (!discordSend(pipe, 1, msg)) goto broken;
            strcpy(last, now);
        }
        Sleep(4500);                                /* Discord ограничивает частоту обновлений */
        continue;
    broken:
        CloseHandle(pipe);
        pipe = INVALID_HANDLE_VALUE;
        Sleep(15000);
    }
}

static void discordInit(void) {
    discordStart = (long long)time(NULL);
    InitializeCriticalSection(&discordLock);
    CreateThread(NULL, 0, discordThread, NULL, 0, NULL);
}

