/* ---------- тело змеи ---------- */
#define STEP 0.1f
#define SAMPLES (MAXLEN * 10 + 20)
static float px[SAMPLES], pz[SAMPLES], qx[SAMPLES], qz[SAMPLES];
static int ns;

/* точки вдоль пути через равные промежутки, углы сглажены, сверху волна */
static void buildPath(void) {
    static float cx[MAXLEN + 2], cz[MAXLEN + 2];
    int n = 0;
    cx[n] = wx(prevBody[0].x + (body[0].x - prevBody[0].x) * moveT);
    cz[n++] = wx(prevBody[0].z + (body[0].z - prevBody[0].z) * moveT);
    for (int i = 1; i < len; i++) { cx[n] = wx(body[i].x); cz[n++] = wx(body[i].z); }
    int t = len - 1;
    cx[n] = wx(prevBody[t].x + (body[t].x - prevBody[t].x) * moveT);
    cz[n++] = wx(prevBody[t].z + (body[t].z - prevBody[t].z) * moveT);

    ns = 0;
    float need = 0;
    for (int i = 0; i + 1 < n && ns < SAMPLES - 1; i++) {
        float dx = cx[i+1] - cx[i], dz = cz[i+1] - cz[i], l = sqrtf(dx*dx + dz*dz);
        while (need <= l && l > 0 && ns < SAMPLES - 1) {
            qx[ns] = cx[i] + dx * need / l; qz[ns++] = cz[i] + dz * need / l;
            need += STEP;
        }
        need -= l;
    }
    for (int i = 0; i < ns; i++) {                  /* плавные повороты */
        int w = i < 4 ? i : 4;
        if (ns - 1 - i < w) w = ns - 1 - i;
        float x = 0, z = 0;
        for (int k = -w; k <= w; k++) { x += qx[i+k]; z += qz[i+k]; }
        px[i] = x / (2*w + 1); pz[i] = z / (2*w + 1);
    }
    for (int i = 0; i < ns; i++) { qx[i] = px[i]; qz[i] = pz[i]; }
    /* волна «привязана» к земле: каждая часть тела проходит по следу головы */
    float travelled = steps + (dead || holding ? 1 : moveT);
    for (int i = 1; i < ns; i++) {
        float s = i * STEP;
        int a = i - 1, b = i < ns - 1 ? i + 1 : i;
        float tx = qx[a] - qx[b], tz = qz[a] - qz[b], l = sqrtf(tx*tx + tz*tz);
        if (l < 1e-4f) continue;
        float amp = 0.23f * (s < 1.2f ? s / 1.2f : 1);
        float off = amp * sinf((travelled - s) * 2 * PI / 1.9f);
        px[i] = qx[i] - tz / l * off; pz[i] = qz[i] + tx / l * off;
    }
}

static void skin(int part) {
    static const float c[4][4][3] = {
        {{0.10f,0.45f,1.0f}, {0.07f,0.34f,0.92f}, {0.55f,0.82f,1.0f}, {0.02f,0.10f,0.45f}},
        {{0.05f,0.75f,0.55f}, {0.03f,0.62f,0.48f}, {0.75f,1.0f,0.85f}, {0.0f,0.25f,0.22f}},
        {{1.0f,0.72f,0.08f}, {0.92f,0.60f,0.05f}, {1.0f,0.95f,0.65f}, {0.50f,0.25f,0.02f}},
        {{0.62f,0.25f,0.95f}, {0.50f,0.18f,0.85f}, {0.90f,0.75f,1.0f}, {0.22f,0.04f,0.42f}}};
    const float *v = c[cfg[C_SKIN]][part];
    if (dead && !won && screen == SC_PLAY) glColor3f(part == 2 ? 1.0f : 0.85f - 0.15f * (part == 3), part == 2 ? 0.55f : 0.08f, part == 2 ? 0.5f : 0.06f);
    else glColor3fv(v);
}

