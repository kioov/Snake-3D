/* ================= логика ================= */
static int same(P a, P b) { return a.x == b.x && a.z == b.z; }
static const int diffBoard[3] = {21, 17, 13};
static const int diffStartRocks[3] = {2, 4, 8};
static const int diffRockLimit[3] = {8, 18, 30};
static const int diffRockEvery[3] = {6, 5, 3};
static const float diffSpeed[3] = {0.24f, 0.19f, 0.15f};

static void applyDifficulty(void) {
    if (difficulty < 0 || difficulty > 2) difficulty = 1;
    boardN = diffBoard[difficulty];
    startRocks = diffStartRocks[difficulty];
    rockLimit = diffRockLimit[difficulty];
    rockInterval = diffRockEvery[difficulty];
}

static int inside(P p) { return p.x >= 0 && p.z >= 0 && p.x < boardN && p.z < boardN; }

static int occupied(P p) {
    for (int i = 0; i < len; i++) if (same(body[i], p)) return 1;
    for (int i = 0; i < nrocks; i++) if (same(rocks[i], p)) return 1;
    if (bonusType != BONUS_NONE && same(bonus, p)) return 1;
    return 0;
}

static int randomFree(P *out) {
    P cells[MAXLEN];
    int n = 0;
    for (int x = 0; x < boardN; x++) for (int z = 0; z < boardN; z++) {
        P p = {x, z};
        if (!occupied(p)) cells[n++] = p;
    }
    if (!n) return 0;
    *out = cells[rand() % n];
    return 1;
}

static int spawnRock(void) {
    if (nrocks >= rockLimit || nrocks >= 64) return 0;
    for (int t = 0; t < 80; t++) {
        P r;
        if (randomFree(&r) && abs(r.x - body[0].x) + abs(r.z - body[0].z) > 3) {
            rocks[nrocks++] = r;
            return 1;
        }
    }
    return 0;
}

static void spawnBonus(void) {
    if (bonusType != BONUS_NONE || screen != SC_PLAY || dead || won) return;
    if (rand() % 100 >= 34) return;
    for (int t = 0; t < 60; t++) {
        P p;
        if (!randomFree(&p) || same(p, apple)) continue;
        bonus = p;
        bonusType = 1 + rand() % 5;
        bonusTimer = 13.0f;
        return;
    }
}

static void reset(void) {
    applyDifficulty();
    steps = 0; len = 4; nrocks = 0; nturns = 0; score = 0;
    dead = won = paused = newRecord = 0;
    moveT = 0; stepTime = diffSpeed[difficulty]; eatT = 9; deadT = 0;
    swallowT = -1.0f; mouthT = -1.0f;
    slowTimer = shieldTimer = magnetTimer = magnetTick = 0.0f;
    bonusTimer = 0.0f; bonusType = BONUS_NONE; bonusFx = BONUS_NONE; bonusFxT = 99;
    holding = 0; smashT = 99;
    dir.x = 1; dir.z = 0;
    for (int i = 0; i < len; i++) {
        body[i].x = boardN / 2 - i; body[i].z = boardN / 2;
        prevBody[i] = body[i];
    }
    for (int i = 0; i < startRocks; i++) if (!spawnRock()) break;
    randomFree(&apple);
}

static void turn(int x, int z) {
    P last = nturns ? turns[nturns - 1] : dir;
    if (dead || paused || nturns == 2) return;
    if ((x == last.x && z == last.z) || (x == -last.x && z == -last.z)) return;
    turns[nturns].x = x; turns[nturns].z = z; nturns++;
}

/* cause: 0 забор, 1 свой хвост, 2 камень */
static void die(int cause) {
    dead = 1; moveT = 1; deadT = 0;
    if (screen != SC_PLAY) return;
    overTitle = T(S_O0 + rand() % 4);
    overText = T(S_D0 + cause * 4 + rand() % 4);
    if (score > best) { best = score; newRecord = 1; saveConfig(); }
    rumble(0.9f, 0.5f);
    sfx(SFX_OVER);
}

