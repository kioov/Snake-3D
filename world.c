/* ================= графика ================= */
static void ball(float x, float y, float z, float sx, float sy, float sz) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glCallList(sphere);
    glPopMatrix();
}

static void shadow(float x, float z, float r) {
    if (!cfg[C_SHADOW]) return;
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glColor4f(0, 0, 0, 0.3f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(x + 0.12f, 0.02f, z + 0.12f);
    for (int i = 0; i <= 20; i++) {
        float a = -i * 2 * PI / 20;
        glVertex3f(x + 0.12f + r * cosf(a), 0.02f, z + 0.12f + r * sinf(a));
    }
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

static float rnd(float a, float b) { return a + (b - a) * (rand() % 10000) / 10000.0f; }

/* параллелепипед с центром (x,y,z) и размерами (w,h,d) */
static void box(float x, float y, float z, float w, float h, float d) {
    static const int f[6][4] = {{1,3,7,5},{0,4,6,2},{2,6,7,3},{0,1,5,4},{4,5,7,6},{0,2,3,1}};
    static const float nr[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    glBegin(GL_QUADS);
    for (int i = 0; i < 6; i++) {
        glNormal3fv(nr[i]);
        for (int j = 0; j < 4; j++) {
            int v = f[i][j];
            glVertex3f(x + (v & 1 ? w : -w) / 2, y + (v & 2 ? h : -h) / 2, z + (v & 4 ? d : -d) / 2);
        }
    }
    glEnd();
}

static void pyramid(float x, float y, float z, float r, float h) {
    float c[5][2] = {{-r,-r},{-r,r},{r,r},{r,-r},{-r,-r}};
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 4; i++) {
        float mx = (c[i][0] + c[i+1][0]) / 2, mz = (c[i][1] + c[i+1][1]) / 2;
        glNormal3f(mx * h, r * r, mz * h);
        glVertex3f(x + c[i][0], y, z + c[i][1]);
        glVertex3f(x + c[i+1][0], y, z + c[i+1][1]);
        glVertex3f(x, y + h, z);
    }
    glEnd();
}

static void fence(void) {
    float e = boardN / 2.0f + 0.22f, L = 2 * e;
    int parts = 12;
    for (int side = 0; side < 4; side++) {
        glPushMatrix();
        glRotatef(90.0f * side, 0, 1, 0);
        for (int i = 0; i < parts; i++) {
            float x = -e + L * i / parts, w = L / parts;
            glColor3f(0.42f, 0.25f, 0.12f);
            box(x, 0.36f, e, 0.22f, 0.72f, 0.22f);          /* столб */
            glColor3f(0.55f, 0.35f, 0.17f);
            pyramid(x, 0.72f, e, 0.15f, 0.17f);             /* наконечник */
            for (int k = 0; k < 2; k++) {                   /* две перекладины */
                float t = rnd(0.88f, 1.08f);
                glColor3f(0.72f * t, 0.50f * t, 0.27f * t);
                box(x + w / 2, 0.24f + 0.29f * k, e, w - 0.2f, 0.13f, 0.08f);
                glColor3f(0.2f, 0.2f, 0.2f);                 /* гвозди */
                box(x + 0.18f, 0.24f + 0.29f * k, e + 0.045f, 0.04f, 0.04f, 0.02f);
                box(x + w - 0.18f, 0.24f + 0.29f * k, e + 0.045f, 0.04f, 0.04f, 0.02f);
            }
        }
        glPopMatrix();
    }
}

static void house(float x, float z, float ang, float k) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(ang, 0, 1, 0);
    glScalef(k, k, k);
    glColor3f(0.95f, 0.88f, 0.70f);
    box(0, 1.0f, 0, 3.2f, 2.0f, 2.4f);
    glColor3f(0.75f, 0.20f, 0.14f);                          /* двускатная крыша */
    glBegin(GL_QUADS);
    for (int s = -1; s <= 1; s += 2) {
        glNormal3f(0, 1.5f, 1.3f * s);
        glVertex3f(-1.85f, 1.9f, 1.5f * s); glVertex3f(1.85f, 1.9f, 1.5f * s);
        glVertex3f(1.85f, 3.2f, 0); glVertex3f(-1.85f, 3.2f, 0);
    }
    glEnd();
    glColor3f(0.90f, 0.80f, 0.60f);
    glBegin(GL_TRIANGLES);
    for (int s = -1; s <= 1; s += 2) {
        glNormal3f((float)s, 0, 0);
        glVertex3f(1.6f * s, 2.0f, -1.2f); glVertex3f(1.6f * s, 2.0f, 1.2f);
        glVertex3f(1.6f * s, 3.1f, 0);
    }
    glEnd();
    glColor3f(0.45f, 0.26f, 0.12f);
    box(0, 0.6f, 1.22f, 0.65f, 1.2f, 0.08f);                 /* дверь */
    for (int s = -1; s <= 1; s += 2) {                       /* окна */
        glColor3f(1, 1, 1);
        box(1.0f * s, 1.2f, 1.21f, 0.75f, 0.75f, 0.06f);
        glColor3f(0.35f, 0.65f, 0.95f);
        box(1.0f * s, 1.2f, 1.24f, 0.6f, 0.6f, 0.04f);
        glColor3f(1, 1, 1);
        box(1.0f * s, 1.2f, 1.27f, 0.05f, 0.6f, 0.02f);
        box(1.0f * s, 1.2f, 1.27f, 0.6f, 0.05f, 0.02f);
    }
    glColor3f(0.55f, 0.3f, 0.25f);
    box(0.9f, 3.0f, -0.4f, 0.4f, 1.0f, 0.4f);                /* труба */
    glPopMatrix();
}

static void tree(float x, float z, float k) {
    glColor3f(0.40f, 0.25f, 0.12f);
    box(x, 0.7f * k, z, 0.3f * k, 1.4f * k, 0.3f * k);
    glColor3f(0.13f, 0.45f, 0.14f);
    ball(x, 1.8f * k, z, 0.9f * k, 0.8f * k, 0.9f * k);
    glColor3f(0.18f, 0.55f, 0.18f);
    ball(x - 0.3f * k, 2.3f * k, z + 0.2f * k, 0.6f * k, 0.55f * k, 0.6f * k);
}

static void buildSnakeTexture(void) {
    enum { TEX = 64 };
    GLubyte pixels[TEX * TEX * 3];
    if (!snakeTexture) glGenTextures(1, &snakeTexture);

    /* Four-by-four repeating overlapping scale plates. The dark rims and
       small bright ridges give the tube a raised, reptile-like surface. */
    for (int y = 0; y < TEX; y++) for (int x = 0; x < TEX; x++) {
        int row = y / 16;
        int xx = (x + ((row & 1) ? 8 : 0)) & 15;
        int yy = y & 15;
        float dx = (xx - 7.5f) / 7.5f;
        float dy = (yy - 7.5f) / 7.5f;
        float d = sqrtf(dx * dx + dy * dy * 0.82f);
        float shade = 0.82f + 0.10f * (1.0f - (float)yy / 15.0f);
        if (d > 0.91f && d < 1.12f) shade = 0.43f;       /* scale seam */
        else if (d >= 1.12f) shade = 0.68f;
        else if (d > 0.75f) shade += 0.12f;             /* raised rim */
        else if (d < 0.52f) shade += 0.07f;             /* soft highlight */
        if (xx < 3 && yy < 4) shade += 0.05f;
        int q = (y * TEX + x) * 3;
        int v = (int)(shade * 255.0f);
        if (v > 255) v = 255;
        if (v < 0) v = 0;
        pixels[q + 0] = (GLubyte)v;
        pixels[q + 1] = (GLubyte)v;
        pixels[q + 2] = (GLubyte)v;
    }

    glBindTexture(GL_TEXTURE_2D, snakeTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX, TEX, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
}

/* ---------- большой мир вокруг поля ---------- */
static float vnoise(float x, float z) {                       /* плавный шум 0..1 */
    int ix = (int)floorf(x), iz = (int)floorf(z);
    float fx = x - ix, fz = z - iz, v[4];
    for (int i = 0; i < 4; i++) {
        unsigned n = (unsigned)(ix + (i & 1)) * 374761393u + (unsigned)(iz + (i >> 1)) * 668265263u;
        n = (n ^ (n >> 13)) * 1274126177u;
        v[i] = ((n ^ (n >> 16)) & 1023) / 1023.0f;
    }
    fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
    return (v[0] + (v[1] - v[0]) * fx) * (1 - fz) + (v[2] + (v[3] - v[2]) * fx) * fz;
}

static float edgeE(void) { return boardN / 2.0f + 0.22f; }

/* раздвигает объекты, чтобы они не налезали на большое поле */
static float away(float v) {
    float s = edgeE() - 8.7f;
    return v > 8.7f ? v + s : v < -8.7f ? v - s : v;
}

static float pondX(void) { return -edgeE() - 11; }
static float pondZ(void) { return -3; }
static float roadX(float z) { return 3.0f * sinf((z - edgeE()) * 0.11f); }

static int blocked(float x, float z, float pad) {             /* вода, дорога, поле */
    float e = edgeE() + pad;
    float dx = (x - pondX()) / (6.0f + pad), dz = (z - pondZ()) / (4.5f + pad);
    if (fabsf(x) < e && fabsf(z) < e) return 1;
    if (dx * dx + dz * dz < 1) return 1;
    return z > 0 && z < 60 && fabsf(x - roadX(z)) < 1.3f + pad;
}

static float groundY(float x, float z) {                      /* вдали начинаются холмы */
    float r = sqrtf(x * x + z * z), k = (r - 42) / 30;
    if (k <= 0) return 0;
    if (k > 1) k = 1;
    return k * k * vnoise(x * 0.055f + 9, z * 0.055f + 4) * 13;
}

static void groundColor(float x, float z, float light) {
    float a = vnoise(x * 0.13f, z * 0.13f), b = vnoise(x * 0.6f + 31, z * 0.6f + 7);
    float k = (0.86f + 0.2f * a + 0.08f * b) * light;
    glColor3f((0.27f + 0.10f * vnoise(x * 0.07f + 50, z * 0.07f)) * k, 0.63f * k, 0.18f * k);
}

static void groundVertex(float x, float z, float y, float light) {
    groundColor(x, z, light);
    glVertex3f(x, y, z);
}

static void disc(float x, float y, float z, float rx, float rz) {
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 1, 0);
    glVertex3f(x, y, z);
    for (int i = 0; i <= 36; i++) {
        float a = -i * PI / 18;
        glVertex3f(x + rx * cosf(a), y, z + rz * sinf(a));
    }
    glEnd();
}

static void cone(float x, float y, float z, float r, float h) {
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = (i + 1) * PI / 6, m = (a + b) / 2;
        glNormal3f(cosf(m) * h, r, sinf(m) * h);
        glVertex3f(x + r * cosf(b), y, z + r * sinf(b));
        glVertex3f(x + r * cosf(a), y, z + r * sinf(a));
        glVertex3f(x, y + h, z);
    }
    glEnd();
}

