// ---------------------------------------------------------------------------
//  A D D I C T I O N   --   readable reference implementation ("the peak behind the curtain")
//
//  This is the de-obfuscated twin of src/main.cpp. Same program, same output,
//  written the way you would actually write it. src/kernel.cpp is the dense
//  rewrite of this file; tools/shape.py pours the kernel's token stream into
//  the letterforms of the word ADDICTION to produce src/main.cpp.
//
//  Build: g++ -O2 doc/readable.cpp -o readable $(pkg-config --cflags --libs sdl2) -lGL -lm
// ---------------------------------------------------------------------------

#include <SDL2/SDL.h>
#include <GL/gl.h>
#include <cmath>

// --- Stroke font -----------------------------------------------------------
// Glyphs live on a 5-wide x 6-tall lattice: x in [0,4], y in [0,5], y is up.
// A glyph is a list of polylines. Each point is two digit characters "xy";
// a '|' starts a new polyline (pen up). Advance width is derived from the
// largest x actually used, so narrow glyphs kern themselves.
//
// Note the two odd encoding choices, here and in the poem below: pen-up is
// '|' and the space between words is '_', because no string literal in this
// program may contain a real space. A space would survive into src/main.cpp
// as a blank cell and punch a visible hole in one of the letterforms.

static const char *FONT_AZ[26] = {
    /* A */ "000415354440|0242",
    /* B */ "000535443303|3342413000",
    /* C */ "451504011040",
    /* D */ "00053544413000",
    /* E */ "45050040|0333",
    /* F */ "450500|0333",
    /* G */ "451504011030414222",
    /* H */ "0005|4045|0343",
    /* I */ "0040|2025|0545",
    /* J */ "4541301001",
    /* K */ "0005|4502|1340",
    /* L */ "050040",
    /* M */ "0005234540",
    /* N */ "00054045",
    /* O */ "103041443515040110",
    /* P */ "000535443303",
    /* Q */ "103041443515040110|3140",
    /* R */ "000535443303|2340",
    /* S */ "4515040342413000",
    /* T */ "0545|2520",
    /* U */ "050110304145",
    /* V */ "052045",
    /* W */ "0510233045",
    /* X */ "0045|0540",
    /* Y */ "052345|2320",
    /* Z */ "05450040",
};

static const char *FONT_09[10] = {
    /* 0 */ "103041443515040110|0144",
    /* 1 */ "042520|0040",
    /* 2 */ "041535440040",
    /* 3 */ "0545234241301001",
    /* 4 */ "30350242",
    /* 5 */ "4505033342413000",
    /* 6 */ "45150401103041423303",
    /* 7 */ "054510",
    /* 8 */ "13041535443313|1302011030414233",
    /* 9 */ "10304144351504031242",
};

// Returns the polyline data for a character, or "" for blanks.
static const char *glyph(char c)
{
    if (c >= 'A' && c <= 'Z') return FONT_AZ[c - 'A'];
    if (c >= '0' && c <= '9') return FONT_09[c - '0'];
    switch (c) {
        case '?':  return "0415354422|2120";
        case '!':  return "2522|2120";
        case '.':  return "1020";
        case '-':  return "1232";
        case '\'': return "2514";
        default:   return "";          // space and anything unmapped
    }
}

// --- Geometry ---

// One stroke of a letter, extruded into a solid box: a rectangle of thickness
// `th` swept from z = 0 back to z = -dp. Faces are shaded by hand (front
// brightest, back darkest) so we never have to configure a light.
static void beam(float ax, float ay, float bx, float by,
                 float th, float dp, float r, float g, float b)
{
    float dx = bx - ax, dy = by - ay;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1e-6f) { dx = 1.0f; dy = 0.0f; len = 1.0f; }
    dx /= len; dy /= len;

    // Overshoot each end by half a thickness so corners join without gaps.
    ax -= dx * th * 0.5f; ay -= dy * th * 0.5f;
    bx += dx * th * 0.5f; by += dy * th * 0.5f;

    float px = -dy * th * 0.5f, py = dx * th * 0.5f;   // perpendicular offset

    // Four corners of the face, then the same four pushed back in z.
    float x[4] = { ax + px, bx + px, bx - px, ax - px };
    float y[4] = { ay + py, by + py, by - py, ay - py };

    glBegin(GL_QUADS);

    glColor3f(r, g, b);                                        // front
    for (int i = 0; i < 4; i++) glVertex3f(x[i], y[i], 0.0f);

    glColor3f(r * 0.28f, g * 0.28f, b * 0.28f);                // back
    for (int i = 3; i >= 0; i--) glVertex3f(x[i], y[i], -dp);

    for (int i = 0; i < 4; i++) {                              // four sides
        int j = (i + 1) & 3;
        float s = (i & 1) ? 0.45f : 0.72f;
        glColor3f(r * s, g * s, b * s);
        glVertex3f(x[i], y[i], 0.0f);
        glVertex3f(x[j], y[j], 0.0f);
        glVertex3f(x[j], y[j], -dp);
        glVertex3f(x[i], y[i], -dp);
    }

    glEnd();
}

