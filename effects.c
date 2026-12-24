/* ================= эффекты особых предметов ================= */
const float fxColor[6][3] = {{1,1,1}, {1.0f,0.82f,0.1f}, {0.55f,0.85f,1.0f},
    {0.2f,1.0f,0.95f}, {1.0f,0.25f,0.35f}, {0.55f,0.75f,0.1f}};

static void fxTint(int type, float a) { glColor4f(fxColor[type][0], fxColor[type][1], fxColor[type][2], a); }

/* дуга на земле: frac = какая часть круга осталась */
static void arc(float x, float y, float z, float r, float w, float frac) {
    glBegin(GL_QUAD_STRIP);
    int n = 1 + (int)(48 * frac);
    for (int i = 0; i <= n; i++) {
        float a = -PI / 2 + 2 * PI * frac * i / n;
        glVertex3f(x + (r - w) * cosf(a), y, z + (r - w) * sinf(a));
        glVertex3f(x + r * cosf(a), y, z + r * sinf(a));
    }
    glEnd();
}

/* искра-крестик */
static void spark(float x, float y, float z, float s) {
    glBegin(GL_TRIANGLES);
    glVertex3f(x - s, y, z); glVertex3f(x, y + s * 0.28f, z); glVertex3f(x + s, y, z);
    glVertex3f(x + s, y, z); glVertex3f(x, y - s * 0.28f, z); glVertex3f(x - s, y, z);
    glVertex3f(x, y - s, z); glVertex3f(x + s * 0.28f, y, z); glVertex3f(x, y + s, z);
    glVertex3f(x, y + s, z); glVertex3f(x - s * 0.28f, y, z); glVertex3f(x, y - s, z);
    glEnd();
}

static void drawEffects(float hx, float hz) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);

    if (smashT < 0.9f) {                           /* осколки разбитого камня */
        float t = smashT, x = wx(smashAt.x), z = wx(smashAt.z);
        for (int i = 0; i < 18; i++) {
            float a = i * 2.4f, v = 1.0f + (i % 4) * 0.6f, y = 0.3f + (2.5f + i % 3) * t - 5.0f * t * t;
            float r = 0.09f + 0.04f * (i % 3);
            glColor4f(0.52f, 0.52f, 0.55f, 1 - t / 0.9f);
            ball(x + cosf(a) * v * t, y > r ? y : r, z + sinf(a) * v * t, r, r * 0.8f, r);
        }
    }

    if (bonusType != BONUS_NONE) {                 /* предмет на поле: сколько ещё пролежит */
        float x = wx(bonus.x), z = wx(bonus.z);
        fxTint(bonusType, 0.85f);
        arc(x, 0.05f, z, 0.68f, 0.10f, fminf(1.0f, bonusTimer / 13.0f));
        for (int i = 0; i < 5; i++) {
            float p = fmodf(total * 0.6f + i * 0.2f, 1.0f), a = i * 2.5f + total;
            fxTint(bonusType, 1 - p);
            spark(x + 0.5f * cosf(a), 0.2f + p * 1.3f, z + 0.5f * sinf(a), 0.12f);
        }
    }

    float left[3] = {slowTimer, shieldTimer, magnetTimer}, full[3] = {8, 12, 12};
    int type[3] = {BONUS_SLOW, BONUS_SHIELD, BONUS_MAGNET}, ring = 0;
    for (int i = 0; i < 3; i++) if (left[i] > 0) {  /* кольца-таймеры вокруг головы */
        float r = 0.85f + 0.19f * ring++;
        glColor4f(0, 0, 0, 0.25f);
        arc(hx, 0.055f, hz, r, 0.13f, 1);
        fxTint(type[i], 0.95f);
        arc(hx, 0.065f, hz, r, 0.13f, left[i] / full[i]);
    }

    if (slowTimer > 0) {                            /* снежинки по кругу */
        for (int i = 0; i < 12; i++) {
            float a = total * 1.2f + i * PI / 6;
            glColor4f(0.85f, 0.95f, 1.0f, 0.9f);
            spark(hx + 1.1f * cosf(a), 0.45f + 0.35f * sinf(total * 2 + i), hz + 1.1f * sinf(a), 0.14f);
        }
    }
    if (magnetTimer > 0) {                          /* волны притяжения и след к яблоку */
        for (int i = 0; i < 3; i++) {
            float p = fmodf(total * 0.9f + i / 3.0f, 1.0f);
            fxTint(BONUS_MAGNET, p * 0.8f);
            arc(hx, 0.08f, hz, 0.5f + 2.6f * (1 - p), 0.07f, 1);
        }
        float ax = wx(apple.x), az = wx(apple.z);
        for (int i = 0; i < 9; i++) {
            float p = fmodf(total * 0.8f + i / 9.0f, 1.0f);
            if (i % 2) glColor4f(0.3f, 0.55f, 1.0f, 0.9f); else fxTint(BONUS_MAGNET, 0.9f);
            spark(ax + (hx - ax) * p, 0.55f + 0.35f * sinf(PI * p), az + (hz - az) * p, 0.13f);
        }
    }
    if (shieldTimer > 0 && (shieldTimer > 3 || fmodf(total, 0.3f) < 0.18f)) {   /* пузырь, мигает перед концом */
        float s = 0.9f + 0.04f * sinf(total * 6);
        glColor4f(0.3f, 0.95f, 1.0f, 0.22f);
        ball(hx, 0.45f, hz, s, s * 0.85f, s);
        for (int i = 0; i < 8; i++) {
            float a = -total * 2.5f + i * PI / 4;
            glColor4f(0.8f, 1, 1, 0.95f);
            spark(hx + s * cosf(a), 0.45f + 0.4f * sinf(a * 2), hz + s * sinf(a), 0.11f);
        }
    }

    if (bonusFxT < 1.1f && bonusFx != BONUS_NONE) { /* вспышка в момент подбора */
        float t = bonusFxT, fade = 1 - t / 1.1f;
        fxTint(bonusFx, fade);
        arc(hx, 0.09f, hz, 0.4f + 4.0f * t, 0.25f * fade + 0.03f, 1);
        for (int i = 0; i < 40; i++) {
            float a = i * 2.4f, v = 1.2f + (i % 5) * 0.45f, up = 3.0f + (i % 7) * 0.5f;
            float x = hx + cosf(a) * v * t, z = hz + sinf(a) * v * t;
            if (bonusFx == BONUS_ROTTEN) {          /* зелёное вонючее облачко */
                if (i % 3) continue;
                glColor4f(0.45f, 0.55f, 0.08f, 0.35f * fade);
                float s = 0.18f + 0.35f * t;
                ball(hx + cosf(a) * v * t * 0.5f, 0.4f + t * (0.5f + (i % 4) * 0.25f),
                     hz + sinf(a) * v * t * 0.5f, s, s, s);
            } else {
                float y = 0.5f + up * t - 4.5f * t * t;
                fxTint(bonusFx, fade);
                if (y > 0.05f) spark(x, y, z, 0.17f * fade + 0.05f);
            }
        }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

