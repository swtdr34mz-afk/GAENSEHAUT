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
    void peak(float f, float sr, float db, float wide) { const float a = std::pow(10.f, db / 40), w = 2 * PI * f / sr, c = std::cos(w), q = std::sin(w) / (2 * wide), n = 1 / (1 + q / a); b0 = (1 + q * a) * n; b1 = a1 = -2 * c * n; b2 = (1 - q * a) * n; a2 = (1 - q / a) * n; }
    void shelf(float f, float sr, float db) { const float a = std::pow(10.f, db / 40), w = 2 * PI * f / sr, c = std::cos(w), q = std::sin(w) * .70710678f * 2 * std::sqrt(a), n = 1 / ((a + 1) - (a - 1) * c + q); b0 = a * ((a + 1) + (a - 1) * c + q) * n; b1 = -2 * a * ((a - 1) + (a + 1) * c) * n; b2 = a * ((a + 1) + (a - 1) * c - q) * n; a1 = 2 * ((a - 1) - (a + 1) * c) * n; a2 = ((a + 1) - (a - 1) * c - q) * n; } };
/* what the conductor wants of everybody, the same for one line */
struct Wish { float open = .5f, dyn = .6f, bend = 0, push = 0; };
/* how the choir holds together. Measured against 1.3: half the beating, no tone louder than its neighbour */
constexpr float OWN = .5f, WAN = .5f, VIB = .6f, STR = .6f;      /* what is left of everybody's own pitch, wandering, vibrato and strength */
constexpr float LOOSE = .08f, LOCK = .05f;                       /* so far off the common swing one may be (turns), so many seconds it takes to get back */
constexpr float TOGETHER = .5f, WOMEN = .53f, ROUGHLY = 9;       /* how much voices add up beyond chance; women beside men, for the first guess of the loudness; the price of an unclean recording */
constexpr float BLOOM = .15f, QUICK = 3, LETGO = 1, FADE = .32f, HOLDS = .11f, NEAR = 5.5f;                         /* the melody: less swelling, a quicker beginning; how long a key that is let go takes to die away; so many seconds a gap between two keys may last and is still bound; a leap wider than this is only bound when the keys overlap */
constexpr float EAR = .03f, EARS = .10f, HAND = .12f, EASY = .015f, LEAST = .5f, MOST = 2.0f, REF = .009f, CHORD = .53f;      /* the ear for a line and for the chord (seconds), its hand: quick while a tone begins, then easy, or it irons all life out of a held one; what it aims at */
/* how a singer goes to the next tone and how closely he keeps to the others: the chord under a melody (as the owner likes it), and the melody (measured on his recordings of a women's choir) */
struct Manner { float apart, lap, rises, under, reach, slip, loose, spread, vib, lean; };      /* lean: how far the last tone goes towards the new one while it fades; seconds between the first and the last who leaves; how long the last tone goes on; in which part of it the new one is there; how early the last one is gone; how far he reaches for it from the last tone; for how long (seconds); how far off the common swing he may be (turns); how much of his own pitch he keeps, and of his vibrato */
constexpr Manner CHORDS = {.06f, .32f, .36f, 1, 0, .05f, .08f, 1, 1, 0}, MELODY = {.05f, .20f, .35f, 1.10f, .60f, .05f, .12f, 1, .67f, .5f};      /* loose: at .30 every tone of a bound melody sank by 2 dB and swelled again, which is heard as chopped; at .12 with a little more time between the first and the last one a change is as even as with real women (up and down 5 dB, on average flat within half a dB) */
constexpr float SLIPS = 1.7f, TAIL = .30f, WAKE = 6, WAKES = .10f, LIPS = .22f, EBB = .26f, GONE9 = 1.1f;      /* a melody that begins anew: so many dB softer at first, for so long (seconds), and the mouth so much less open; let go it ebbs away like this (seconds to a third) and is gone after so long. Measured on his choir, which needs 250 ms to be there and a second to go; a little quicker here, because it is played */
constexpr float SCOOP = .50f, HASTE = 1.3f, PACE = 1, UNDER = .85f, SETTLE = .30f;      /* so many semitones everybody may miss the new tone by at first; faster after a gap; how fast the melody goes and the chord under it; how firmly they listen for each other at first */
constexpr float ALONE = .11f, DRIFT = .10f, EVERY = .07f, WAVE = .75f, WAVES = .24f;      /* a melody is sung by people, each for himself, not in step: so far (semitones) one is beside the others, wanders, misses another tone by; how much of his own vibrato he keeps, and how wide it may be */
constexpr float OPEN0 = .42f, OPEN1 = .42f, FORCE0 = .40f, FORCE1 = .42f, BODY = 5, RING = 4, GLOW = 6, GLEAM = 6, MBODY = 6, MRING = 4, MGLEAM = 11;      /* the women open their mouths for a melody: so much wider with RISE down, and so many dB more at 1100 and from 2300 Hz on */
constexpr int WLOW = 48;      /* so low the women carry a melody (their deepest recordings are a few semitones higher, the voice alone is moved, not the mouth) */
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
        /* his last tone of a melody is still ebbing away: it goes on doing so under the new one, which begins anew on his second voice. Cut off it would leave a hole between any two tones that are not bound */
        if (tune && mode == ENDS && amp > .002f && soft > -3) { to = key; next = key; hold = in; lap = m().lap * (1.1f + .3f * r.uni()); mode = SINGS; t = .30f; age = 0; since = 0; bound = false; caught = 1; under9 = -1; gone = 0; softer = soft; again = false; air = 6.5f + 5 * r.uni(); bloomT = .30f + .25f * r.uni(); opNote = r.gauss(); return; }
        if (mode == SINGS || mode == ENDS || mode == BRIEF) { tail = amp; } caught = 0; to = key; wait = std::max(0.f, in + (me + std::abs(r.gauss()) * .024f) * h.late * h.life); mode = WAITS; softer = soft; again = false; leave = .66f;
    }
    /* Bound to the next tone the way a choir does it (measured on a real one, 31.12.2026): nobody slides. The new tone is there within a tenth of a second, the last one goes on
       under it for two tenths, and it never gets softer in between. So every singer has two voices for that moment, each on its own tone, and one starts a little sooner than the other.
       pace: how fast; the new voice begins right in the swing of the line */
    void go(float k, float in, const Habit &h, float pace)
    {
        if (mode == WAITS || mode == BREATHES) { to = k; return; } if (mode != SINGS) { begin(k, in, h); return; }
        to = k; if (std::abs(k - key) < .05f) { next = -1; return; } next = k; bound = true; hold = std::max(in + m().apart * r.uni() / pace, behind * DT); lap = m().lap * (.85f + .3f * r.uni()) / pace;
    }
    /* there at once */
    void hurry() { if (next > 0) { hold = behind * DT; lap = m().lap / 2.5f; } }
    void change()
    {
        if (next < 0 || (hold -= DT) > 0) return; if (alt >= 0) { xf = std::max(xf, 1 / (.030f * FS)); return; }      /* (still busy with the change before: that one is finished first, quickly) */
        was = key; key = next; next = -1; if (tune) miss = r.gauss(); here = 0; scoop = (key > was ? -1 : 1) * std::min(tune ? SLIPS : 4.f, SCOOP + m().reach * std::abs(key - was)) * r.uni(); pick(key, true); const Tone &q = tank->singer[(size_t)seat->singer].t[(size_t)alt]; if (locked) { double e = q.at9(altPos) + mouthTurn - lead - (tune ? m().loose * lifeNow : 0.f) * (.8f * loose + .7f * wander.p[1]); e -= std::round(e); const double P = FS / (440 * std::exp2((q.k - 69) / 12.)); altPos -= e * P; if (altPos < 14) altPos += P; } laps = true; gait = &m(); xf = 1 / (lap * FS); if (caught) caught = 2;
    }
    bool arriving() const { return next < 0; }
    const Manner *gait = &CHORDS;      /* (kept until he is there, even if he is given to another line meanwhile) */ bool tune = false; const Manner &m() const { return tune ? MELODY : CHORDS; } float lifeNow = 1, next = -1, hold = 0, lap = .2f, was = 48, scoop = 0, here = 9, behind = 0; bool laps = false;
    float leave = .66f;      /* how fast he lets go of the last tone when he goes to another line: in a chord one sooner, one later, so that the old and the new one flow into each other */
    float present = 0; int lastLine = -1; float full = 1, outAt = 1;      /* how loud he is once he has settled */
    float now = 48;
    bool letsGo() const { return tail > .01f; }
    bool leaves() const { return mode == ENDS || mode == GONE; }
    void end(float in, float slow = 1) { if (mode == WAITS && (wait > .03f || tail > .012f)) { mode = GONE; return; } if (mode == BREATHES) { mode = GONE; return; } if (mode == SINGS || mode == WAITS) { if (mode == WAITS) { start(); if (again) return; /* a short tone ends by itself */ } mode = ENDS; since = tune ? -in * .5f : -std::max(0.f, in + .02f + r.gauss() * .03f); fall = (.20f + .12f * r.uni()) * slow; } }
    void brief(float key, float in, float len, float st, const Habit &h)
    {
        if (mode == SINGS || mode == ENDS || mode == BRIEF) tail = amp;
        const bool wom = seat->wom; float best = 1e9f; for (auto &q : tank->brief) if (q.wom == wom) { const float c = std::abs(std::log2(q.len / len)) * 2.2f + std::abs(q.k - key) * .06f + (q.loud != (st > .6f) ? .5f : 0) + 1.3f * r.uni(); if (c < best) { best = c; shape = &q; } }
        stretch = std::clamp(len * std::exp(.16f * r.gauss()) / shape->len, .7f, 2.4f); force9 = std::clamp(st + .05f * r.gauss(), 0.f, 1.f); to = key; wait = std::max(0.f, in + (.7f * me + r.gauss() * .02f) * h.life); mode = WAITS; again = true; opNote = r.gauss();
    }
    void quiet() { mode = GONE; amp = tail = loud = 0; }
    /* Where his ground tone is in its swing, in turns. Singers in a good choir lock into each other: each keeps near the swing of his line,
       a little off and always moving. Left to chance they would lift each other up or put each other out, another loudness with every tone, and the overtones would fight */
    double swing() const { const bool b = alt >= 0 && (laps || (u > .5f && !same)); const Tone &q = b ? tank->singer[(size_t)seat->singer].t[(size_t)alt] : toneOf(); return q.at9(b ? altPos : pos) + mouthTurn; }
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
            lifeNow = h.life; if (mode == SINGS) change(); here += DT; K = key + scoop * std::exp(-here / m().slip); now = laps ? K + (was - key) * (1 - smo(u / gait->rises)) : K; const float fr = t * 100, ed = std::clamp(1 - (fr - 10) / 20, 0.f, 1.f); if (ed > 0) K += at(first->p, 90, fr, 1 / 30.f) * .5f * ed;
            A = at(first->l, 90, fr * 1.25f * h.quick, 1 / 3.f) * std::clamp(1 - (fr * h.quick - 60) / 30, 0.f, 1.f) ; const float shy = softer * std::exp(-t / 1.5f); A += shy;      /* who comes in later begins softly, but with the same colour as the others */ 
            const float bl = h.bloom * (low ? .5f : 1.f) * (bound ? .30f : 1.f); A -= bl * std::exp(-age / bloomT) * (bound ? std::min(1.f, age / .1f) : 1.f); A += STR * sg * (ground ? .05f : low ? .3f : .7f) * h.life; K += (ground ? 0 : m().spread * OWN * own * (low ? .4f : apart(key))) * h.life + WAN * wa * (low ? .022f : .045f * (.45f + .55f * apart(key))) * (ground ? .15f : 1.f) * h.life; if (tune && !ground) K += h.life * (low ? .4f : 1.f) * (ALONE * own / .13f + EVERY * miss + DRIFT * wa); if (tune && !bound && mode == SINGS) { wake = std::exp(-age / WAKES); A -= WAKE * wake; } else wake = 0; target = smo((t - .0365f) / .034f);      /* nobody begins with a step: that would be a click */
            if (mode == ENDS && since > 0) { const float f9 = tune ? GONE9 : fall; K -= (tune ? .06f : .3f) * smo(since / .3f); target *= (tune ? std::exp(-since / EBB) : 1.f) * (1 - smo(since / f9)); if (since >= f9) mode = GONE; }
            else if (mode == SINGS && (ground && gone == 0 ? air : air -= DT) < 0) { gone += DT; target *= 1 - smo(gone / .28f); if (gone >= .28f) { mode = BREATHES; wait = .16f + .20f * r.uni(); gone = 0; } } else gone = 0;
            dy = std::clamp(w.dyn + w.push * .3f + .05f * fo, 0.f, 1.f); pr = h.press * will * smo((dy - .60f) / .32f); op = std::clamp(w.open + .07f * opNote + .05f * on + .22f * pr - LIPS * wake, 0.f, 1.f); const float q = dy * std::clamp(1 + std::clamp(A - shy, -12.f, 0.f) / 14, 0.f, 1.f); full = std::pow(10.f, (dy - 1) * .55f); mix(q, pr, op); A += (dy - 1) * 11; }
        else if (mode == BRIEF) {
            t += DT; const float fr = t * 100, u = fr < (float)(shape->peak - shape->from) ? fr + (float)shape->from : (float)shape->peak + (fr - (float)(shape->peak - shape->from)) / stretch; const float n = (float)shape->n - 1; A = u >= n ? .5f * shape->l[shape->n - 1] - (u - n) * 14 * stretch : at(shape->l, shape->n, u, .5f); if (fr < 3) A -= 16 * (1 - fr / 3); K = key + own * .7f * (ground ? 0 : 1) + .06f * opNote + at(shape->p, shape->n, std::min(u, n), 1 / 40.f) * (ground ? .25f : low ? .45f : .65f); now = K; target = 1; if (A < -58) { mode = GONE; target = 0; }
            dy = force9; const float q = dy * std::clamp(1 + std::clamp(A, -14.f, 0.f) / 20, 0.f, 1.f); op = std::clamp(w.open + .05f * opNote + .10f * std::clamp(1 + A / 14, -1.f, 0.f), 0.f, 1.f); mix(q, 0, op); A += (dy - 1) * 13; }
        const float a1 = target > 0 ? std::pow(10.f, A * .05f) * target : 0; float goal = std::max(a1, tail); if (goal < 1e-5f) goal = 0; if (caught && under9 < 0) under9 = std::min(1.f, amp * outAt / std::max(goal, 1e-4f)); loud = goal * level;
        K += w.bend; if (mode == GONE || mode == WAITS || mode == BREATHES) K = now + w.bend;
        if (locked && mode == SINGS && arriving()) { const double hz = 440 * std::exp2((K - 69) / 12.); double e = swing() - lead - m().loose * h.life * (.8f * loose + .7f * wa); e -= std::round(e); const float reach = .16f + SETTLE * std::max(0.f, 1 - std::min(here, age) / .6f); if (t < .0372f && alt < 0) { const double P = FS / (440 * std::exp2((toneOf().k - 69) / 12.)); pos -= e * P; if (pos < 14) pos += P; e = 0; }      /* (still silent: he takes the right place at once) */ K -= std::clamp((float)(17.312 * e / (LOCK * hz)), -reach, reach); }
        voice(K, tune && !ground ? WAVE * h.life * (low ? .4f : 1.f) : m().vib * VIB * (wom ? VIBW * h.life : (ground ? .08f : low ? .24f : .68f) * h.life), goal); amp = goal; throat(o, lowShare); return true;
    }
    Biquad open9[4]; bool ready9 = false; float lit = 0, lowG = 1; float key = 48;