// Draws one character with its lower-left at the origin; returns its advance.
static float character(char c, float th, float dp, float r, float g, float b)
{
    const char *p = glyph(c);
    float widest = 0.0f;

    while (*p) {
        if (*p == '|') { p++; continue; }                 // pen up
        float ax = p[0] - '0', ay = p[1] - '0';
        if (ax > widest) widest = ax;
        p += 2;
        while (*p && *p != '|') {                         // continue polyline
            float bx = p[0] - '0', by = p[1] - '0';
            if (bx > widest) widest = bx;
            beam(ax, ay, bx, by, th, dp, r, g, b);
            ax = bx; ay = by;
            p += 2;
        }
    }
    return (c == '_') ? 3.0f : widest + 2.0f;             // 1 lattice unit gap
}

// Width of a string in lattice units. The advance of a glyph depends only on
// the largest x coordinate in its data, so we scan the x digits (every other
// character, restarting the phase at each pen-up).
static float measure(const char *s)
{
    float w = 0.0f;
    for (; *s; s++) {
        float widest = 0.0f;
        int phase = 0;
        for (const char *q = glyph(*s); *q; q++) {
            if (*q == '|') { phase = 0; continue; }
            if (phase == 0 && (float)(*q - '0') > widest) widest = *q - '0';
            phase ^= 1;
        }
        w += (*s == '_') ? 3.0f : widest + 2.0f;
    }
    return w;
}

// Draws a string centred on x = 0, sitting on y = 0.
static void text(const char *s, float th, float dp, float r, float g, float b)
{
    glPushMatrix();
    glTranslatef(-measure(s) * 0.5f, 0.0f, 0.0f);
    for (; *s; s++) {
        float adv = character(*s, th, dp, r, g, b);
        glTranslatef(adv, 0.0f, 0.0f);
    }
    glPopMatrix();
}

// --- The poem ---

// Read in order, these are the lines that fly down the middle of the tunnel.
static const char *POEM[] = {
    "JUST_ONE_MORE",
    "THE_FEED_HAS_NO_FLOOR",
    "THE_THUMB_REMEMBERS",
    "WHAT_THE_MIND_FORGOT",
    "THEY_SELL_YOUR_HOURS",
    "BY_THE_MILLISECOND",
    "A_STREAK_IS_A_LEASH",
    "WITH_A_FRIENDLY_NAME",
    "THE_RED_DOT_KNOWS",
    "WHERE_YOU_SLEEP",
    "YOU_ARE_NOT_SCROLLING",
    "YOU_ARE_BEING_SCROLLED",
    "THE_FLOOR_WAS_NEVER_BUILT",
    "NO_END_NO_END_NO_END",
    "JUST_ONE_MORE",
};

// Scattered on the walls of the tunnel: the actual language of dark patterns.
static const char *NOISE[] = {
    "MAYBE_LATER",
    "SKIP_FOR_NOW",
    "ONLY_2_LEFT",
    "ARE_YOU_STILL_THERE?",
    "5_MINUTES",
    "PULL_TO_REFRESH",
    "NO_THANKS_I_HATE_SAVING",
    "ACCEPT_ALL",
    "REMIND_ME_LATER",
    "STREAK_LOST",
    "SOMEONE_VIEWED_YOU",
    "DON'T_MISS_OUT",
    "LIMITED_TIME",
    "UNLOCK_NOW",
    "TURN_ON_NOTIFICATIONS",
    "YOU'VE_BEEN_AWAY",
    "JUST_ONE_MORE",
};

static const int POEM_N  = (int)(sizeof(POEM)  / sizeof(POEM[0]));
static const int NOISE_N = (int)(sizeof(NOISE) / sizeof(NOISE[0]));

