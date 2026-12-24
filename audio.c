/* ================= звук: мелодии, эффекты и природа ================= */
#define RATE 44100
#define BUFS 4
#define BUFLEN 1024
#define TRACKS 4                        /* меню, лёгкий, средний, сложный */
#define VOICES 12
typedef struct { short *data; int len; } Sound;
typedef struct { unsigned char note; float beats; } Note;   /* MIDI-нота, 0 = пауза */

static Sound tracks[TRACKS], sounds[6], birds[4], bee;
static struct { const Sound *s; int pos, nature; float gain; } voices[VOICES];
static CRITICAL_SECTION lock;

static Sound makeSound(float sec) {
    Sound s;
    s.len = (int)(sec * RATE);
    s.data = calloc(s.len, sizeof(short));
    return s;
}

static void mix(Sound *s, int i, float v) {
    int x = s->data[i] + (int)(v * 32767);
    s->data[i] = x > 32767 ? 32767 : x < -32768 ? -32768 : x;
}

/* нота со скольжением частоты от f0 к f1 */
static void tone(Sound *s, float start, float dur, float f0, float f1, float vol, int soft) {
    int a = (int)(start * RATE), n = (int)(dur * RATE);
    float ph = 0;
    for (int i = 0; i < n && a + i < s->len; i++) {
        float k = (float)i / n;
        ph += (f0 + (f1 - f0) * k) / RATE;
        float w = soft ? sinf(2 * PI * ph) : (sinf(2 * PI * ph) > 0 ? 0.5f : -0.5f);
        float env = (i < 300 ? i / 300.0f : 1.0f) * (1 - k);
        mix(s, a + i, w * env * vol);
    }
}

/* мелодический инструмент: основной тон и обертоны */
static void pluck(Sound *s, float start, float dur, int midi, float vol) {
    float f = 440.0f * powf(2.0f, (midi - 69) / 12.0f);
    int a = (int)(start * RATE), n = (int)(dur * RATE);
    for (int i = 0; i < n && a + i < s->len; i++) {
        float t = (float)i / RATE, p = 2 * PI * f * t;
        float env = (i < 400 ? i / 400.0f : 1.0f) * (1.0f - 0.75f * i / n) * (n - i < 900 ? (n - i) / 900.0f : 1.0f);
        mix(s, a + i, (sinf(p) + 0.3f * sinf(2 * p) + 0.12f * sinf(3 * p)) * env * vol);
    }
}

static Sound song(const Note *mel, int nm, const Note *bass, int nb, float beat) {
    float total = 0;
    for (int i = 0; i < nm; i++) total += mel[i].beats;
    Sound s = makeSound(total * beat);
    float t = 0;
    for (int i = 0; i < nm; i++) {
        if (mel[i].note) pluck(&s, t * beat, mel[i].beats * beat, mel[i].note, 0.11f);
        t += mel[i].beats;
    }
    t = 0;
    for (int i = 0; t < total; i++) {                       /* бас идёт по кругу */
        const Note *b = &bass[i % nb];
        if (b->note) pluck(&s, t * beat, b->beats * beat, b->note, 0.09f);
        t += b->beats;
    }
    return s;
}

#define LEN(a) ((int)(sizeof(a) / sizeof(a[0])))