private:
    static float at(const int8_t *c, int n, float x, float s) { if (x <= 0) return c[0] * s; if (x >= (float)n - 1) return c[n - 1] * s; const int i = (int)x; return (c[i] + (c[i + 1] - c[i]) * (x - (float)i)) * s; }
    void start()
    {
        key = to; next = -1; laps = false; caught = 0; if (tune) miss = r.gauss(); scoop = 0; here = 9; now = key; due = 0; t = again ? 0 : .03f; age = 0; bound = false; gone = 0; if (again) { mode = BRIEF; } else { mode = SINGS; first = &tank->begin[seat->wom][(size_t)(r.uni() * (float)tank->begin[seat->wom].size()) % tank->begin[seat->wom].size()]; bloomT = .30f + .25f * r.uni(); opNote = r.gauss(); air = 6.5f + 5 * r.uni(); }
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
    float tamed(const Tone &t, float g) const { if (tune) return t.vib > .02f ? std::min(g, WAVES / t.vib) : g; return seat->wom && t.vib > .02f ? std::min(g, g / VIBW * SHAKE / t.vib) : g; }
    void voice(float K, float g, float goal)
    {
        const auto &S = tank->singer[(size_t)seat->singer]; const int16_t *pcm = tank->pcm[seat->wom].data(); const Tone *q = &S.t[(size_t)tone]; float *x = past + NLOW; constexpr float UNIT = 1 / (32767.f * .04f);
        /* near its end he goes on somewhere else in the same tone, in step */
        if (alt < 0) { const double end = q->n - 14 - .13 * FS * 1.35; if (pos > end) { const double P = FS / (440 * std::exp2((q->k - 69) / 12)), span = std::max(1., q->n - 28 - 2.4 * .13 * FS); double p = pos + std::round((14 + r.uni() * span * .45 - pos) / P) * P; while (p < 14) p += P; alt = tone; altPos = p; u = 0; xf = 1 / (.13f * FS); same = true; } }
        const Tone *z = alt >= 0 ? &S.t[(size_t)alt] : nullptr; const float ga9 = tamed(*q, g), gb9 = z ? tamed(*z, g) : 0; const float w = z ? smo(u) : 0; const float K0 = laps && z ? was + gait->lean * std::clamp(key - was, -SLIPS, SLIPS) * smo(std::min(1.f, u * 2)) : K, rs = gait->rises, un = gait->under; double a = std::exp2((K0 + ga9 * dev(*q, pos) * (z && same ? 1 - w : 1) + (z && same ? gb9 * w * dev(*z, altPos) : 0) - q->k) / 12), b = z ? same ? a : std::exp2((K + gb9 * dev(*z, altPos) - z->k) / 12) : 0; if (stepA <= 0) stepA = a; if (stepB <= 0 || u == 0) stepB = b;
        const double da = (a - stepA) / Q, db = (b - stepB) / Q; const float ga = (goal - amp) / Q; float am = amp; double ia = stepA, ib = stepB; const int16_t *pa = pcm + q->at, *pb = z ? pcm + z->at : nullptr; const double ea = q->n - 12;
        for (int i = 0; i < Q; ++i) {
            am += ga; ia += da; float v = pos < ea ? read(pa, pos) : 0; if (z && pos > ea - 360) v *= pos < ea ? (float)(ea - pos) * (1 / 360.f) : 0; /* (his recording may be over before he has let go: then it ends softly) */ pos += ia;
            if (z) { ib += db; const float y = altPos < z->n - 12 ? read(pb, altPos) : 0; altPos += ib; u = std::min(1.f, u + xf); if (laps) { float c = u < rs ? smo(u / rs) : 1, d; if (gait == &MELODY) { const float q = .5f * PI * c; /* (as strong together as one alone, round at both ends: a corner would click) */ d = (1 - TAIL) * std::cos(q) + TAIL * (1 - smo(u)); c = std::sin(q); } else d = 1 - smo(u * un); v = d * (caught == 2 ? under9 : 1.f) * v + c * y; } else { const float c = u * u * (3 - 2 * u), d = 1 - c; v = (d * v + c * y) / std::sqrt(d * d + c * c + (same ? 1.2f : .5f) * d * c); } }
            if (caught == 1) v *= under9; x[i] = v * am * UNIT; }
        stepA = a; stepB = b; if (z && u >= 1) { tone = alt; pos = altPos; stepA = b; alt = -1; stepB = 0; laps = false; if (caught == 2) caught = 0; }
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
        clean(o); shine(o);
        /* deep down only one man of a line sings the ground, straight; the others lie above it: many of them there would beat against each other */
        const float lo = smo((51.f - now) / 3.f); if (lo > 0 || lowState > 0) { const float l0 = lowState, dl = (lo - l0) / Q, g0 = groundNow, dg = ((ground ? lowShare : 0.f) - g0) * .08f / Q; for (int i = 0; i < Q; ++i) { const float v = o[i], hi = hp[1].run(hp[0].run(v)), b = lp[1].run(lp[0].run(v)), l = l0 + dl * (float)i; o[i] = v + l * (hi + b * (g0 + dg * (float)i) - v); } lowState = lo; groundNow = g0 + dg * Q; } else for (auto *q : {hp, lp}) { q[0].clear(); q[1].clear(); }
    }
    /* what the microphone heard below his tone (the room, his breath, the floor) stays out: many of them together made the high voices muddy */
    void clean(float *o) { if (underAt < 0 || std::fabs(now - underAt) > .25f) { underAt = now; for (auto &q : under) q.pass(.55f * 440 * std::exp2((now - 69) / 12), FS, true); } for (int i = 0; i < Q; ++i) o[i] = under[1].run(under[0].run(o[i])); }
    /* the open mouth of a melody. It opens and closes softly when somebody goes from the chord to the melody; its last ringing belongs to this tone and never to the next one */
    void shine(float *o)
    {
        if (!tune && lit <= .001f) { lit = 0; return; }
        if (!ready9) { ready9 = true; const bool w = seat->wom; open9[0].peak(w ? 1100.f : 1000.f, FS, w ? RING : MRING, .9f); open9[1].shelf(2300, FS, w ? GLOW : 0); open9[2].peak(w ? 3100.f : 2800.f, FS, w ? GLEAM : MGLEAM, 1.6f); const float b = w ? BODY : MBODY; open9[3].shelf(w ? 480.f : 260.f, FS, b); lowG = std::pow(10.f, -.05f * b); }
        const float to = lit + ((tune ? 1.f : 0.f) - lit) * .08f, dl = (to - lit) / Q; for (int i = 0; i < Q; ++i) { float y = o[i]; for (auto &q : open9) y = q.run(y); o[i] += (lit + dl * (float)i) * (lowG * y - o[i]); } lit = to;
    }
    bool goalHeard() const { return amp > 0 || mode != GONE; }
    bool flush(float *o) { if (rest <= 0) { fresh = true; due = 0; stepA = stepB = 0; underAt = -1; under[0].clear(); under[1].clear(); for (auto &q : open9) q.clear(); lit = tune ? 1.f : 0.f; if (lowState > 0) { lowState = 0; hp[0].clear(); hp[1].clear(); lp[0].clear(); lp[1].clear(); } return false; } std::memset(past + NLOW, 0, sizeof(float) * Q); const int m = mode; mode = GONE; throat(o, 0); mode = m; return true; }
    int caught = 0; float under9 = 1, wake = 0, miss = 0, me = 0, own = 0, will = 1, wait = 0, to = 48,  t = 0, age = 0, since = 0, fall = .25f, softer = 0, tail = 0, amp = 0, air = 9, gone = 0, bloomT = .4f, opNote = 0, stretch = 1, force9 = .5f, f = 0, speed = 1; bool bound = false, again = false, same = true, fresh = true;
    const Begin *first = nullptr; const Short *shape = nullptr; Slow wander, strength, opening, force; int tone = 0, alt = -1, due = 0, taps = NTAP, last = 0, rest = 0; double pos = 14, altPos = 0, stepA = 0, stepB = 0; float u = 0, xf = .001f, wd[3] = {1, 0, 0}, wo = 0, pn = 0, lowState = 0, groundNow = 0; Biquad hp[2], lp[2], under[2]; float underAt = -1;
    alignas(16) float past[NLOW + Q], h9[NLOW] = {}, dh[NLOW] = {};
};
}