// Deterministic hash -> [0,1). Same slot always gets the same placement, so
// the tunnel is stable no matter when you look at it.
static float hash(int i, int k)
{
    unsigned n = (unsigned)(i * 73856093) ^ (unsigned)(k * 19349663);
    n = (n << 13) ^ n;
    n = n * (n * n * 15731u + 789221u) + 1376312589u;
    return (float)(n & 0x7fffffffu) / 2147483648.0f;
}

// --- Main ---

static const float POEM_GAP  = 26.0f;   // world units between poem lines
static const float NOISE_GAP = 7.0f;    // ...and between wall fragments
static const int   DRAW_AHEAD = 9;      // slots kept alive in front of camera

int main(int, char **)
{
    SDL_Init(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window *win = SDL_CreateWindow(
        "ADDICTION",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GL_CreateContext(win);
    SDL_GL_SetSwapInterval(1);

    // No face culling: beams are built from a swept rectangle whose winding
    // flips with stroke direction, so every quad has to stay visible.
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_FOG);

    float bg[4] = { 0.02f, 0.02f, 0.045f, 1.0f };
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, bg);
    glFogf(GL_FOG_DENSITY, 0.0135f);
    glClearColor(bg[0], bg[1], bg[2], 1.0f);

    float camZ = 0.0f;
    bool running = true;
    unsigned last = SDL_GetTicks();

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN &&
                (e.key.keysym.sym == SDLK_ESCAPE || e.key.keysym.sym == SDLK_q))
                running = false;
        }

        unsigned now = SDL_GetTicks();
        float dt = (now - last) / 1000.0f;
        if (dt > 0.1f) dt = 0.1f;                 // don't lurch after a stall
        last = now;
        float t = now / 1000.0f;

        // The feed never travels at a constant speed. It surges, it slows,
        // it surges again it is a variable reward schedule you can feel.
        float speed = 11.0f + 5.5f * std::sin(t * 0.31f)
                            + 2.0f * std::sin(t * 1.7f);
        camZ -= speed * dt;

        int w, h;
        SDL_GL_GetDrawableSize(win, &w, &h);
        glViewport(0, 0, w, h);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float aspect = (h > 0) ? (float)w / (float)h : 1.0f;
        float near_ = 0.25f, top = near_ * 0.577f;
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glFrustum(-top * aspect, top * aspect, -top, top, near_, 220.0f);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glRotatef(2.5f * std::sin(t * 0.23f), 0.0f, 0.0f, 1.0f);   // slow roll
        glTranslatef(0.0f, 0.0f, -camZ);

        // ---- wall fragments: the dark patterns, drifting past ----
        int nbase = (int)std::floor(-camZ / NOISE_GAP);
        for (int i = -1; i < DRAW_AHEAD * 4; i++) {
            int slot = nbase + i;
            if (slot < 0) continue;
            float z = -(float)slot * NOISE_GAP;
            float ang = hash(slot, 1) * 6.2831853f;
            float rad = 9.0f + hash(slot, 2) * 7.0f;
            float pulse = 0.55f + 0.45f * std::sin(t * 3.0f + slot);

            glPushMatrix();
            glTranslatef(std::cos(ang) * rad, std::sin(ang) * rad, z);
            glRotatef((hash(slot, 3) - 0.5f) * 50.0f, 0.0f, 1.0f, 0.0f);
            glScalef(0.10f, 0.10f, 0.10f);
            text(NOISE[slot % NOISE_N], 0.55f, 1.1f,
                 0.75f * pulse, 0.10f * pulse, 0.16f * pulse);
            glPopMatrix();
        }

        // ---- the poem itself, straight down the barrel ----
        int pbase = (int)std::floor(-camZ / POEM_GAP);
        for (int i = -1; i < DRAW_AHEAD; i++) {
            int slot = pbase + i;
            if (slot < 0) continue;
            float z = -(float)slot * POEM_GAP;
            float sway = 0.6f * std::sin(t * 0.7f + slot * 1.3f);

            glPushMatrix();
            glTranslatef(0.0f, sway, z);
            glScalef(0.16f, 0.16f, 0.16f);
            text(POEM[slot % POEM_N], 0.6f, 1.4f, 0.85f, 0.90f, 0.98f);
            glPopMatrix();
        }

        SDL_GL_SwapWindow(win);
    }

    SDL_Quit();
    return 0;
}