static void ground(void) {
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    for (float x = -140; x < 140; x += 3.5f) for (float z = -140; z < 140; z += 3.5f) {
        float q[4][2] = {{x, z}, {x, z + 3.5f}, {x + 3.5f, z + 3.5f}, {x + 3.5f, z}};
        for (int i = 0; i < 4; i++)
            groundVertex(q[i][0], q[i][1], groundY(q[i][0], q[i][1]) - 0.06f, 1.0f);
    }
    /* игровое поле: те же оттенки травы и лишь лёгкая клетка */
    for (int x = 0; x < boardN; x++) for (int z = 0; z < boardN; z++) {
        float light = (x + z) % 2 ? 1.09f : 1.04f;
        float x0 = x - boardN / 2.0f, z0 = z - boardN / 2.0f;
        groundVertex(x0, z0, 0, light); groundVertex(x0, z0 + 1, 0, light);
        groundVertex(x0 + 1, z0 + 1, 0, light); groundVertex(x0 + 1, z0, 0, light);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);                                   /* просёлочная дорога */
    for (float z = edgeE() + 0.4f; z < 62; z += 1.5f) {
        float k = 0.9f + 0.15f * vnoise(z, 3);
        glColor3f(0.66f * k, 0.50f * k, 0.29f * k);
        glVertex3f(roadX(z) - 1.1f, -0.01f, z); glVertex3f(roadX(z) + 1.1f, -0.01f, z);
    }
    glEnd();

    float px0 = pondX(), pz0 = pondZ();                       /* пруд */
    glColor3f(0.75f, 0.66f, 0.42f); disc(px0, -0.025f, pz0, 6.0f, 4.5f);
    glColor3f(0.14f, 0.48f, 0.78f); disc(px0, -0.012f, pz0, 5.4f, 3.9f);
    glColor3f(0.30f, 0.68f, 0.90f); disc(px0 - 0.8f, -0.006f, pz0 - 0.4f, 3.0f, 1.9f);
    for (int i = 0; i < 9; i++) {
        float a = i * 2.3f;
        glColor3f(0.14f, 0.52f, 0.20f);
        disc(px0 + 3.9f * cosf(a), 0.0f, pz0 + 2.8f * sinf(a), 0.4f, 0.35f);
    }
    for (int i = 0; i < 40; i++) {                            /* камыш */
        float a = rnd(2.0f, 4.8f), x = px0 + rnd(5.2f, 5.9f) * cosf(a), z = pz0 + rnd(3.8f, 4.3f) * sinf(a);
        float h = rnd(0.5f, 1.0f);
        glColor3f(0.25f, 0.5f, 0.15f); box(x, h / 2, z, 0.05f, h, 0.05f);
        glColor3f(0.4f, 0.22f, 0.08f); box(x, h, z, 0.1f, 0.25f, 0.1f);
    }
}

