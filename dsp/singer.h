/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - one person. He reads his own level tone at the wanted pitch and gives it its own wobble back, begins and binds like a real singer did (voices.bin),
 * breathes, and has a mouth that opens. Learnt in tools/voices/choir5.py and short.py: no made-up vibrato, no roughness, no trembling. */
#pragma once
#include "voices.h"
namespace gh
{
struct Slow { float p[4] = {}, u = 0, step = .01f; void init(Rng &r, float every) { for (auto &x : p) x = r.gauss(); u = r.uni(); step = DT / every; } float next(Rng &r) { if ((u += step) >= 1) { u -= 1; p[0] = p[1]; p[1] = p[2]; p[2] = p[3]; p[3] = r.gauss(); } return p[1] + .5f * u * (p[2] - p[0] + u * (2 * p[0] - 5 * p[1] + 4 * p[2] - p[3] + u * (3 * (p[1] - p[2]) + p[3] - p[0]))); } };
struct Biquad { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x = 0, y = 0; float run(float v) { const float o = b0 * v + x; x = b1 * v - a1 * o + y; y = b2 * v - a2 * o; return o; } void clear() { x = y = 0; }
    void pass(float f, float sr, bool high) { const float w = 2 * PI * f / sr, c = std::cos(w), al = std::sin(w) * .70710678f, n = 1 / (1 + al), q = high ? (1 + c) / 2 : (1 - c) / 2; b0 = b2 = q * n; b1 = (high ? -2 : 2) * q * n; a1 = -2 * c * n; a2 = (1 - al) * n; }
    void shelf(float f, float sr, float db) { const float a = std::pow(10.f, db / 40), w = 2 * PI * f / sr, c = std::cos(w), q = std::sin(w) * .70710678f * 2 * std::sqrt(a), n = 1 / ((a + 1) - (a - 1) * c + q); b0 = a * ((a + 1) + (a - 1) * c + q) * n; b1 = -2 * a * ((a - 1) + (a + 1) * c) * n; b2 = a * ((a + 1) + (a - 1) * c - q) * n; a1 = 2 * ((a - 1) - (a + 1) * c) * n; a2 = ((a + 1) - (a - 1) * c - q) * n; } };
/* what the conductor wants of everybody, the same for one line */
struct Wish { float open = .5f, dyn = .6f, bend = 0, push = 0; };
/* how the choir holds together. Measured against 1.3: half the beating, no tone louder than its neighbour */
constexpr float OWN = .5f, WAN = .5f, VIB = .6f, STR = .6f;      /* what is left of everybody's own pitch, wandering, vibrato and strength */
constexpr float LOOSE = .08f, LOCK = .05f;                       /* so far off the common swing one may be (turns), so many seconds it takes to get back */
constexpr float TOGETHER = .5f, WOMEN = .53f, ROUGHLY = 9;       /* how much voices add up beyond chance; women beside men, for the first guess of the loudness; the price of an unclean recording */
constexpr float BLOOM = .15f, QUICK = 3, LETGO = 1, FADE = .32f, HOLDS = .11f, NEAR = 5.5f;                         /* the melody: less swelling, a quicker beginning; how long a key that is let go takes to die away; so many seconds a gap between two keys may last and is still bound; a leap wider than this only slides when the keys overlap */
constexpr float EAR = .03f, EARS = .10f, HAND = .04f, EASY = .004f, LEAST = .65f, MOST = 1.5f, REF = .009f, CHORD = .53f;      /* the ear for a line and for the chord (seconds), its hand: quick while a tone begins, then easy, or it irons all life out of a held one; what it aims at */
constexpr float APART = .10f, DIM = 3, DIMS = .4f, DIMMEST = 7, NEARLY = .25f, HASTE = 1.3f, SHARP = .012f, PATIENT = 1.3f, LIFT = .7f, PACE = 1.12f, UNDER = .95f, SETTLE = .30f;      /* bound: how far apart (seconds) they leave; how much softer (dB, and dB for every semitone) each one is on the way; when he listens for the others again; how fast the melody goes to the next tone and the chord under it, 1 = as recorded */
constexpr float MENBELOW = .53f;                                   /* RISE open: so strong the men are an octave below a melody of the women */
constexpr float SEND = .40f;                                      /* so much of a melody goes into the hall */
constexpr float AIR1 = 7, AIR2 = 9, AIR3 = 1.5f;                 /* CLEAR: from 1650, 4600 and 330 Hz on */
constexpr float HIGH = .40f, VIBW = .60f, SHAKE = .17f;
struct Habit { float press = .5f, bloom = 4, life = 1, binding = 1, late = 1, quick = 1; };      /* PRESS, SWELL, LIFE */
struct Person
{
    enum Mode { GONE, WAITS, SINGS, ENDS, BREATHES, BRIEF };
    const Tank *tank = nullptr; const Seat *seat = nullptr; Rng r {1}; int mode = GONE, line = -1; bool ground = false; float level = 0, wantLevel = 0;      /* level: how much of him is wanted (MEN, WOMEN ...) */
    void prepare(const Tank *t, const Seat *s, uint32_t n) { *this = Person(); tank = t; seat = s; r = Rng(n * 131 + 7); me = r.gauss() * .024f; own = r.gauss() * .13f; loose = r.gauss(); will = .72f + .28f * r.uni(); wander.init(r, .9f); strength.init(r, .45f); opening.init(r, 1.f); force.init(r, .8f); opNote = r.gauss(); std::memset(past, 0, sizeof past); hp[0].pass(150, FS, true); hp[1] = hp[0]; lp[0].pass(150, FS, false); lp[1] = lp[0]; }
    bool singing() const { return mode == SINGS || mode == WAITS || mode == BRIEF || mode == BREATHES; }
    bool heard() const { return mode != GONE; }
    float norm = 1, hand = 1, part = 1;
    float spot = 0, goes = 0, walk = 0;      /* where he is heard from; on his way to another place */
    float loud = 0;      /* how strong he sings now, 0..1 */
    /* a new breath. in: seconds until then */
    void begin(float key, float in, const Habit &h, float soft = 0)
    {
        if (mode == SINGS || mode == ENDS || mode == BRIEF) { tail = amp; } to = key; wait = std::max(0.f, in + (me + std::abs(r.gauss()) * .024f) * h.late * h.life); mode = WAITS; softer = soft; again = false; leave = .66f;
    }
    /* Bound to the next tone, the way people do it: nobody waits for the others. Each leaves a little sooner or later, at his own pace, on a way that a singer once went,
       and takes his voice back in between. So the choir melts from one tone into the next. All of them on one common way are a slide guitar. pace: how fast; 0 = he steps there */
    void go(float k, float in, const Habit &h, float pace)
    {
        if (mode == WAITS || mode == BREATHES) { to = k; return; } if (mode != SINGS) { begin(k, in, h); return; }
        gap = k - (key + off); key = to = k; off = -gap; bound = true; if (std::abs(gap) < .05f) { way = nullptr; off = 0; return; }
        if (pace <= 0) { way = nullptr; hurry(); } else {
            const auto &M = tank->move[k > 62]; float best = 1e9f; const int s0 = (int)(r.uni() * (float)M.size()); for (int i = 0; i < 48; ++i) { const auto &m = M[(size_t)(s0 + i * 7) % M.size()]; float c = std::abs(m.iv - gap) * (m.iv * gap > 0 ? 1 : 9) + std::abs(std::log2(m.dur) - std::log2(.9f)) * .7f + 1.5f * r.uni() + .05f * (30 - m.go); if (c < best) c += 5 * astray(m); if (c < best) { best = c; way = &m; } }
            f = way->go; speed = pace * (.85f + .35f * r.uni()); hold = in + APART * r.uni() / std::max(1.f, pace); dim = -std::min(DIM + DIMS * std::abs(gap), DIMMEST); if (locked) meet(); }
        const float far = std::abs(k - toneOf().k); if (far > 3.1f) moveIn = std::max(.01f, hold + (way ? (35 - f) * .01f / speed : 0) + .06f * (r.uni() - .5f));      /* (another recording fits better there: he changes on the way, where he is softest) */
    }
    /* no slide: there at once */
    void hurry() { if (off == 0) return; if (way == nullptr) { gap = -off; f = 20; } speed = 6; hold = 0; dim = 0; }
    /* some start out, turn back and try again: that sounds as if the voice did not know where to go. 0 = straight there, and in time */
    static float astray(const Move &m) { float back = 0, half = 60; for (int i = 16; i < 60; ++i) { back += std::max(0.f, (float)(m.c[i] - m.c[i + 1]) / 60 - .02f); if (half > 59 && m.c[i] > 30) half = (float)i; } return back + std::max(0.f, half - m.go - 14) * .1f; }
    static float at90(const int8_t *c, float x) { x = std::clamp(x, 0.f, 88.99f); const int i = (int)x; return (c[i] + (c[i + 1] - c[i]) * (x - (float)i)) / 60; }
    /* how much of the way is done at f (hundredths of a second of the recording), and how far that is from the new tone */
    float reached(float g) const { const float z = smo((g - 24) / 22), m = way ? smo((g - 14) / 9) * (1 - smo((g - 56) / 14)) : 0; end9 = smo((g - 40) / 10); return m * (way ? at90(way->c, g) : 0) + (1 - m) * (g > 14 && g < 70 ? z : g < 35 ? 0.f : 1.f); }
    float missing(float x) const { const float small = std::min(1.f, 3 / std::abs(gap)); return x < 0 ? gap * (x * small - 1) : gap * (x - 1) * (1 + (small - 1) * (x > 1 ? 1 : end9)); }      /* (what a voice misses the tone by does not grow with the leap) */
    mutable float end9 = 0;
    /* He leaves just so that he arrives in the swing of the others: people who listen to each other do. Otherwise the choir would be loose for a quarter of a second after every step, and thin */
    void meet()
    {
        const double hz = 440 * std::exp2((key - 69) / 12.), df = hz * (std::exp2(-gap / 12.) - 1); if (std::abs(df) < 1) return; double turns = df * (hold - behind * DT); const float to = way ? 74 : 48, d = 1; for (float g = f + .5f * d; g < to; g += d) turns += hz * (std::exp2(missing(reached(g)) / 12.) - 1) * d * .01 / speed;
        turns -= std::round(turns); double by = -turns / df; const double T = 1 / std::abs(df); if (hold + by < 0) by += T; hold += (float)std::clamp(by, -.07, .07);
    }
    float behind = 0;
    /* one step on this way. Gives how much softer he is there */
    float walkOn()
    {
        if (off == 0 && way == nullptr) return 0; if ((hold -= DT) > 0) return 0; f += DT * 100 * speed; const float x = reached(f); off = missing(x);
        if (f > 74 || (way == nullptr && f > 48)) { way = nullptr; off = 0; } const float c = std::clamp(x, 0.f, 1.f); return dim * 4 * c * (1 - c);
    }
    bool arriving() const { return off == 0 || std::abs(off) < NEARLY; }
    const Move *way = nullptr; float gap = 0, hold = 0, dim = 0, here = 9, back = 1;      /* back: so much he takes himself back just now */
    float leave = .66f;      /* how fast he lets go of the last tone when he goes to another line: in a chord one sooner, one later, so that the old and the new one flow into each other */
    float full = 1;      /* how loud he is once he has settled */
    float off = 0, now = 48;
    bool letsGo() const { return tail > .01f; }
    bool leaves() const { return mode == ENDS || mode == GONE; }
    void end(float in, float slow = 1) { if (mode == WAITS && (wait > .03f || tail > .012f)) { mode = GONE; return; } if (mode == BREATHES) { mode = GONE; return; } if (mode == SINGS || mode == WAITS) { if (mode == WAITS) { start(); if (again) return; /* a short tone ends by itself */ } mode = ENDS; since = -std::max(0.f, in + .02f + r.gauss() * .03f); fall = (.20f + .12f * r.uni()) * slow; } }
    void brief(float key, float in, float len, float st, const Habit &h)
    {
        if (mode == SINGS || mode == ENDS || mode == BRIEF) tail = amp;
        const bool wom = seat->wom; float best = 1e9f; for (auto &q : tank->brief) if (q.wom == wom) { const float c = std::abs(std::log2(q.len / len)) * 2.2f + std::abs(q.k - key) * .06f + (q.loud != (st > .6f) ? .5f : 0) + 1.3f * r.uni(); if (c < best) { best = c; shape = &q; } }
        stretch = std::clamp(len * std::exp(.16f * r.gauss()) / shape->len, .7f, 2.4f); force9 = std::clamp(st + .05f * r.gauss(), 0.f, 1.f); to = key; wait = std::max(0.f, in + (.7f * me + r.gauss() * .02f) * h.life); mode = WAITS; again = true; opNote = r.gauss();
    }
    void quiet() { mode = GONE; amp = tail = loud = 0; }
    /* Where his ground tone is in its swing, in turns. Singers in a good choir lock into each other: each keeps near the swing of his line,
       a little off and always moving. Left to chance they would lift each other up or put each other out, another loudness with every tone, and the overtones would fight */
    double swing() const { const Tone &q = alt >= 0 && u > .5f && !same ? tank->singer[(size_t)seat->singer].t[(size_t)alt] : toneOf(); return q.at9(alt >= 0 && u > .5f && !same ? altPos : pos) + mouthTurn; }
    double lead = 0; bool locked = false; float mouthTurn = 0, loose = 0;
    /* Q more samples of him, added nowhere: he gives them out, without his place in the room. false: nothing heard */
    bool run(float *o, const Wish &w, const Habit &h, float lowShare)
    {
        level = fresh ? wantLevel : level + (wantLevel - level) * .02f; float A = -90, K = to, op = 0, dy = 0, pr = 0, target = 0; const bool wom = seat->wom; tail *= mode == WAITS ? leave : .86f; if (tail < 1e-5f) tail = 0;
        if (mode == WAITS) { /* who still sounds from before lets that go first, at its own pitch: carried over to the new one it would smack */ if ((wait -= DT) <= 0 && tail < .0015f) { tail = amp = 0; start(); } else if (tail == 0 && amp == 0) return flush(o); }
        if (mode == BREATHES) { if ((wait -= DT) <= 0) { softer = -3; again = false; start(); air = 7 + 5 * r.uni(); } else if (amp == 0) return flush(o); }
        if (mode == GONE) { loud = 0; if (amp == 0 && tail == 0) return flush(o); }
        const float wa = wander.next(r), sg = strength.next(r), on = opening.next(r), fo = force.next(r); const bool low = key < 49.5f;
        if (mode == SINGS || mode == ENDS) {
            t += DT; age += DT; if (mode == ENDS) since += DT;
            const float less = walkOn(); back = std::pow(10.f, less * .05f); here = arriving() ? here + DT : 0; K = key + off; now = K; if (moveIn > 0 && (moveIn -= DT) <= 0 && mode == SINGS) pick(key, true);
            const float fr = t * 100, ed = std::clamp(1 - (fr - 10) / 20, 0.f, 1.f); if (ed > 0) K += at(first->p, 90, fr, 1 / 30.f) * .5f * ed;
            A = at(first->l, 90, fr * 1.25f * h.quick, 1 / 3.f) * std::clamp(1 - (fr * h.quick - 60) / 30, 0.f, 1.f) ; const float shy = softer * std::exp(-t / 1.5f); A += shy;      /* who comes in later begins softly, but with the same colour as the others */ 
            const float bl = h.bloom * (low ? .5f : 1.f) * (bound ? .30f : 1.f); A -= bl * std::exp(-age / bloomT) * (bound ? std::min(1.f, age / .1f) : 1.f); A += less; A += STR * sg * (ground ? .05f : low ? .3f : .7f) * h.life; K += (ground ? 0 : OWN * own * (low ? .4f : apart(key))) * h.life + WAN * wa * (low ? .022f : .045f * (.45f + .55f * apart(key))) * (ground ? .15f : 1.f) * h.life; target = smo((t - .0365f) / .034f);      /* nobody begins with a step: that would be a click */
            if (mode == ENDS && since > 0) { K -= .3f * smo(since / .3f); target *= 1 - smo(since / fall); if (since >= fall) mode = GONE; }
            else if (mode == SINGS && (ground && gone == 0 ? air : air -= DT) < 0) { gone += DT; target *= 1 - smo(gone / .28f); if (gone >= .28f) { mode = BREATHES; wait = .16f + .20f * r.uni(); gone = 0; } } else gone = 0;
            dy = std::clamp(w.dyn + w.push * .3f + .05f * fo, 0.f, 1.f); pr = h.press * will * smo((dy - .60f) / .32f); op = std::clamp(w.open + .07f * opNote + .05f * on + .22f * pr, 0.f, 1.f); const float q = dy * std::clamp(1 + std::clamp(A - shy, -12.f, 0.f) / 14, 0.f, 1.f); full = std::pow(10.f, (dy - 1) * .55f); mix(q, pr, op); A += (dy - 1) * 11; }
        else if (mode == BRIEF) {
            t += DT; const float fr = t * 100, u = fr < (float)(shape->peak - shape->from) ? fr + (float)shape->from : (float)shape->peak + (fr - (float)(shape->peak - shape->from)) / stretch; const float n = (float)shape->n - 1; A = u >= n ? .5f * shape->l[shape->n - 1] - (u - n) * 14 * stretch : at(shape->l, shape->n, u, .5f); if (fr < 3) A -= 16 * (1 - fr / 3); K = key + own * .7f * (ground ? 0 : 1) + .06f * opNote + at(shape->p, shape->n, std::min(u, n), 1 / 40.f) * (ground ? .25f : low ? .45f : .65f); now = K; target = 1; if (A < -58) { mode = GONE; target = 0; }
            dy = force9; const float q = dy * std::clamp(1 + std::clamp(A, -14.f, 0.f) / 20, 0.f, 1.f); op = std::clamp(w.open + .05f * opNote + .10f * std::clamp(1 + A / 14, -1.f, 0.f), 0.f, 1.f); mix(q, 0, op); A += (dy - 1) * 13; }
        const float a1 = target > 0 ? std::pow(10.f, A * .05f) * target : 0; float goal = std::max(a1, tail); if (goal < 1e-5f) goal = 0; loud = goal * level;
        K += w.bend; if (mode == GONE || mode == WAITS || mode == BREATHES) K = now + w.bend;
        if (locked && mode == SINGS && arriving()) { const double hz = 440 * std::exp2((K - 69) / 12.); double e = swing() - lead - LOOSE * h.life * (.8f * loose + .7f * wa); e -= std::round(e); const float reach = .16f + SETTLE * std::max(0.f, 1 - std::min(here, age) / .6f); if (t < .0372f && alt < 0) { const double P = FS / (440 * std::exp2((toneOf().k - 69) / 12.)); pos -= e * P; if (pos < 14) pos += P; e = 0; }      /* (still silent: he takes the right place at once) */ K -= std::clamp((float)(17.312 * e / (LOCK * hz)), -reach, reach); }
        voice(K, VIB * (wom ? VIBW * h.life : (ground ? .08f : low ? .24f : .68f) * h.life), goal); amp = goal; throat(o, lowShare); return true;
    }
    float key = 48;
private:
    static float at(const int8_t *c, int n, float x, float s) { if (x <= 0) return c[0] * s; if (x >= (float)n - 1) return c[n - 1] * s; const int i = (int)x; return (c[i] + (c[i + 1] - c[i]) * (x - (float)i)) * s; }
    void start()
    {
        key = to; off = 0; way = nullptr; here = 9; back = 1; now = key; moveIn = 0; due = 0; t = again ? 0 : .03f; age = 0; bound = false; gone = 0; if (again) { mode = BRIEF; } else { mode = SINGS; first = &tank->begin[seat->wom][(size_t)(r.uni() * (float)tank->begin[seat->wom].size()) % tank->begin[seat->wom].size()]; bloomT = .30f + .25f * r.uni(); opNote = r.gauss(); air = 6.5f + 5 * r.uni(); }
        pick(key, amp > 1e-4f || tail > 1e-4f);
    }
    const Tone &toneOf() const { return tank->singer[(size_t)seat->singer].t[(size_t)tone]; }
    void pick(float k, bool cross)
    {
        const auto &T = tank->singer[(size_t)seat->singer].t; const bool hard = pn > .30f; float best = 1e9f; int b = 0; for (int i = 0; i < (int)T.size(); ++i) { const auto &q = T[(size_t)i]; const float c = std::abs(q.k - k) * (q.k >= k ? 1 : 1.35f) + r.uni() * 2.2f + (q.rough ? ROUGHLY : 0) + (q.hard != hard ? 1.6f : 0) + 3.5f * std::max(0.f, q.vib - .22f) * std::max(1.f, std::abs(q.k - k) / 3) * (hard ? .3f : 1.f); if (c < best) { best = c; b = i; } }
        const auto &q = T[(size_t)b]; const float p = 12 + r.uni() * (float)q.n * .4f; if (cross) { alt = b; double e = q.at9(p) - toneOf().at9(pos); e -= std::round(e); const double P = FS / (440 * std::exp2((q.k - 69) / 12.)); altPos = p - e * P; if (altPos < 14) altPos += P; u = 0; xf = 1 / (.10f * FS); same = false; } else { tone = b; pos = p; alt = -1; }
    }
    float dev(const Tone &q, double p) const { const float x = (float)p * (250.f / FS); const int i = (int)x; if (i < 0) return q.dev[0] / 127.f; if (i >= q.nd - 1) return q.dev[q.nd - 1] / 127.f; return (q.dev[i] + (q.dev[i + 1] - q.dev[i]) * (x - (float)i)) / 127.f; }
    float read(const int16_t *x, double p) const { const int i = (int)p; const float z = (float)(p - i) * Tank::PH; const int j = std::min((int)z, Tank::PH - 1); const float w = z - (float)j, *a = &tank->sinc[(size_t)(j * Tank::TAP)], *b = a + Tank::TAP; const int16_t *s = x + i - (Tank::TAP / 2 - 1); float o = 0; for (int t9 = 0; t9 < Tank::TAP; ++t9) o += (float)s[t9] * (a[t9] + w * (b[t9] - a[t9])); return o; }
    /* The higher, the closer together: what makes men below middle C a crowd is only a smear up there */
    static float apart(float k) { return 1 - (1 - HIGH) * smo(55.f, 64.f, k); }
    /* They were recorded as soloists. In a choir nobody shakes wider than the others */
    float tamed(const Tone &t, float g) const { return seat->wom && t.vib > .02f ? std::min(g, g / VIBW * SHAKE / t.vib) : g; }
    void voice(float K, float g, float goal)
    {
        const auto &S = tank->singer[(size_t)seat->singer]; const int16_t *pcm = tank->pcm[seat->wom].data(); const Tone *q = &S.t[(size_t)tone]; float *x = past + NLOW; constexpr float UNIT = 1 / (32767.f * .04f);
        /* near its end he goes on somewhere else in the same tone, in step */
        if (alt < 0) { const double end = q->n - 14 - .13 * FS * 1.35; if (pos > end) { const double P = FS / (440 * std::exp2((q->k - 69) / 12)), span = std::max(1., q->n - 28 - 2.4 * .13 * FS); double p = pos + std::round((14 + r.uni() * span * .45 - pos) / P) * P; while (p < 14) p += P; alt = tone; altPos = p; u = 0; xf = 1 / (.13f * FS); same = true; } }
        const Tone *z = alt >= 0 ? &S.t[(size_t)alt] : nullptr; const float ga9 = tamed(*q, g), gb9 = z ? tamed(*z, g) : 0; const float w = z ? smo(u) : 0; double a = std::exp2((K + ga9 * dev(*q, pos) * (z && same ? 1 - w : 1) + (z && same ? gb9 * w * dev(*z, altPos) : 0) - q->k) / 12), b = z ? same ? a : std::exp2((K + gb9 * dev(*z, altPos) - z->k) / 12) : 0; if (stepA <= 0) stepA = a; if (stepB <= 0 || u == 0) stepB = b;
        const double da = (a - stepA) / Q, db = (b - stepB) / Q; const float ga = (goal - amp) / Q; float am = amp; double ia = stepA, ib = stepB; const int16_t *pa = pcm + q->at, *pb = z ? pcm + z->at : nullptr; const double ea = q->n - 12;
        for (int i = 0; i < Q; ++i) {
            am += ga; ia += da; float v = pos < ea ? read(pa, pos) : 0; pos += ia;
            if (z) { ib += db; const float y = altPos < z->n - 12 ? read(pb, altPos) : 0; altPos += ib; u = std::min(1.f, u + xf); const float c = u * u * (3 - 2 * u), d = 1 - c; v = (d * v + c * y) / std::sqrt(d * d + c * c + (same ? 1.2f : .5f) * d * c); }
            x[i] = v * am * UNIT; }
        stepA = a; stepB = b; if (z && u >= 1) { tone = alt; pos = altPos; stepA = b; alt = -1; stepB = 0; }
    }
    void mix(float q, float pr, float op) { const float q9 = std::pow(q, 1.8f); wd[0] = 1 - q9; wd[1] = q9 * (1 - pr); wd[2] = q9 * pr; wo = op * 5; pn = pr; }
    /* the mouth: one filter, mixed from his eighteen and from two keys, gliding */
    void throat(float *o, float lowShare)
    {
        if (--due <= 0) {
            due = 4; const Seat &s = *seat; const float g = std::clamp((now - (float)s.g0) / 3, 0.f, (float)s.ng - 1), g1 = g - std::floor(g); const int a = (int)g, b = std::min(a + 1, s.ng - 1); int n = 0; alignas(16) float to9[NLOW] = {}; const int m = std::min(4, (int)wo); const float mw = wo - (float)m;
            for (int c = 0; c < 2; ++c) { const int gi = c ? b : a; const float cw = c ? g1 : 1 - g1; if (cw < .004f || (c && a == b)) continue; const int tn = s.taps(gi); n = std::max(n, tn); for (int d = 0; d < 3; ++d) for (int k = 0; k < 2; ++k) { const float w = cw * wd[d] * (k ? mw : 1 - mw); if (w < .001f) continue; const float *h = s.h(gi, d * 6 + m + k); for (int i = 0; i < tn; ++i) to9[i] += w * h[i]; } }
            { const double w9 = 6.283185307179586 * 440 * std::exp2((now - 69) / 12.) / FS; float a9 = 0, b9 = 0; const float cs = (float)std::cos(w9), sn = (float)std::sin(w9); float cr = 1, ci = 0; for (int i = 0; i < n; ++i) { a9 += to9[i] * cr; b9 -= to9[i] * ci; const float z = cr * cs - ci * sn; ci = cr * sn + ci * cs; cr = z; } mouthTurn = std::atan2(b9, a9) / 6.2831853f; }
            taps = std::max(n, last); last = n; const float step = fresh ? 1 : 1 / 16.f; for (int i = 0; i < taps; ++i) dh[i] = (to9[i] - h9[i]) * step; if (fresh) { for (int i = 0; i < taps; ++i) { h9[i] = to9[i]; dh[i] = 0; } fresh = false; } }
        const float *x = past + NLOW; const int T = taps; rest = goalHeard() ? NLOW : rest - Q;
        for (int c = 0; c < Q; c += 16) { for (int i = 0; i < T; ++i) h9[i] += dh[i]; float y[16] = {}; for (int j = 0; j < T; ++j) { const float h = h9[j]; const float *s = x + c - j; for (int i = 0; i < 16; ++i) y[i] += h * s[i]; } std::memcpy(o + c, y, sizeof y); }
        std::memmove(past, past + Q, sizeof(float) * NLOW);
        clean(o);
        /* deep down only one man of a line sings the ground, straight; the others lie above it: many of them there would beat against each other */
        const float lo = smo((51.f - now) / 3.f); if (lo > 0 || lowState > 0) { const float l0 = lowState, dl = (lo - l0) / Q, g0 = groundNow, dg = ((ground ? lowShare : 0.f) - g0) * .08f / Q; for (int i = 0; i < Q; ++i) { const float v = o[i], hi = hp[1].run(hp[0].run(v)), b = lp[1].run(lp[0].run(v)), l = l0 + dl * (float)i; o[i] = v + l * (hi + b * (g0 + dg * (float)i) - v); } lowState = lo; groundNow = g0 + dg * Q; } else for (auto *q : {hp, lp}) { q[0].clear(); q[1].clear(); }
    }
    /* what the microphone heard below his tone (the room, his breath, the floor) stays out: many of them together made the high voices muddy */
    void clean(float *o) { if (underAt < 0 || std::fabs(now - underAt) > .25f) { underAt = now; for (auto &q : under) q.pass(.55f * 440 * std::exp2((now - 69) / 12), FS, true); } for (int i = 0; i < Q; ++i) o[i] = under[1].run(under[0].run(o[i])); }
    bool goalHeard() const { return amp > 0 || mode != GONE; }
    bool flush(float *o) { if (rest <= 0) { fresh = true; due = 0; stepA = stepB = 0; underAt = -1; under[0].clear(); under[1].clear(); if (lowState > 0) { lowState = 0; hp[0].clear(); hp[1].clear(); lp[0].clear(); lp[1].clear(); } return false; } std::memset(past + NLOW, 0, sizeof(float) * Q); const int m = mode; mode = GONE; throat(o, 0); mode = m; return true; }
    float me = 0, own = 0, will = 1, wait = 0, to = 48,  moveIn = 0, t = 0, age = 0, since = 0, fall = .25f, softer = 0, tail = 0, amp = 0, air = 9, gone = 0, bloomT = .4f, opNote = 0, stretch = 1, force9 = .5f, f = 0, speed = 1; bool bound = false, again = false, same = true, fresh = true;
    const Begin *first = nullptr; const Short *shape = nullptr; Slow wander, strength, opening, force; int tone = 0, alt = -1, due = 0, taps = NTAP, last = 0, rest = 0; double pos = 14, altPos = 0, stepA = 0, stepB = 0; float u = 0, xf = .001f, wd[3] = {1, 0, 0}, wo = 0, pn = 0, lowState = 0, groundNow = 0; Biquad hp[2], lp[2], under[2]; float underAt = -1;
    alignas(16) float past[NLOW + Q], h9[NLOW] = {}, dh[NLOW] = {};
};
}
