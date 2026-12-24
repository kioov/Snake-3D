typedef struct { int x, z; } P;
enum { SC_MENU, SC_PLAY, SC_OPTIONS, SC_LANG, SC_DIFFICULTY };
enum { SFX_EAT, SFX_OVER, SFX_MOVE, SFX_CLICK, SFX_HISS, SFX_CRUNCH };
/* настройки */
enum { C_FULL, C_RES, C_VSYNC, C_FPS, C_SHOWFPS, C_MSAA, C_GRASS, C_FLOWERS, C_SCENE, C_SHADOW,
       C_LIFE, C_FOG, C_SKIN, C_MASTER, C_MUSIC, C_SFX, C_AMB, C_SHIELDWALL, C_COUNT };
static int cfg[C_COUNT] = {1, 1, 1, 1, 0, 1, 2, 1, 1, 1, 1, 1, 0, 8, 7, 8, 6, 0};
static const int cfgMax[C_COUNT] = {1, 3, 1, 3, 1, 1, 3, 1, 1, 1, 1, 1, 3, 10, 10, 10, 10, 1};
/* действия и клавиши (по две на действие) */
enum { A_UP, A_DOWN, A_LEFT, A_RIGHT, A_CAML, A_CAMR, A_ZIN, A_ZOUT, A_PAUSE, A_MUTE, A_RESTART, A_COUNT };
static const int defKeys[A_COUNT][2] = {{'W', VK_UP}, {'S', VK_DOWN}, {'A', VK_LEFT}, {'D', VK_RIGHT},
    {'Q', 0}, {'E', 0}, {VK_OEM_PLUS, VK_ADD}, {VK_OEM_MINUS, VK_SUBTRACT}, {'P', 0}, {'M', 0}, {VK_SPACE, VK_RETURN}};
static int keys[A_COUNT][2];

static P body[MAXLEN], prevBody[MAXLEN], apple, rocks[64], turns[2], dir;
enum { BONUS_NONE, BONUS_GOLD, BONUS_SLOW, BONUS_SHIELD, BONUS_MAGNET, BONUS_ROTTEN };
static P bonus;
static int bonusType;
static int bonusFx;                 /* какой эффект вспыхнул последним */
static float bonusFxT = 99, headX, headY;
static int casting;                 /* идёт построение теней */
static void drawEffects(float hx, float hz);
static int holding;                 /* змея ждёт у забора под щитом */
static P smashAt;                   /* где разбит камень */
static float smashT = 99;
extern const float fxColor[6][3];
static int len, nrocks, nturns, score, best, dead, paused, won, steps, muted, newRecord;
static int difficulty = 1, boardN = 17, rockLimit = 18, rockInterval = 5, startRocks = 4;
static float slowTimer, shieldTimer, magnetTimer, magnetTick, bonusTimer;
static int screen = SC_MENU, backTo = SC_MENU, tab, sel, waiting = -1, running = 1, applyVideo, rebuild;
static float moveT, stepTime = 0.19f, camYaw = 0, camPitch = 0.64f, camDist = 1.14f, total = 0, deadT, eatT = 9, fps;
static float swallowT = -1.0f, mouthT = -1.0f;
static int camDragging, camLastX, camLastY;
static const wchar_t *eatText = L"", *overTitle = L"", *overText = L"";
static GLuint sphere, grass, snakeTexture;

static void sfx(int id);
static void rumble(float power, float sec);
static void languageChanged(void);
static void saveConfig(void);
static const wchar_t *keyName(int vk);
static void drawText(int size, float x, float y, const wchar_t *s);
static float textW(int size, const wchar_t *s);