static void tufts(int count) {
    glDisable(GL_LIGHTING);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < count; i++) {
        float a = rnd(0, 2 * PI), r = 55 * powf(rnd(0, 1), 0.7f);
        float x = r * cosf(a), z = r * sinf(a);
        int in = fabsf(x) < edgeE() && fabsf(z) < edgeE();
        if (!in && blocked(x, z, 0)) continue;
        float tall = in ? 0.45f : 1.0f;                       /* на поле трава подстрижена */
        for (int k = 0; k < 3; k++) {
            float bx = x + rnd(-0.12f, 0.12f), bz = z + rnd(-0.12f, 0.12f);
            float h = rnd(0.12f, 0.3f) * tall;
            glColor3f(0.20f, 0.48f, 0.12f);
            glVertex3f(bx - 0.03f, 0, bz); glVertex3f(bx + 0.03f, 0, bz);
            glColor3f(0.50f, 0.84f, 0.26f);
            glVertex3f(bx + rnd(-0.1f, 0.1f), h, bz + rnd(-0.05f, 0.05f));
        }
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

static void meadowFlowers(void) {
    static const float col[5][3] = {{1,1,1},{1,0.85f,0.1f},{1,0.45f,0.7f},{0.7f,0.45f,1},{1,0.3f,0.25f}};
    for (int p = 0; p < 130; p++) {                           /* цветы растут полянками */
        float a = rnd(0, 2 * PI), r = rnd(edgeE() + 0.5f, 40);
        float cx = r * cosf(a), cz = r * sinf(a);
        int c = rand() % 5;
        for (int i = 0; i < 9; i++) {
            float x = cx + rnd(-1.3f, 1.3f), z = cz + rnd(-1.3f, 1.3f), h = rnd(0.18f, 0.4f);
            if (blocked(x, z, 0.3f)) continue;
            glColor3f(0.2f, 0.5f, 0.12f); box(x, h / 2, z, 0.035f, h, 0.035f);
            glColor3fv(col[c]); disc(x, h, z, 0.14f, 0.14f);
            glColor3f(1, c == 1 ? 0.5f : 0.8f, 0); disc(x, h + 0.01f, z, 0.055f, 0.055f);
        }
    }
}

static void pine(float x, float y, float z, float k) {
    glColor3f(0.36f, 0.22f, 0.10f);
    box(x, y + 0.4f * k, z, 0.25f * k, 0.8f * k, 0.25f * k);
    glColor3f(0.08f, 0.36f, 0.18f);
    cone(x, y + 0.6f * k, z, 1.0f * k, 1.6f * k);
    glColor3f(0.10f, 0.43f, 0.20f);
    cone(x, y + 1.4f * k, z, 0.75f * k, 1.4f * k);
}

static void sheep(float x, float z, float ang) {
    glPushMatrix();
    glTranslatef(x, 0, z); glRotatef(ang, 0, 1, 0);
    glColor3f(0.96f, 0.95f, 0.90f);
    ball(0, 0.6f, 0, 0.55f, 0.4f, 0.4f);
    ball(-0.3f, 0.72f, 0, 0.3f, 0.28f, 0.3f);
    ball(0.25f, 0.76f, 0, 0.3f, 0.28f, 0.3f);
    glColor3f(0.18f, 0.14f, 0.12f);
    ball(0.62f, 0.72f, 0, 0.2f, 0.2f, 0.17f);
    for (int i = 0; i < 4; i++) box(i & 1 ? 0.28f : -0.28f, 0.17f, i & 2 ? 0.18f : -0.18f, 0.09f, 0.34f, 0.09f);
    glPopMatrix();
}

static void cow(float x, float z, float ang) {
    glPushMatrix();
    glTranslatef(x, 0, z); glRotatef(ang, 0, 1, 0);
    glColor3f(0.95f, 0.93f, 0.88f);
    box(0, 0.85f, 0, 1.5f, 0.75f, 0.7f);
    box(0.95f, 1.2f, 0, 0.5f, 0.5f, 0.45f);
    for (int i = 0; i < 4; i++) box(i & 1 ? 0.55f : -0.55f, 0.25f, i & 2 ? 0.24f : -0.24f, 0.17f, 0.5f, 0.17f);
    glColor3f(0.14f, 0.10f, 0.08f);                           /* пятна и рога */
    box(-0.3f, 1.0f, 0, 0.45f, 0.47f, 0.72f);
    box(0.4f, 0.75f, 0, 0.28f, 0.3f, 0.72f);
    box(0.95f, 1.5f, 0.2f, 0.08f, 0.15f, 0.08f); box(0.95f, 1.5f, -0.2f, 0.08f, 0.15f, 0.08f);
    glColor3f(0.95f, 0.6f, 0.62f);
    box(1.24f, 1.08f, 0, 0.14f, 0.25f, 0.4f);
    glPopMatrix();
}

static void crops(float cx, float cz, int rows, int cols, int wheat) {
    glColor3f(0.45f, 0.30f, 0.16f);
    if (!casting) box(cx, -0.01f, cz, cols * 0.7f + 0.6f, 0.04f, rows * 1.0f + 0.4f);
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
        float x = cx + (c - (cols - 1) / 2.0f) * 0.7f, z = cz + (r - (rows - 1) / 2.0f);
        if (wheat) {
            glColor3f(0.93f, 0.76f, 0.24f); cone(x, 0, z, 0.3f, rnd(0.6f, 0.85f));
        } else {
            glColor3f(0.2f, 0.6f, 0.2f); ball(x, 0.14f, z, 0.26f, 0.18f, 0.26f);
            if ((r + c) % 3 == 0) { glColor3f(1, 0.5f, 0.05f); ball(x + 0.2f, 0.14f, z, 0.17f, 0.15f, 0.17f); }
        }
    }
}