static void buildSongs(void) {
    /* Григ, «Утро» */
    static const Note m0[] = {{71,.5f},{68,.5f},{66,.5f},{64,.5f},{66,.5f},{68,.5f},{71,.5f},{68,.5f},{66,.5f},{64,.5f},
        {66,.25f},{68,.25f},{66,.25f},{68,.25f},{71,.5f},{68,.5f},{71,.5f},{73,.5f},{68,.5f},{73,.5f},{71,.5f},{68,.5f},{66,.5f},{64,1.5f},{0,1}};
    static const Note b0[] = {{40,3},{47,3},{45,3},{47,3}};
    /* Бетховен, «Ода к радости» */
    static const Note m1[] = {{64,1},{64,1},{65,1},{67,1},{67,1},{65,1},{64,1},{62,1},{60,1},{60,1},{62,1},{64,1},{64,1.5f},{62,.5f},{62,2},
        {64,1},{64,1},{65,1},{67,1},{67,1},{65,1},{64,1},{62,1},{60,1},{60,1},{62,1},{64,1},{62,1.5f},{60,.5f},{60,2}};
    static const Note b1[] = {{48,2},{55,2},{48,2},{55,2},{48,2},{55,2},{43,2},{55,2}};
    /* русская народная «Коробейники» */
    static const Note m2[] = {{76,1},{71,.5f},{72,.5f},{74,1},{72,.5f},{71,.5f},{69,1},{69,.5f},{72,.5f},{76,1},{74,.5f},{72,.5f},
        {71,1.5f},{72,.5f},{74,1},{76,1},{72,1},{69,1},{69,1},{0,1},
        {0,.5f},{74,1},{77,.5f},{81,1},{79,.5f},{77,.5f},{76,1.5f},{72,.5f},{76,1},{74,.5f},{72,.5f},
        {71,1},{71,.5f},{72,.5f},{74,1},{76,1},{72,1},{69,1},{69,1},{0,1}};
    static const Note b2[] = {{45,.5f},{57,.5f},{45,.5f},{57,.5f},{44,.5f},{56,.5f},{44,.5f},{56,.5f},
        {45,.5f},{57,.5f},{45,.5f},{57,.5f},{40,.5f},{52,.5f},{40,.5f},{52,.5f}};
    /* Григ, «В пещере горного короля» */
    static const Note m3[] = {{59,.5f},{61,.5f},{62,.5f},{64,.5f},{66,.5f},{62,.5f},{66,1},{65,.5f},{61,.5f},{65,1},{64,.5f},{60,.5f},{64,1},
        {59,.5f},{61,.5f},{62,.5f},{64,.5f},{66,.5f},{62,.5f},{66,.5f},{71,.5f},{69,.5f},{66,.5f},{62,.5f},{66,.5f},{69,2},
        {71,.5f},{73,.5f},{74,.5f},{76,.5f},{78,.5f},{74,.5f},{78,1},{77,.5f},{73,.5f},{77,1},{76,.5f},{72,.5f},{76,1},
        {71,.5f},{73,.5f},{74,.5f},{76,.5f},{78,.5f},{74,.5f},{78,.5f},{83,.5f},{81,.5f},{78,.5f},{74,.5f},{78,.5f},{81,2}};
    static const Note b3[] = {{47,1},{54,1},{47,1},{54,1}};
    tracks[0] = song(m0, LEN(m0), b0, LEN(b0), 0.46f);
    tracks[1] = song(m1, LEN(m1), b1, LEN(b1), 0.42f);
    tracks[2] = song(m2, LEN(m2), b2, LEN(b2), 0.39f);
    tracks[3] = song(m3, LEN(m3), b3, LEN(b3), 0.30f);
}

static float white(void) {
    static unsigned x = 2463534242u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return (x & 65535) / 32768.0f - 1.0f;
}

static void buildSounds(void) {
    buildSongs();
    sounds[SFX_EAT] = makeSound(0.25f);
    tone(&sounds[SFX_EAT], 0.00f, 0.09f, 500, 900, 0.30f, 0);
    tone(&sounds[SFX_EAT], 0.08f, 0.16f, 900, 1500, 0.35f, 1);
    sounds[SFX_OVER] = makeSound(1.3f);
    tone(&sounds[SFX_OVER], 0.00f, 0.3f, 392, 370, 0.3f, 0);
    tone(&sounds[SFX_OVER], 0.30f, 0.3f, 311, 290, 0.3f, 0);
    tone(&sounds[SFX_OVER], 0.60f, 0.7f, 233, 90, 0.4f, 0);
    sounds[SFX_MOVE] = makeSound(0.05f);
    tone(&sounds[SFX_MOVE], 0, 0.05f, 650, 700, 0.15f, 1);
    sounds[SFX_CLICK] = makeSound(0.1f);
    tone(&sounds[SFX_CLICK], 0, 0.1f, 500, 1000, 0.25f, 1);

    Sound *cr = &sounds[SFX_CRUNCH];                        /* хруст камня */
    *cr = makeSound(0.35f);
    float low = 0;
    for (int i = 0; i < cr->len; i++) {
        float k = (float)i / cr->len;
        low += (white() - low) * 0.25f;
        mix(cr, i, low * (1 - k) * (1 - k) * 0.8f);
    }

    Sound *h = &sounds[SFX_HISS];                           /* шипение: высокий шум */
    *h = makeSound(0.8f);
    float prev = 0;
    for (int i = 0; i < h->len; i++) {
        float n = white(), k = (float)i / h->len;
        float env = sinf(PI * k) * (0.8f + 0.2f * sinf(2 * PI * 28 * i / RATE));
        mix(h, i, (n - prev) * 0.13f * env);
        prev = n;
    }
    for (int b = 0; b < 4; b++) {                           /* четыре разные птички */
        birds[b] = makeSound(0.9f);
        int calls = 2 + b % 3;
        for (int c = 0; c < calls; c++) {
            float f = 2300 + 350 * b + 150 * (c % 2);
            tone(&birds[b], c * 0.19f, 0.07f, f, f * 1.35f, 0.10f, 1);
            tone(&birds[b], c * 0.19f + 0.07f, 0.08f, f * 1.35f, f * (b % 2 ? 0.8f : 1.1f), 0.08f, 1);
        }
    }
    bee = makeSound(2.6f);                                  /* пролетающая пчела */
    float ph = 0;
    for (int i = 0; i < bee.len; i++) {
        float t = (float)i / RATE, k = (float)i / bee.len;
        ph += (210 + 25 * sinf(2 * PI * 3.3f * t) - 30 * k) / RATE;
        float saw = 2 * (ph - floorf(ph)) - 1;
        float env = sinf(PI * k); env *= env;
        mix(&bee, i, saw * env * (0.8f + 0.2f * sinf(2 * PI * 31 * t)) * 0.09f);
    }
}