static void drawSnake(void) {
    buildPath();
    if (ns < 3) return;

    for (int i = 2; i < ns; i += 3) {
        float u = (float)i / (ns - 1);
        shadow(px[i], pz[i], 0.29f * (1 - 0.7f * u * u));
    }

    /* Яблоко видно только как выпуклость под кожей: она идёт от горла
       до середины тела и там плавно рассасывается, не доходя до хвоста. */
    float swallowDistance = -1.0f, swallowSize = 0.0f;
    if (swallowT >= 0.0f && swallowT < 1.85f) {
        float progress = swallowT / 1.85f;
        float length = (ns - 1) * STEP;
        swallowDistance = 0.35f + progress * fmaxf(0.0f, length * 0.55f - 0.35f);
        float in = fminf(1.0f, progress / 0.12f);
        float out = fminf(1.0f, (1.0f - progress) / 0.45f);
        swallowSize = in * out * out * (3 - 2 * out);
    }

    enum { M = 20 };
    float prev[M+1][6], cur[M+1][6];
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, snakeTexture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    for (int i = 0; i < ns; i++) {
        float u = (float)i / (ns - 1);
        float r = 0.30f * (u < 0.45f ? 1 : 1 - 0.88f * (u - 0.45f) / 0.55f);
        if (i < 5) r *= 0.82f + 0.036f * i;        /* narrower neck */
        float pathDistance = i * STEP;
        if (swallowDistance >= 0.0f) {
            float q = (pathDistance - swallowDistance) / 0.38f;
            r += 0.17f * swallowSize * expf(-q * q * 1.65f);
        }

        int a = i ? i - 1 : 0, b = i < ns - 1 ? i + 1 : i;
        float tx = px[a] - px[b], tz = pz[a] - pz[b], l = sqrtf(tx*tx + tz*tz) + 1e-6f;
        float sx = -tz / l, sz = tx / l;
        for (int j = 0; j <= M; j++) {
            float an = j * 2 * PI / M, c = cosf(an), h = sinf(an);
            float *v = cur[j];
            v[0] = px[i] + sx * c * r;
            v[1] = r * 0.82f + h * r * 0.82f + 0.02f;
            v[2] = pz[i] + sz * c * r;
            v[3] = sx * c; v[4] = h; v[5] = sz * c;
        }
        if (i) {
            int band = (int)(i * STEP / 0.3f);
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= M; j++) {
                float h = sinf(j * 2 * PI / M);
                if (h < -0.4f) skin(2);                         /* belly */
                else if (h > 0.75f && band % 2) skin(3);       /* dorsal pattern */
                else if ((j + i / 2) % 2) skin(1);
                else skin(0);
                glTexCoord2f((float)j / M, (i - 1) * STEP * 0.82f);
                glNormal3fv(prev[j] + 3); glVertex3fv(prev[j]);
                glTexCoord2f((float)j / M, i * STEP * 0.82f);
                glNormal3fv(cur[j] + 3); glVertex3fv(cur[j]);
            }
            glEnd();
        }
        for (int j = 0; j <= M; j++) for (int k = 0; k < 6; k++) prev[j][k] = cur[j][k];
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    ball(px[ns-1], 0.06f, pz[ns-1], 0.04f, 0.035f, 0.04f);

    /* Head points along the path. */
    float ang = atan2f(px[0] - px[3], pz[0] - pz[3]);
    float mouthOpen = (mouthT >= 0.0f && mouthT < 0.72f) ? sinf(PI * mouthT / 0.72f) : 0.0f;
    float blinkPhase = fmodf(total + 0.2f, 4.6f);
    float blink = 0.0f;
    if (blinkPhase < 0.13f) blink = sinf(PI * blinkPhase / 0.13f);
    else if (blinkPhase > 0.19f && blinkPhase < 0.29f)
        blink = 0.78f * sinf(PI * (blinkPhase - 0.19f) / 0.10f);
    float eyeOpen = 1.0f - 0.97f * blink;

    glPushMatrix();
    glTranslatef(px[0], 0, pz[0]);
    glRotatef(ang * 180 / PI, 0, 1, 0);             /* forward = +Z */
    skin(0);
    ball(0, 0.33f, 0.16f, 0.38f, 0.28f, 0.50f);

    /* Lower jaw, dark mouth cavity and a moving jaw hinge. */
    if (mouthOpen > 0.02f) {
        glColor3f(0.10f, 0.025f, 0.025f);
        ball(0, 0.215f - 0.025f * mouthOpen, 0.555f,
             0.225f, 0.035f + 0.075f * mouthOpen, 0.19f);
        skin(2);
        ball(0, 0.145f - 0.075f * mouthOpen, 0.43f,
             0.285f, 0.095f, 0.29f);
    } else {
        skin(2);
        ball(0, 0.25f, 0.20f, 0.33f, 0.18f, 0.46f);
    }

    for (int side = -1; side <= 1; side += 2) {
        glColor3f(1.0f, 0.9f, 0.2f);
        ball(0.22f * side, 0.52f, 0.30f,
             0.13f, 0.13f * (0.03f + 0.97f * eyeOpen), 0.13f);
        float eyeScale = 0.03f + 0.97f * eyeOpen;
        glColor3f(0.02f, 0.02f, 0.02f);
        ball(0.25f * side, 0.52f + 0.06f * eyeScale, 0.37f,
             0.045f, 0.09f * eyeScale, 0.06f);
        if (eyeOpen < 0.28f) {
            skin(0);
            ball(0.22f * side, 0.53f, 0.30f, 0.14f, 0.035f, 0.12f);
        }
        glColor3f(0.09f, 0.035f, 0.025f);
        ball(0.09f * side, 0.40f, 0.62f, 0.03f, 0.03f, 0.03f);  /* nostrils */
    }

    /* Occasional forked tongue flick; the eating animation opens the jaw. */
    if (mouthOpen > 0.15f || fmodf(total, 1.2f) < 0.35f) {
        float w = 0.05f * sinf(total * 50);
        glDisable(GL_LIGHTING);
        glLineWidth(3);
        glColor3f(0.95f, 0.1f, 0.25f);
        glBegin(GL_LINES);
        glVertex3f(0, 0.27f - 0.04f * mouthOpen, 0.62f);
        glVertex3f(w, 0.25f - 0.07f * mouthOpen, 0.95f);
        for (int side = -1; side <= 1; side += 2) {
            glVertex3f(w, 0.25f - 0.07f * mouthOpen, 0.95f);
            glVertex3f(w + 0.11f * side, 0.25f - 0.07f * mouthOpen, 1.12f);
        }
        glEnd();
        glEnable(GL_LIGHTING);
    }
    glPopMatrix();
}