static void drawFarmLife(void);
static void farm(void) {
    static const float houses[][4] = {{-9.5f,-14,20,1.1f}, {8,-15.5f,-15,1.0f}, {17,-4,-75,0.9f},
        {-13,13,135,1.0f}, {9,22,-160,1.1f}, {-6,-27,5,1.0f}, {27,14,-100,1.0f}};
    for (int i = 0; i < 7; i++) house(away(houses[i][0]), away(houses[i][1]), houses[i][2], houses[i][3]);

    glPushMatrix();                                           /* большой красный амбар */
    glTranslatef(away(18), 0, away(-18)); glRotatef(-35, 0, 1, 0);
    glColor3f(0.72f, 0.16f, 0.10f); box(0, 1.6f, 0, 5, 3.2f, 3.6f);
    glColor3f(0.35f, 0.33f, 0.36f); box(0, 3.35f, 0, 5.4f, 0.35f, 4.0f); box(0, 3.85f, 0, 5.4f, 0.65f, 2.4f);
    glColor3f(0.96f, 0.94f, 0.88f); box(0, 1.1f, 1.82f, 1.8f, 2.2f, 0.06f);
    glColor3f(0.72f, 0.16f, 0.10f); box(0, 1.05f, 1.86f, 1.55f, 2.0f, 0.04f);
    glPopMatrix();

    crops(away(0), away(-20.5f), 5, 14, 1);
    crops(away(15), away(8), 6, 9, 0);
    crops(away(-17), away(-15), 5, 9, 1);

    static const float cows[][3] = {{-17,8,30}, {-20,12,160}, {-14,19,250}, {22,-9,100}};
    for (int i = 0; i < 4; i++) cow(away(cows[i][0]), away(cows[i][1]), cows[i][2]);
    static const float flock[][3] = {{13,15,20}, {15,17,200}, {17,14,95}, {12,18,300}, {-2,-13.5f,60}, {21,3,170}};
    for (int i = 0; i < 6; i++) sheep(away(flock[i][0]), away(flock[i][1]), flock[i][2]);

    static const float hay[][2] = {{-2,-11.5f}, {-0.6f,-12.3f}, {12,-9}, {-12,-7}, {-12.8f,-6}, {6,13}};
    for (int i = 0; i < 6; i++) {
        float x = away(hay[i][0]), z = away(hay[i][1]);
        glColor3f(0.92f, 0.76f, 0.28f);
        ball(x, 0.3f, z, 0.8f, 0.75f, 0.8f);
        pyramid(x, 0.8f, z, 0.25f, 0.45f);
    }

    static const float trees[][2] = {{-14,-9}, {-13.5f,-16}, {-5,-13}, {2,-13}, {13,-12}, {12,3}, {-11,9},
        {13,-1}, {-6,15}, {-9,21}, {6,17}, {21,-14}, {-22,-8}, {24,-2}, {-4,24}, {16,23}};
    for (int i = 0; i < 16; i++) tree(away(trees[i][0]), away(trees[i][1]), rnd(0.8f, 1.25f));

    for (int i = 0; i < 70; i++) {                            /* кусты и камни */
        float a = rnd(0, 2 * PI), r = rnd(edgeE() + 1.5f, 34), x = r * cosf(a), z = r * sinf(a);
        if (blocked(x, z, 1)) continue;
        if (i % 4) { glColor3f(0.12f, rnd(0.42f, 0.56f), 0.14f); ball(x, 0.25f, z, 0.6f, 0.45f, 0.55f); }
        else { glColor3f(0.55f, 0.54f, 0.52f); ball(x, 0.1f, z, 0.45f, 0.3f, 0.4f); }
    }
    for (int i = 0; i < 420; i++) {                           /* лес вокруг фермы */
        float a = rnd(0, 2 * PI), r = rnd(31, 75), x = r * cosf(a), z = r * sinf(a);
        if (blocked(x, z, 2) || vnoise(x * 0.09f, z * 0.09f) < 0.45f) continue;
        if (i % 3) pine(x, groundY(x, z) - 0.2f, z, rnd(1.0f, 1.9f));
        else tree(x, z, rnd(1.0f, 1.5f) * (groundY(x, z) < 0.3f));
    }
    for (int i = 0; i < 22 && !casting; i++) {                /* горы на горизонте */
        float a = i * 2 * PI / 22 + rnd(-0.1f, 0.1f), r = rnd(105, 128);
        float x = r * cosf(a), z = r * sinf(a), h = rnd(18, 34), w = h * rnd(0.9f, 1.3f);
        glColor3f(0.36f, 0.45f, 0.55f); cone(x, -1, z, w, h);
        glColor3f(0.96f, 0.97f, 1.0f);  cone(x, -1 + h * 0.66f, z, w * 0.35f, h * 0.35f);
    }
}