static void shieldBump(int text) {
    bonusFx = BONUS_SHIELD; bonusFxT = 0.0f;
    eatText = T(text); eatT = 0.0f;
    rumble(0.6f, 0.2f);
    sfx(SFX_CLICK);
}

/* сколько свободных клеток впереди в эту сторону */
static int roomAhead(P d) {
    int n = 0;
    P p = {body[0].x + d.x, body[0].z + d.z};
    if (!inside(p)) return -1;
    while (inside(p) && !occupied(p)) { n++; p.x += d.x; p.z += d.z; }
    return n;
}

static void step(void) {
    if (nturns) { dir = turns[0]; turns[0] = turns[1]; nturns--; }
    P head = {body[0].x + dir.x, body[0].z + dir.z};
    int shielded = screen == SC_PLAY && shieldTimer > 0.0f;

    /* ЩИТ И ЗАБОР: либо сам сворачивает вдоль забора, либо ждёт команды игрока */
    if (!inside(head) && shielded) {
        if (cfg[C_SHIELDWALL] == 1) {                 /* стоим у забора, пока щит держится */
            if (!holding) {
                shieldTimer = fmaxf(shieldTimer, 2.5f);   /* минимум времени на реакцию */
                shieldBump(S_SHIELD);
            }
            holding = 1;
            for (int i = 0; i < len; i++) prevBody[i] = body[i];
            return;
        }
        P a = {-dir.z, dir.x}, b = {dir.z, -dir.x};
        P pick = roomAhead(a) >= roomAhead(b) ? a : b;    /* туда, где просторнее */
        dir = pick;
        head.x = body[0].x + dir.x; head.z = body[0].z + dir.z;
        nturns = 0;
        shieldTimer = fmaxf(0.0f, shieldTimer - 3.0f);
        shieldBump(S_SHIELD);
    }
    holding = 0;

    int normalEat = same(head, apple);
    int specialEat = bonusType != BONUS_NONE && same(head, bonus);
    int grow = (normalEat || (specialEat && bonusType == BONUS_GOLD)) && len < MAXLEN;

    if (!inside(head)) { die(0); return; }
    for (int i = 0; i < nrocks; i++)
        if (same(rocks[i], head)) {
            if (!shielded) { die(2); return; }
            rocks[i] = rocks[--nrocks];               /* щит разбивает камень, змея идёт дальше */
            smashAt = head; smashT = 0.0f;
            shieldTimer = fmaxf(0.0f, shieldTimer - 3.0f);
            shieldBump(S_SHIELD);
            sfx(SFX_CRUNCH);
            break;
        }
    for (int i = 0; i < len - (grow ? 0 : 1); i++)
        if (same(body[i], head)) {
            if (!shielded) { die(1); return; }
            shieldTimer = fmaxf(0.0f, shieldTimer - 3.0f);  /* проползаем сквозь хвост */
            shieldBump(S_SHIELD);
            break;
        }

    for (int i = 0; i < len; i++) prevBody[i] = body[i];
    if (grow) { prevBody[len] = body[len - 1]; len++; }
    for (int i = len - 1; i > 0; i--) body[i] = body[i - 1];
    body[0] = head;
    steps++;

    if (normalEat) {
        score++;
        swallowT = 0.0f;
        mouthT = 0.0f;
        if (screen == SC_PLAY) {
    rumble(0.35f, 0.12f);
            sfx(SFX_EAT); eatT = 0.0f; eatText = T(S_Y0 + rand() % 8);
        }
        if (stepTime > 0.09f) stepTime -= 0.004f;
        if (score % rockInterval == 0) spawnRock();
        if (!randomFree(&apple)) {
            won = dead = 1;
            if (score > best) { best = score; saveConfig(); }
        }
        spawnBonus();
    }

    if (specialEat) {
        int got = bonusType;
        bonusFx = got; bonusFxT = 0.0f;
        bonusType = BONUS_NONE;
        bonusTimer = 0.0f;
        eatT = 0.0f;
        if (screen == SC_PLAY) sfx(SFX_EAT);
        switch (got) {
        case BONUS_GOLD:
            score += 5;
            swallowT = 0.0f; mouthT = 0.0f;
            eatText = T(S_GOLD);
            break;
        case BONUS_SLOW:
            slowTimer = 8.0f;
            eatText = T(S_SLOW);
            break;
        case BONUS_SHIELD:
            shieldTimer = 12.0f;
            eatText = T(S_SHIELD);
            break;
        case BONUS_MAGNET:
            magnetTimer = 12.0f; magnetTick = 0.0f;
            eatText = T(S_MAGNET);
            break;
        case BONUS_ROTTEN:
            score = score > 2 ? score - 2 : 0;
            if (len > 4) len = len > 5 ? len - 2 : 4;
            eatText = T(S_ROTTEN);
            break;
        }
    }

    if (score > best) { best = score; newRecord = 1; saveConfig(); }
}