static void drawItems(void) {
    for (int i = 0; i < nrocks; i++) {
        float x = wx(rocks[i].x), z = wx(rocks[i].z);
        shadow(x, z, 0.45f);
        glColor3f(0.5f, 0.5f, 0.53f);
        ball(x, 0.22f, z, 0.46f, 0.36f, 0.40f);
        ball(x + 0.15f, 0.40f, z - 0.05f, 0.24f, 0.22f, 0.24f);
    }
    if (!won) {
        float x = wx(apple.x), z = wx(apple.z), y = 0.55f + 0.1f * sinf(total * 4);
        shadow(x, z, 0.32f);
        glColor3f(0.9f, 0.08f, 0.08f);
        ball(x, y, z, 0.36f, 0.34f, 0.36f);
        glColor3f(0.35f, 0.2f, 0.08f);
        ball(x, y + 0.40f, z, 0.04f, 0.13f, 0.04f);
        glColor3f(0.2f, 0.75f, 0.15f);
        ball(x + 0.15f, y + 0.42f, z, 0.15f, 0.035f, 0.08f);
    }

    if (bonusType != BONUS_NONE) {
        float x = wx(bonus.x), z = wx(bonus.z);
        float y = 0.58f + 0.10f * sinf(total * 5.0f);
        float pulse = 1.0f + 0.07f * sinf(total * 7.0f);
        shadow(x, z, 0.42f);
        glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(total * 45.0f, 0, 1, 0);
        switch (bonusType) {
        case BONUS_GOLD: /* golden apple */
            glColor3f(1.0f, 0.72f, 0.06f);
            ball(0, 0, 0, 0.34f * pulse, 0.32f * pulse, 0.34f * pulse);
            glColor3f(1.0f, 0.90f, 0.34f);
            ball(-0.12f, 0.08f, 0, 0.18f, 0.22f, 0.20f);
            glColor3f(0.28f, 0.18f, 0.05f);
            box(0, 0.36f, 0, 0.055f, 0.20f, 0.055f);
            glColor3f(0.22f, 0.78f, 0.12f);
            ball(0.15f, 0.39f, 0, 0.17f, 0.045f, 0.09f);
            break;
        case BONUS_SLOW: /* blue hourglass / potion */
            glColor3f(0.10f, 0.72f, 1.0f);
            ball(0, 0, 0, 0.27f * pulse, 0.34f, 0.27f * pulse);
            glColor3f(0.70f, 0.94f, 1.0f);
            ball(0, 0.23f, 0, 0.14f, 0.12f, 0.14f);
            glColor3f(0.08f, 0.28f, 0.72f);
            box(0, 0.39f, 0, 0.20f, 0.09f, 0.20f);
            break;
        case BONUS_SHIELD: /* cyan orb framed by a ring */
            glColor3f(0.10f, 0.82f, 1.0f);
            ball(0, 0, 0, 0.26f * pulse, 0.30f * pulse, 0.26f * pulse);
            glDisable(GL_LIGHTING);
            glColor3f(0.60f, 1.0f, 1.0f); glLineWidth(4.0f);
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < 32; i++) {
                float a = i * 2.0f * PI / 32.0f;
                glVertex3f(0.40f * cosf(a), 0.02f, 0.40f * sinf(a));
            }
            glEnd(); glLineWidth(1.0f); glEnable(GL_LIGHTING);
            break;
        case BONUS_MAGNET: /* red-and-blue horseshoe magnet */
            glDisable(GL_LIGHTING);
            glLineWidth(8.0f);
            glBegin(GL_LINE_STRIP);
            glColor3f(0.92f, 0.12f, 0.12f);
            glVertex3f(-0.24f, 0.28f, 0); glVertex3f(-0.24f, -0.02f, 0);
            glVertex3f(-0.17f, -0.22f, 0); glVertex3f(0, -0.30f, 0);
            glColor3f(0.12f, 0.35f, 1.0f);
            glVertex3f(0.17f, -0.22f, 0); glVertex3f(0.24f, -0.02f, 0);
            glVertex3f(0.24f, 0.28f, 0);
            glEnd(); glLineWidth(1.0f); glEnable(GL_LIGHTING);
            break;
        case BONUS_ROTTEN: /* mottled green-brown apple */
            glColor3f(0.43f, 0.48f, 0.12f);
            ball(0, 0, 0, 0.34f * pulse, 0.30f, 0.34f * pulse);
            glColor3f(0.25f, 0.19f, 0.07f);
            ball(-0.13f, 0.10f, 0.20f, 0.055f, 0.045f, 0.035f);
            ball(0.15f, -0.06f, 0.19f, 0.07f, 0.06f, 0.04f);
            ball(0.03f, 0.18f, -0.22f, 0.05f, 0.04f, 0.04f);
            glColor3f(0.30f, 0.20f, 0.05f);
            box(0, 0.32f, 0, 0.05f, 0.15f, 0.05f);
            break;
        }
        glPopMatrix();
    }
}