/* мельница, утки и облака двигаются */
static void drawFarmLife(void) {
    float mx = away(-20), mz = away(-22);
    glPushMatrix();
    glTranslatef(mx, 0, mz); glRotatef(35, 0, 1, 0);
    glColor3f(0.90f, 0.84f, 0.70f); cone(0, 0, 0, 2.2f, 9);
    box(0, 2.0f, 0, 2.2f, 4.0f, 2.2f);
    glColor3f(0.6f, 0.2f, 0.12f); pyramid(0, 6.0f, 0, 1.1f, 1.4f);
    glColor3f(0.9f, 0.84f, 0.7f); box(0, 5.0f, 0, 1.5f, 2.2f, 1.5f);
    glTranslatef(0, 5.6f, 1.3f); glRotatef(total * 35, 0, 0, 1);
    for (int i = 0; i < 4; i++) {
        glRotatef(90, 0, 0, 1);
        glColor3f(0.4f, 0.26f, 0.12f); box(0, 2.0f, 0, 0.14f, 4.0f, 0.1f);
        glColor3f(0.97f, 0.95f, 0.88f); box(0.45f, 2.4f, 0, 0.75f, 2.8f, 0.05f);
    }
    glPopMatrix();

    for (int i = 0; i < 4; i++) {                             /* утки плавают кругами */
        float a = total * 0.25f + i * 1.6f;
        glPushMatrix();
        glTranslatef(pondX() + (2.2f + 0.4f * i) * cosf(a), 0.03f * sinf(total * 3 + i), pondZ() + (1.4f + 0.3f * i) * sinf(a));
        glRotatef(-a * 180 / PI - 90, 0, 1, 0);
        glColor3f(1, 1, i % 2 ? 0.45f : 0.95f);
        ball(0, 0.2f, 0, 0.42f, 0.23f, 0.27f);
        ball(0.3f, 0.52f, 0, 0.17f, 0.17f, 0.17f);
        glColor3f(1, 0.55f, 0.05f); box(0.5f, 0.5f, 0, 0.18f, 0.07f, 0.13f);
        glPopMatrix();
    }
    glColor3f(1, 1, 1);
    for (int i = 0; i < 14 && !casting; i++) {                /* облака */
        float a = i * 2 * PI / 14 + total * 0.008f, r = 78 + (i % 3) * 8, y = 24 + (i % 4) * 3;
        float x = r * cosf(a), z = r * sinf(a);
        ball(x, y, z, 5, 2, 3.5f);
        ball(x + 3, y + 1, z + 1, 3.5f, 2.3f, 3);
        ball(x - 3.5f, y - 0.2f, z - 1, 3, 1.5f, 2.5f);
    }
}