/* змейка, которая сама ползает на фоне меню */
static void demoSteer(void) {
    static const int d[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    int bestScore = 9999, pick = -1;
    for (int i = 0; i < 4; i++) {
        P p = {body[0].x + d[i][0], body[0].z + d[i][1]};
        if (!inside(p) || occupied(p) || (d[i][0] == -dir.x && d[i][1] == -dir.z)) continue;
        int v = abs(p.x - apple.x) + abs(p.z - apple.z);
        if (v < bestScore) { bestScore = v; pick = i; }
    }
    if (pick >= 0) { dir.x = d[pick][0]; dir.z = d[pick][1]; }
}

static void update(float dt) {
    total += dt; eatT += dt; if (dead) deadT += dt;
    if (swallowT >= 0.0f) { swallowT += dt; if (swallowT > 1.85f) swallowT = -1.0f; }
    if (mouthT >= 0.0f) { mouthT += dt; if (mouthT > 0.72f) mouthT = -1.0f; }
    int demo = screen == SC_MENU || screen == SC_LANG ||
               (screen == SC_OPTIONS && backTo == SC_MENU) ||
               (screen == SC_DIFFICULTY && backTo == SC_MENU);
    if (!demo && (screen != SC_PLAY || paused || dead)) return;

    bonusFxT += dt;
    smashT += dt;

    if (screen == SC_PLAY) {
        if (slowTimer > 0.0f) slowTimer = fmaxf(0.0f, slowTimer - dt);
        if (shieldTimer > 0.0f) shieldTimer = fmaxf(0.0f, shieldTimer - dt);
        if (magnetTimer > 0.0f) {
            magnetTimer = fmaxf(0.0f, magnetTimer - dt);
            magnetTick += dt;
            if (magnetTick >= 0.28f) {
                magnetTick -= 0.28f;
                int dx = body[0].x - apple.x, dz = body[0].z - apple.z;
                int dist = abs(dx) + abs(dz);
                if (dist > 0 && dist <= 7) {
                    P next = apple;
                    if (abs(dx) >= abs(dz) && dx) next.x += dx > 0 ? 1 : -1;
                    else if (dz) next.z += dz > 0 ? 1 : -1;
                    if (same(next, body[0])) {
                        P front = {body[0].x + dir.x, body[0].z + dir.z};
                        if (inside(front) && !occupied(front)) next = front;
                    }
                    if (inside(next) && !occupied(next)) apple = next;
                }
            }
        }
        if (bonusType != BONUS_NONE) {
            bonusTimer -= dt;
            if (bonusTimer <= 0.0f) { bonusType = BONUS_NONE; bonusTimer = 0.0f; }
        }
    }

    if (demo && (dead || len > 14)) reset();
    float interval = demo ? 0.22f : stepTime * (slowTimer > 0.0f ? 1.65f : 1.0f);
    moveT += dt / interval;
    if (moveT >= 1) {
        moveT -= 1;
        if (demo) demoSteer();
        step();
        if (dead) moveT = 1;
    }
}