static void startVoice(const Sound *s, float gain, int nature) {
    for (int i = 0; i < VOICES; i++)
        if (!voices[i].s) {
            voices[i].s = s; voices[i].pos = 0; voices[i].gain = gain; voices[i].nature = nature;
            return;
        }
}

static void sfx(int id) {
    EnterCriticalSection(&lock);
    startVoice(&sounds[id], 1.0f, 0);
    LeaveCriticalSection(&lock);
}

static DWORD WINAPI audioThread(LPVOID arg) {
    (void)arg;
    HANDLE ev = CreateEvent(NULL, FALSE, FALSE, NULL);
    WAVEFORMATEX f = {WAVE_FORMAT_PCM, 1, RATE, RATE * 2, 2, 16, 0};
    HWAVEOUT out;
    if (waveOutOpen(&out, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT)) return 0;
    static short buf[BUFS][BUFLEN];
    static WAVEHDR h[BUFS];
    for (int i = 0; i < BUFS; i++) {
        h[i].lpData = (LPSTR)buf[i];
        h[i].dwBufferLength = sizeof(buf[i]);
        waveOutPrepareHeader(out, &h[i], sizeof(WAVEHDR));
        h[i].dwFlags |= WHDR_DONE;
    }
    int track = 0, mpos = 0;
    int nextBird = RATE, nextBee = 6 * RATE, nextHiss = 4 * RATE;
    float wind = 0, wind2 = 0, gustT = 0;
    for (;;) {
        for (int b = 0; b < BUFS; b++) {
            if (!(h[b].dwFlags & WHDR_DONE)) continue;
            EnterCriticalSection(&lock);
            float master = muted ? 0 : cfg[C_MASTER] / 10.0f;
            float mv = cfg[C_MUSIC] / 10.0f * master, sv = cfg[C_SFX] / 10.0f * master;
            float av = cfg[C_AMB] / 10.0f * master;
            int inGame = screen == SC_PLAY || (screen == SC_OPTIONS && backTo == SC_PLAY);
            int want = inGame ? 1 + difficulty : 0;
            if (want != track) { track = want; mpos = 0; }
            int quiet = screen == SC_PLAY && (dead || paused);

            if ((nextBird -= BUFLEN) <= 0) {
                startVoice(&birds[(int)((white() + 1) * 1.99f)], 0.5f + 0.4f * (white() + 1), 1);
                nextBird = (int)((2.5f + 2.0f * (white() + 1)) * RATE);
            }
            if ((nextBee -= BUFLEN) <= 0) {
                startVoice(&bee, 0.8f, 1);
                nextBee = (int)((9 + 6 * (white() + 1)) * RATE);
            }
            if (screen == SC_PLAY && !quiet && (nextHiss -= BUFLEN) <= 0) {
                startVoice(&sounds[SFX_HISS], 0.7f, 0);
                nextHiss = (int)((6 + 3 * (white() + 1)) * RATE);
            }
            gustT += (float)BUFLEN / RATE;
            float gust = 0.6f + 0.25f * sinf(gustT * 0.47f) + 0.15f * sinf(gustT * 1.13f);

            for (int i = 0; i < BUFLEN; i++) {
                float v = 0;
                if (!quiet) { v = tracks[track].data[mpos] * mv; mpos = (mpos + 1) % tracks[track].len; }
                wind += (white() - wind) * 0.035f;              /* ветер: приглушённый шум */
                wind2 += (wind - wind2) * 0.06f;
                v += wind2 * gust * 4200.0f * av;
                for (int k = 0; k < VOICES; k++) if (voices[k].s) {
                    v += voices[k].s->data[voices[k].pos++] * voices[k].gain * (voices[k].nature ? av : sv);
                    if (voices[k].pos >= voices[k].s->len) voices[k].s = NULL;
                }
                buf[b][i] = v > 32767 ? 32767 : v < -32768 ? -32768 : (short)v;
            }
            LeaveCriticalSection(&lock);
            waveOutWrite(out, &h[b], sizeof(WAVEHDR));
        }
        WaitForSingleObject(ev, 50);
    }
}