/* Настоящие тени: модели «расплющиваются» на землю вдоль лучей солнца.
   Трафарет отмечает затенённые точки, поэтому тени не темнеют друг на друге. */
static void sunShadows(void) {
    GLint bits = 0;
    glGetIntegerv(GL_STENCIL_BITS, &bits);
    if (!cfg[C_SHADOW] || !bits) return;
    static const float flat[16] = {1,0,0,0,  0.4f,0,-0.3f,0,  0,0,1,0,  0,0.014f,0,1};
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glPushMatrix();
    glMultMatrixf(flat);
    glCallList(sphere + 5);
    if (cfg[C_SCENE]) {
        glCallList(sphere + 6);
        casting = 1; drawFarmLife(); casting = 0;
    }
    glPopMatrix();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glColor4f(0.0f, 0.05f, 0.10f, 0.32f);
    glBegin(GL_QUADS);
    glVertex3f(-90, 0.014f, -90); glVertex3f(-90, 0.014f, 90);
    glVertex3f(90, 0.014f, 90); glVertex3f(90, 0.014f, -90);
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glDepthMask(GL_TRUE);
    glDisable(GL_STENCIL_TEST);
}

static void buildModels(void) {
    buildSnakeTexture();
    if (!sphere) sphere = glGenLists(7);
    grass = sphere + 1;
    srand(7);                                                /* пейзаж всегда одинаковый */
    glNewList(sphere, GL_COMPILE);
    for (int i = 0; i < 10; i++) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 16; j++) {
            float a = j * 2 * PI / 16;
            for (int k = 0; k < 2; k++) {
                float b = -PI / 2 + PI * (i + k) / 10;
                float x = cosf(b) * cosf(a), y = sinf(b), z = -cosf(b) * sinf(a);
                glNormal3f(x, y, z);
                glVertex3f(x, y, z);
            }
        }
        glEnd();
    }
    glEndList();

    glNewList(grass, GL_COMPILE);
    ground();
    glEndList();

    glNewList(sphere + 5, GL_COMPILE);
    srand(5);
    fence();
    glEndList();

    static const int count[4] = {0, 2500, 6500, 13000};
    glNewList(sphere + 2, GL_COMPILE);
    tufts(count[cfg[C_GRASS]]);
    glEndList();

    glNewList(sphere + 3, GL_COMPILE);
    meadowFlowers();
    glEndList();

    glNewList(sphere + 4, GL_COMPILE);
    srand(11);
    farm();
    glEndList();

    casting = 1;                                             /* те же дома и деревья, только для теней */
    glNewList(sphere + 6, GL_COMPILE);
    srand(11);
    farm();
    glEndList();
    casting = 0;
}