static void render3d(int w, int h) {
    glViewport(0, 0, w, h);
    glClearColor(0.53f, 0.78f, 0.95f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    if (cfg[C_MSAA]) glEnable(0x809D); else glDisable(0x809D);   /* GL_MULTISAMPLE */

    double asp = (double)w / h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(46, asp, 0.5, 250);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    int demo = screen == SC_MENU || screen == SC_LANG || (screen == SC_OPTIONS && backTo == SC_MENU);
    float yaw = demo ? 0.55f * sinf(total * 0.15f) : camYaw;
    float pitch = demo ? 0.64f : camPitch;
    float d = (demo ? 1.14f : camDist) * (asp < 1.4 ? 1.4f / (float)asp : 1.0f);
    float orbit = 23.43f * d * ((float)boardN / 17.0f);
    float targetX = -sinf(yaw) * 1.6f;
    float targetZ = -cosf(yaw) * 1.6f;
    float shake = (screen == SC_PLAY && dead && !won && deadT < 0.5f) ? (0.5f - deadT) * sinf(deadT * 90) : 0;
    float eyeX = targetX + sinf(yaw) * orbit * cosf(pitch) + shake;
    float eyeY = orbit * sinf(pitch);
    float eyeZ = targetZ + cosf(yaw) * orbit * cosf(pitch);
    gluLookAt(eyeX, eyeY, eyeZ, targetX + shake, 0, targetZ, 0, 1, 0);

    float lp[4] = {-0.4f, 1.0f, 0.3f, 0}, amb[4] = {0.4f, 0.4f, 0.42f, 1}, spec[4] = {0.4f, 0.4f, 0.4f, 1};
    float fogc[4] = {0.62f, 0.80f, 0.90f, 1};
    glLightfv(GL_LIGHT0, GL_POSITION, lp);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT, GL_SHININESS, 40);
    if (cfg[C_FOG]) {
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_LINEAR);
        glFogfv(GL_FOG_COLOR, fogc);
        glFogf(GL_FOG_START, orbit + 18); glFogf(GL_FOG_END, orbit + 150);
    } else glDisable(GL_FOG);

    float matte[4] = {0, 0, 0, 1};
    glMaterialfv(GL_FRONT, GL_SPECULAR, matte);
    glCallList(grass);
    glCallList(sphere + 5);                                  /* забор */
    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);
    if (cfg[C_GRASS]) glCallList(sphere + 2);
    if (cfg[C_FLOWERS]) glCallList(sphere + 3);
    if (cfg[C_SCENE]) { glCallList(sphere + 4); drawFarmLife(); }
    if (cfg[C_LIFE]) drawLife();
    sunShadows();
    drawItems();
    drawSnake();
    glDisable(GL_FOG);
    if (!demo && ns > 0) {
        drawEffects(px[0], pz[0]);
        GLdouble mv[16], pr[16], sx, sy, sz;          /* где на экране голова: для таймеров */
        GLint vp[4];
        glGetDoublev(GL_MODELVIEW_MATRIX, mv);
        glGetDoublev(GL_PROJECTION_MATRIX, pr);
        glGetIntegerv(GL_VIEWPORT, vp);
        gluProject(px[0], 1.2, pz[0], mv, pr, vp, &sx, &sy, &sz);
        headX = (float)sx * 760.0f / h;
        headY = (float)(h - sy) * 760.0f / h;
    }
}