/* бабочки и пчёлы */
static void drawLife(void) {
    glDisable(GL_LIGHTING);
    for (int i = 0; i < 10; i++) {                           /* бабочки */
        float side = i % 2 ? 1.0f : -1.0f, t = total * (0.5f + i * 0.03f) + i * 1.7f;
        float x = side * (edgeE() + 1.6f + 1.3f * sinf(t)), z = -10 + i * 2.0f + 1.5f * cosf(t * 0.7f);
        float y = 0.9f + 0.4f * sinf(t * 2.3f), flap = sinf(total * 14 + i);
        float wy = 0.24f * flap, ww = 0.34f * sqrtf(1 - 0.5f * flap * flap);
        if (i % 3 == 0) glColor3f(1, 0.55f, 0.05f);
        else if (i % 3 == 1) glColor3f(1, 0.9f, 0.2f);
        else glColor3f(0.9f, 0.4f, 0.9f);
        glBegin(GL_TRIANGLES);
        for (int s = -1; s <= 1; s += 2) {
            glVertex3f(x, y, z); glVertex3f(x + ww * s, y + wy, z - 0.22f);
            glVertex3f(x + ww * 0.8f * s, y + wy, z + 0.18f);
        }
        glEnd();
        glColor3f(0.1f, 0.08f, 0.05f);
        box(x, y, z, 0.05f, 0.05f, 0.3f);
    }
    glEnable(GL_LIGHTING);
    for (int i = 0; i < 7; i++) {                            /* пчёлы */
        float t = total * 2 + i * 2.1f;
        float x = -9 + i * 3.0f + 0.7f * sinf(t * 1.3f), z = -edgeE() - 1.6f + 0.6f * cosf(t);
        float y = 0.8f + 0.2f * sinf(t * 3);
        glColor3f(1, 0.8f, 0.05f);
        ball(x, y, z, 0.14f, 0.11f, 0.11f);
        glColor3f(0.08f, 0.08f, 0.08f);
        ball(x + 0.02f, y, z, 0.04f, 0.118f, 0.118f);
        ball(x + 0.15f, y, z, 0.07f, 0.07f, 0.07f);
        glColor3f(0.85f, 0.95f, 1);
        ball(x, y + 0.13f + 0.04f * sinf(total * 40), z, 0.07f, 0.015f, 0.13f);
    }
}

static float wx(float x) { return x - boardN / 2.0f + 0.5f; }

