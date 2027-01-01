/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - the choir: who sings which key, how many, how strong. 27 women and 33 men (9 and 11 real singers, each with two or three kinds of recordings), every one with one voice (singer.h).
 * LINES: up to eight keys of the right hand, seven voices of the chord under it, two that follow in the canon. A line has one key; the people on it sing that key, never an octave beside it (that was the organ).
 * RISE: how many sing, how strong (their own stronger recordings), how open. */
#pragma once
#include "church.h"
#include "follow.h"
#include "guard.h"
#include "singer.h"
namespace gh
{
struct Settings { float men = .80f, women = .55f, crowd = .70f, mouth = .62f, press = .36f, swell = .45f, life = .52f, nave = .60f, size = .72f, rise = 1, expr = 1; int follow = 1, song = 0, level = 1, octave = 0, fixed = 0, scale = 0; bool hold = false, hand = false, asIPlay = true, brief = false, legato = true, dark = false; };
struct Choir
{
    static constexpr int B = 2 * Q, PLAYED = 8, LINES = 17, WOMEN = 27, MEN = 33, MAXP = WOMEN + MEN, SOLO = 18; enum { F_ROOT = PLAYED, F_L2, F_L3, F_L4, F_L5, F_W1, F_W2, F_A, F_B };
    static constexpr float HOLDS = .08f, OVER = .16f, NEAR = 5.5f;      /* so long a line waits for the next key after the last one went up; so long the last chord stays until the new one stands; wider leaps than this begin anew when the first key is up */
    struct Line { bool on = false, brief = false, kept = false, chord = false, women = true; int key = 48, ch = 1, men = -1, wom = -1, shiftM = 0, shiftW = 0; float vel = .7f, touch = 1, level = 1, age = 0, let = 0, st = .7f, gain = 0, loud = .6f; };
    Settings s; const Tank *tank = nullptr; std::vector<Person> p; Line line[LINES]; Follow follow; Follow::Clock song; Gallery gallery; Hall nave; Double up[2]; Rng r {99}; int people = 0;
    float bend[17] = {}, push[17] = {}, bendAll = 0, pushAll = 0, tuned[128] = {}, rise = .06f, played = 0, idle = 99, wheel = 0;      /* rise: where it is now. wheel: lifts it by hand, also while it follows the playing */
    void prepare(const Tank *t)
    {
        tank = t; p.clear(); int who[2][64], n[2] = {}; for (int i = 0; i < (int)t->singer.size(); ++i) if (n[t->singer[(size_t)i].wom] < 64) { const int w = t->singer[(size_t)i].wom; who[w][n[w]++] = i; }
        for (int w = 1; w >= 0; --w) for (int i = 0; i < (w ? WOMEN : MEN) && n[w]; ++i) { Person q; const float g = (float)i * .618034f + (w ? .31f : .05f); q.prepare(t, who[w][i % n[w]], i / n[w], 2 * (g - std::floor(g)) - 1, (float)((i * 2 + i / 3) % 3) * .5f, (uint32_t)(i + 1 + 100 * w)); p.push_back(q); }
        people = (int)p.size(); gallery.prepare(); nave.prepare(NAVE); for (auto &u : up) u = Double(); for (auto &l : line) l = {}; follow.reset(); opened = s.dark ? 0.f : 1.f; gain = 0; wet = dryG = -1; press = -1; for (int c = 0; c < 2; ++c) { dark[c][0].shelf(1600, FS, -7); dark[c][1].shelf(3600, FS, -7); } rise = s.asIPlay ? .06f : s.rise; played = 0; idle = 99; menUp = womUp = 0; std::fill(part, part + MAXP, 0.f); for (auto &h : held) h = {};
    }
    /* ---- the keys */
    void noteOn(int key, float vel, int ch = 1)
    {
        key = std::clamp(key, 24, 96); follow.noteOn(key, vel); lastVel = vel; if (idle > 1.5f && active() == 0) freshStart(); idle = 0; for (auto &h : held) if (h.key == key) h.key = -1; Held *h = &held[0]; for (auto &q : held) if (q.key < 0) { h = &q; break; } *h = {key, 0, vel, ch, false};
        if (s.brief) { Line &l = freeLine(key); make(l, key, vel, ch); l.brief = true; l.st = .16f + .30f * vel; staff(l, true); return; }
        /* one voice alone is a melody: everybody goes to the next key himself. Keys that sound together are a chord: a key that was let go hands its people over, and they begin anew */
        int sound = 0; Line *b = nullptr; for (int i = 0; i < PLAYED; ++i) if (line[i].on && !line[i].brief && line[i].ch == ch) ++sound; const bool alone = sound == 1 && !s.hold;
        for (int i = 0; i < PLAYED; ++i) { Line &l = line[i]; if (l.on && !l.brief && l.age > .065f && l.ch == ch && (l.key == key || l.let > 0 || (alone && s.legato))) if (!b || std::abs(l.key - key) < std::abs(b->key - key)) b = &l; }
        if (b && std::abs(b->key - key) <= (alone ? 14 : 9)) { const bool anew = !alone || !s.legato || b->key == key || (b->let > 0 && (float)std::abs(b->key - key) > NEAR); to(*b, key, b->vel + (vel - b->vel) * .6f, anew); return; }
        Line &l = freeLine(key); make(l, key, vel, ch); staff(l, true);
    }
    void noteOff(int key)
    {
        key = std::clamp(key, 24, 96); follow.noteOff(key); for (auto &h : held) if (h.key == key) h.key = -1;
        for (int i = 0; i < PLAYED; ++i) { Line &l = line[i]; if (!l.on || l.key != key || l.let > 0 || l.brief) continue; int back = -1; if (s.legato) for (auto &h : held) if (h.key >= 0 && !sung(h.key) && (back < 0 || std::abs(h.key - key) < std::abs(back - key))) back = h.key; if (back >= 0) { to(l, back, l.vel, false); continue; } float next = 9; for (int j = 0; j < PLAYED; ++j) if (j != i && line[j].on && line[j].let <= 0) next = std::min(next, line[j].age); l.let = next < .3f ? std::max(.01f, OVER - next) : HOLDS; }
    }
    void lowOn(int key, float vel) { follow.left.press(key, vel); if (idle > 1.5f && active() == 0) { lastVel = vel; freshStart(); } idle = 0; }
    void lowOff(int key) { follow.left.lift(key); }
    void allOff() { for (auto &h : held) h.key = -1; for (auto &l : line) if (l.on) endLine(l); follow.reset(); }
    void silence() { for (auto &h : held) h.key = -1; for (auto &l : line) l.on = false; for (auto &q : p) q.quiet(); follow.reset(); }
    int active() const { int n = 0; for (auto &l : line) n += l.on; return n; }
    int singers() const { int n = 0; for (auto &q : p) n += q.heard(); return n; }
    /* ---- 128 samples at 48 kHz */
    void render(float *L, float *R)
    {
        std::memset(L, 0, sizeof(float) * B); std::memset(R, 0, sizeof(float) * B); if (!people) return; steer(); lead();
        float sum[LINES] = {}; for (auto &q : p) if (q.line >= 0 && q.busy()) { const Line &l = line[q.line]; const float v = l.age < .30f ? 1.f : std::max(.05f, q.rest > 0 ? 1.f : q.env); sum[q.line] += v * v; }
        const float menG = std::pow(menUp / .80f, 1.5f), womG = std::pow(womUp / .55f, 1.5f), strong = smo(rise / .85f); for (int n = 0; n < LINES; ++n) if (Line &l = line[n]; l.on) { const bool fresh = l.age <= 0; l.age += DT; const float g = 1 / std::sqrt(std::max(1.f, sum[n])); l.gain += (g - l.gain) * (fresh || l.gain <= 0 ? 1.f : .045f); const float up9 = pushAll + push[l.ch]; l.loud = std::clamp(.20f + .62f * strong + .45f * (l.vel - .7f) + .5f * (s.mouth - .62f) + .35f * up9 + .25f * (s.press - .36f) * strong, .05f, 1.f); }
        ring(); const float life = s.life / .52f; float o[Q];
        for (int i = 0; i < people; ++i) {
            Person &q = p[(size_t)i]; if (q.mode == Person::OFF) { part[i] = 0; continue; } const Line &l = line[std::max(0, q.line)]; const bool mine = q.line >= 0 && l.on && q.mode != Person::ENDS; Wish w; w.life = life; w.bloom = s.swell / .45f; w.tune = q.line < PLAYED; w.bend = bendAll + (q.line >= 0 && q.line < PLAYED ? bend[l.ch] : 0); w.loud = mine ? l.loud : q.loudNow; if (w.tune && l.chord) w.tune = false;
            if (!q.run(o, w)) { part[i] = part[i] * .0f; continue; }
            const float was = part[i]; if (mine) { const float k = q.key, g = l.gain * l.level * l.touch * std::pow(10.f, .0050f * (k - (q.line < PLAYED ? 67.f : 57.f))) * (1 + .5f * (pushAll + push[l.ch])); hold[i] = g; } const float now = hold[i] * (q.wom ? womG : menG); part[i] = now; const float from = was > 0 ? was : now;
            { Biquad *e = eq[i]; for (int z = 0; z < Q; ++z) o[z] = e[1].run(e[0].run(o[z])); } gallery.put(o, q.pan, q.away, from, now);
        }
        const float want = LEVEL * std::pow(10.f, (4.8f * smo(rise) - 4.8f) / 20) * (.35f + .65f * s.expr * s.expr) * (s.brief ? 1.25f : 1); if (gain <= 0) gain = want; const float g0 = gain; gain += (want - gain) * .06f;
        float d[2][Q], e[2][Q], h[2][Q], v[2][Q]; gallery.get(d[0], d[1], e[0], e[1], h[0], h[1]); for (int c = 0; c < 2; ++c) for (int i = 0; i < Q; ++i) { const float g = g0 + (gain - g0) * (float)i / Q; d[c][i] *= g; e[c][i] *= g; h[c][i] *= g; }
        /* in a big church the deep tones are as wide as the high ones */
        static const float qs = 1 - std::exp(-2 * PI * 650.f / FS); for (int i = 0; i < Q; ++i) { const float sd = .5f * (d[0][i] + e[0][i] - d[1][i] - e[1][i]); wide += qs * (sd - wide); d[0][i] += .55f * wide; d[1][i] -= .55f * wide; }
        nave.size(NAVE * std::exp2((s.size - .72f) * 2.4f)); nave.run(h[0], h[1], v[0], v[1]);
        const float n = s.nave / .6f, w1 = WET * (n < 1 ? n : 1 + 1.4f * (n - 1)), d1 = DRY * (n > 1 ? 1 / (1 + .6f * (n - 1)) : 1 + .25f * (1 - n)); if (wet < 0) { wet = w1; dryG = d1; } const float w0 = wet, d0 = dryG; wet += (w1 - wet) * .04f; dryG += (d1 - dryG) * .04f; const float early = .25f + .75f * std::min(1.f, n);
        /* the mouths: at the bottom of RISE and of MOUTH they hum, then Oh, then wide open */
        const float open = std::clamp(s.mouth / .62f * (.42f + 1.3f * rise), 0.f, 1.f); shut += ((1 - open) - shut) * .03f; opened += ((s.dark ? 0.f : 1.f) - opened) * .03f; static const float qm = 1 - std::exp(-2 * PI * 750.f / FS);
        for (int c = 0; c < 2; ++c) { float y[Q]; for (int i = 0; i < Q; ++i) { const float u = (float)i / Q; float x = (d0 + (dryG - d0) * u) * (d[c][i] + early * e[c][i]) + (w0 + (wet - w0) * u) * v[c][i]; hum[c] += qm * (x - hum[c]); x += .80f * shut * (hum[c] - x); const float z = dark[c][1].run(dark[c][0].run(x)); y[i] = z + opened * (x - z); } float *O = c ? R : L; up[c].run(y, O); }
        idle += DT;
    }
    /* for the test: does somebody jump out of the tune when a line goes on from one key to the next? */
    bool jumps(int from, int next) { Line l; l.key = from; place(l); const int m = l.men, w = l.wom, sm = l.shiftM, sw = l.shiftW; l.key = next; l.kept = true; place(l); return (m >= 0 && l.men >= 0 && l.shiftM != sm) || (w >= 0 && l.wom >= 0 && l.shiftW != sw) || (l.men < 0 && l.wom < 0); }
private:
    static constexpr float NAVE = 3.2f, LEVEL = .118f, DRY = .62f, WET = .80f; struct Held { int key = -1; float age = 0, vel = .7f; int ch = 1; bool asked = false; }; Held held[16]; Biquad eq[MAXP][2], dark[2][2]; float part[MAXP] = {}, hold[MAXP] = {}, gain = 0, menUp = 0, womUp = 0, lastVel = .7f, opened = 1, shut = 0, wide = 0, hum[2] = {}, wet = -1, dryG = -1, press = -1; int was[8] = {}, octave[2] = {99, 99}, tick = 0, low = -1;
    bool sung(int key) const { for (int i = 0; i < PLAYED; ++i) if (line[i].on && line[i].key == key) return true; return false; }
    static float touchOf(float v) { return std::pow(10.f, (std::clamp(v, .05f, 1.f) - .7f) * .45f); }
    void freshStart() { if (s.asIPlay) rise = .06f + .10f * lastVel; played = 0; std::fill(was, was + 8, 0); }
    /* the ring of a trained voice (2.5 to 3.5 kHz) stands out a little more in a church than on the microphone of a studio, and the deep less */
    void ring() { if (std::fabs(s.press - press) < .01f) return; press = s.press; for (int i = 0; i < people; ++i) { const bool w = p[(size_t)i].wom; eq[i][0].peak(w ? 3100.f : 2800.f, FS, 3.5f + 6 * (press - .36f), 1.1f); eq[i][1].shelf(w ? 300.f : 270.f, FS, w ? 2.5f : 4.f); } }
    Line &freeLine(int key) { for (int i = 0; i < PLAYED; ++i) if (!line[i].on) return line[i]; Line *b = &line[0]; for (int i = 1; i < PLAYED; ++i) if (std::abs(line[i].key - key) < std::abs(b->key - key)) b = &line[i]; endLine(*b); return *b; }
    void make(Line &l, int key, float vel, int ch) { l = {}; l.on = true; l.key = key; l.vel = vel; l.ch = ch; l.touch = touchOf(vel); place(l); }
    int id(const Line &l) const { return (int)(&l - line); }
    /* Who sings a played key. The women carry a melody from G2 up; lower it belongs to the men. Everybody sings the key itself. Only where nobody has it (women alone down there, men alone up there) it goes into their octave, and stays there as long as the line goes on */
    void place(Line &l)
    {
        const int k = l.key - 12 * s.octave; const bool W = s.women > .02f, M = s.men > .02f; const int from = l.kept && l.wom >= 0 ? 52 : 55, top = 84; auto fit = [](int k9, int lo, int hi, int old, bool kept) { int d = kept ? old : 0; if (k9 + d >= lo - (kept ? 2 : 0) && k9 + d <= hi + (kept ? 2 : 0)) return d; d = 0; while (k9 + d < lo) d += 12; while (k9 + d > hi) d -= 12; return d; };
        l.wom = l.men = -1; if (W && k >= from && k <= top) { l.shiftW = 0; l.wom = k; } else if (W && (!M || k > top)) { l.shiftW = fit(k, 55, top, l.shiftW, l.kept); l.wom = k + l.shiftW; }
        if (l.wom < 0 || !W) { l.shiftM = fit(k, 40, 67, l.shiftM, l.kept); l.men = k + l.shiftM; }
        /* a chord in the right hand with nobody under it: the whole choir sings it, each key by those who have it */
        if (l.chord && M && W && k >= 40 && k <= 66) l.men = k;
    }
    float keyFor(const Person &q, const Line &l) const { const int k = q.wom ? l.wom : l.men; return k < 0 ? -1.f : (float)k + tuned[std::clamp(k, 0, 127)]; }
    bool under() const { for (int i = PLAYED; i < LINES; ++i) if (line[i].on) return true; return false; }
    /* how many should sing this line now */
    int wants(const Line &l, bool wom) const
    {
        if ((wom ? l.wom : l.men) < 0 || (wom ? s.women : s.men) <= .02f) return 0; const int n = id(l); const float crowd = s.crowd <= .7f ? .12f + .88f * s.crowd / .7f : 1 + (s.crowd - .7f) * 1.5f, f = (.34f + .66f * smo(rise / .75f)) * crowd; float c;
        if (n >= F_A) c = 7 * f; else if (n >= PLAYED) { static const float N[7] = {6.5f, 5, 5, 4.6f, 4.6f, 4.2f, 4.2f}; c = N[n - PLAYED] * f * (n >= F_W1 ? smo((rise - .12f) / .25f) : 1); if (n >= F_W1 && c < .6f) return 0; }
        else { int k = 0; for (int i = 0; i < PLAYED; ++i) k += line[i].on && line[i].let <= 0 && (wom ? line[i].wom : line[i].men) >= 0; const bool all = !under(); c = std::min(15.f, (wom ? all ? 24.f : 17.f : all ? 24.f : 9.f) / (float)std::max(1, k)) * f; }
        return std::max(n < PLAYED || n < F_W1 ? 2 : 1, (int)std::lround(c));
    }
    float late() { return std::max(0.f, .019f + .022f * r.gauss()) * s.life / .52f; }
    void start(Person &q, Line &l, float k, float in, bool fast) { q.line = id(l); if (l.brief) q.shortly(k, in, l.loud, l.st); else q.begin(k, in, l.loud, fast); }
    /* who is free comes first, then those who are too many on other played keys: they go over to this one and begin there */
    void staff(Line &l, bool now)
    {
        const int n = id(l); if (now) { l.loud = .20f + .62f * smo(rise / .85f); chords(); }
        for (int w = 0; w < 2; ++w) { int need = wants(l, w == 1); bool any = false; for (auto &q : p) if (q.line == n && q.wom == (w == 1) && q.busy()) { --need; any = true; }
            for (int round = 0; round < 3 && need > 0; ++round) for (int j = 0; j < people && need > 0; ++j) { const int first = w ? 0 : WOMEN, size = w ? WOMEN : MEN, turn = n < PLAYED && w ? 0 : n < PLAYED ? 24 : w ? SOLO : (n - PLAYED) * 5, i = first + (j + turn) % size; if (j >= size) break; Person &q = p[(size_t)i]; const float k = keyFor(q, l); if (k < 0 || !q.can(k)) continue;
                const bool on = q.line >= 0 && line[q.line].on && q.busy() && q.line != n; if (q.line == n && q.busy()) continue; if (round == 0 && (on || q.heard())) continue; if (round == 1 && on) continue;
                if (round == 2) { if (!on || q.line >= PLAYED || n >= PLAYED) continue; Line &a = line[q.line]; int have = 0; for (auto &z : p) have += z.line == q.line && z.wom == q.wom && z.busy(); if (have <= wants(a, w == 1)) continue; }
                start(q, l, k, now ? any ? late() : 0.f : .2f * r.uni(), now); any = true; --need; } }
    }
    /* several keys at once: a chord, or not any more */
    void chords() { int k = 0; for (int i = 0; i < PLAYED; ++i) k += line[i].on && line[i].let <= 0; const bool c = k > 1 && !under(); for (int i = 0; i < PLAYED; ++i) if (Line &l = line[i]; l.on && l.chord != c) { l.chord = c; const bool old = l.kept; l.kept = true; place(l); l.kept = old; } }
    void endLine(Line &l) { l.on = false; for (auto &q : p) if (q.line == id(l) && q.busy()) q.end(.05f * r.uni() * s.life / .52f); }
    /* the line goes on to another key */
    void to(Line &l, int key, float vel, bool anew)
    {
        l.let = 0; l.key = key; l.vel = vel; l.touch = touchOf(vel); l.kept = true; const int m = l.men, w = l.wom; place(l); if (anew) l.age = std::min(l.age, .1f); bool any = false;
        for (auto &q : p) if (q.line == id(l) && q.busy()) { const float k = keyFor(q, l); const int b = q.wom ? w : m, a = q.wom ? l.wom : l.men; if (k < 0 || !q.can(k)) { q.end(0); continue; } const float in = any ? late() : 0; any = true; if (anew || a - b != (int)std::lround((float)a - (float)b) || std::abs(a - b) > 14) q.begin(k, in, l.loud); else q.go(k, in); }
        staff(l, true);
    }
    /* OCTAVE: under a held tone they begin again, an octave beside it */
    void lay() { if (low == s.octave) return; const bool first = low < 0; low = s.octave; if (first) return; for (int i = 0; i < PLAYED; ++i) if (Line &l = line[i]; l.on && !l.brief) { for (auto &q : p) if (q.line == i && q.busy()) q.end(0); l.kept = false; place(l); l.age = .1f; staff(l, true); } }
    void steer()
    {
        lay(); for (int i = 0; i < PLAYED; ++i) if (line[i].on) { Line &l = line[i]; if (l.brief) { bool sing = l.age < .05f; for (auto &q : p) sing |= q.line == i && q.busy(); if (!sing) l.on = false; } if (l.let > 0 && (l.let -= DT) <= 0) { endLine(l); chords(); } }
        follow.hand = s.hand; follow.brief = s.brief; follow.style = s.follow; follow.song = s.song; follow.fixed = s.fixed; follow.scale = s.scale; menUp += (s.men - menUp) * (menUp == 0 ? 1.f : .03f); womUp += (s.women - womUp) * (womUp == 0 ? 1.f : .03f); for (float *v : {&menUp, &womUp}) *v = std::max(*v, 1e-4f);
        const bool any = std::any_of(std::begin(held), std::end(held), [](const Held &h) { return h.key >= 0; }) || active() > 0 || (s.follow != Follow::OFF && follow.left.keys() > 0); if (any) idle = 0;
        if (!s.asIPlay) rise += (std::max(s.rise, wheel) - rise) * .03f;
        else { const double bar = follow.style != Follow::OFF && follow.going ? follow.barLen / follow.per(song) : 3.0; if (any) { played += DT; /* seven bars up to the top; then it breathes between three quarters and all of it */ const float b = played / (float)bar; static const float X[8] = {0, 1.5f, 3.5f, 4.5f, 6, 7, 8, 9}, Y[8] = {.06f, .14f, .34f, .48f, .74f, 1, .96f, .86f}; float to = b < 9 ? gh::line(X, Y, b) : .86f + .14f * std::sin((b - 9) * PI / 4); to = std::max(.06f + (std::min(1.f, to * (.75f + .4f * lastVel)) - .06f) * s.rise, wheel); rise += (std::clamp(to, .05f, 1.f) - rise) * .012f; } else if (idle > .8f) { rise += (.06f - rise) * .004f; } }
        for (auto &h : held) if (h.key >= 0) { h.age += DT; if (h.age > .28f && !h.asked && !s.brief) { h.asked = true; if (!sung(h.key)) { Line &l = freeLine(h.key); make(l, h.key, h.vel, h.ch); staff(l, true); } } }
        /* RISE and CROWD under a held tone: one after the other comes in, or stops */
        if (++tick % 18 == 0) for (int n = 0; n < LINES; ++n) { Line &l = line[n]; if (!l.on || l.brief || l.age < .2f || l.let > 0) continue; for (int w = 0; w < 2; ++w) { const int want = wants(l, w == 1); int have = 0; Person *last = nullptr; for (auto &q : p) if (q.line == n && q.wom == (w == 1) && q.busy()) { ++have; if (q.mode == Person::SINGS && !q.stepping()) last = &q; } if (have > want + 1 && last) last->end(0); else if (have < want) for (int j = 0; j < (w ? WOMEN : MEN); ++j) { const int size = w ? WOMEN : MEN, turn = n < PLAYED && w ? 0 : n < PLAYED ? 24 : w ? SOLO : (n - PLAYED) * 5; Person &q = p[(size_t)((w ? 0 : WOMEN) + (j + turn) % size)]; if (q.mode != Person::OFF) continue; const float k = keyFor(q, l); if (k < 0 || !q.can(k)) continue; start(q, l, k, .04f * r.uni(), false); break; } } }
    }
    float followLevel() const { static const float a[] = {.62f, 1.f, 1.45f}; return CHORD * a[std::clamp(s.level, 0, 2)]; } static constexpr float CHORD = .62f;
    int top = 99, tune = 0; float narrow = 0;
    void melody() { top = 99; tune = 0; for (int i = 0; i < PLAYED; ++i) if (line[i].on && line[i].age > .02f) { const int m = line[i].wom >= 0 ? line[i].wom : line[i].men; if (m < 0) continue; tune = tune == 0 ? m : std::max(tune, m); top = top == 99 ? m : std::max(top, m); } }
    bool crossed() const { for (int i = F_L4; i <= F_W2; ++i) if (line[i].on && line[i].key > top - (i < F_W1 ? 0 : 3)) return true; return false; }
    void voicing(const Follow::Harmony &h, int *k)
    {
        k[0] = 40 + ((h.root - 40) % 12 + 12) % 12; k[1] = 0;      /* (nobody of them has real tones much lower; deeper ones sounded like the pedal of an organ) */ /* CHORDS with the left hand: how the choir lays your chord. 1 as people stand, 2 wide with high women, 3 dark and close */
        static const float CS[3][8] = {{0, 0, 49, 53, 57, 61, 65, 69.5f}, {0, 0, 48, 55, 60, 64, 69, 74}, {0, 0, 47, 50, 54, 57, 60, 64}}; static const int LS[3][8] = {{0, 0, 44, 48, 52, 55, 59, 60}, {0, 0, 43, 50, 55, 58, 62, 64}, {0, 0, 43, 46, 49, 52, 58, 58}}, HS[3][8] = {{0, 0, 55, 59, 62, 66, 71, 76}, {0, 0, 55, 61, 65, 67, 75, 79}, {0, 0, 53, 57, 60, 63, 67, 70}}; const int lay = follow.hand ? std::clamp(s.song, 0, 2) : 0; const float *C = CS[lay]; const int *LO = LS[lay], *HI = HS[lay];
        int count[12] = {};
        static const int ORDER[6] = {2, 4, 6, 3, 5, 7}; for (int o : ORDER) { float best = 1e9f; int b = LO[o]; for (int t = LO[o]; t <= HI[o]; ++t) { bool in = false; for (int i = 0; i < h.n; ++i) in |= h.pc[i] == t % 12; if (!in) continue; float c = std::abs((float)t - C[o]) * .5f + (was[o] ? std::abs((float)(t - was[o])) * .8f : 0) + 1.6f * (float)count[t % 12] + (o != 2 && t == k[2] ? 3 : 0); if (h.third == t % 12) c += t < 49 ? 9.f : h.third == h.root ? 2.f : o == 4 || o == 6 ? -1.5f : 1.f; if (t <= k[0]) c += 60; if (o >= 5 && follow.rubs(t)) c += 4; if ((o >= 6 && t > top - 3) || (o >= 4 && t > top)) c += 60; else if (o >= 4 && t != tune && std::abs(t - tune) <= 2) c += 3; for (int z = 2; z < 8; ++z) if (z != o && k[z]) { const int d = std::abs(k[z] - t); if (d == 0) c += 1.5f; else if (d == 1) c += 7; else if (d == 2 && t < 55) c += 2.5f; } if (c < best) { best = c; b = t; } } if (best >= 60) { k[o] = 0; continue; }      /* (no room under the melody: then these sing nothing) */ k[o] = b; ++count[b % 12]; }
        for (int i = 0; i < 8; ++i) if (k[i]) was[i] = k[i];
    }
    /* one voice of the chord, or of the canon */
    void sings(int n, int k, float level, float touch, bool women, bool hit, bool struck)
    {
        Line &l = line[n]; if (k <= 0) { if (l.on) endLine(l); return; } if (l.on && (hit || l.brief || struck)) endLine(l); const bool same = l.on && (women ? l.wom : l.men) == k && l.women == women; l.level = level; l.touch = touch; if (same) return;
        if (l.on && l.women == women) { l.key = k; (women ? l.wom : l.men) = k; bool any = false; for (auto &q : p) if (q.line == n && q.busy()) { const float z = keyFor(q, l); if (!q.can(z)) { q.end(0); continue; } q.go(z, any ? late() * 2 : 0); any = true; } staff(l, true); return; }
        if (l.on) endLine(l); l = {}; l.on = true; l.women = women; l.key = k; (women ? l.wom : l.men) = k; l.level = level; l.touch = touch; l.brief = hit; l.st = .16f + .30f * follow.left.vel; staff(l, true);
    }
    void lead()
    {
        if (song.runs) song.ppq += DT * song.bpm / 60; follow.run(DT, song); const int st = follow.style; static const float SHARE[7] = {.80f, .50f, .46f, .43f, .43f, .38f, .36f};
        if (follow.over || !follow.going) octave[0] = octave[1] = 99; if (follow.over || st == Follow::OFF) for (int i = PLAYED; i < LINES; ++i) if (line[i].on) endLine(line[i]);
        if (st == Follow::OFF) return; if (follow.rest) for (int i = PLAYED; i < F_A; ++i) if (line[i].on) endLine(line[i]);
        /* a jump in the song: whoever sang after you is not told any more when to stop */
        if (follow.cut) for (int i : {F_A, F_B}) if (line[i].on) endLine(line[i]);
        const bool canon = st == Follow::CANON; for (int i = PLAYED; i < LINES; ++i) if (line[i].on) line[i].level = followLevel() * (i >= F_A ? 1.25f : SHARE[i - PLAYED] * (canon ? .66f : 1)); melody(); narrow = !canon && !follow.fresh && follow.now.n > 0 && !(follow.hand && s.brief) && crossed() ? narrow + DT : 0; const bool room = narrow > .16f; if (room) narrow = -1.2f;      /* (where there is no better place it is not tried all the time) */
        if (follow.fresh || room) { int k[8] = {}; voicing(follow.now, k); const bool hit = follow.hand && s.brief; const float touch = std::sqrt(touchOf(follow.hand ? follow.left.vel : lastVel)); for (int i = 0; i < 8; ++i) { if (i == 1) continue; const int n = i == 0 ? 0 : i - 1; const bool women = i >= 6; if ((canon && i != 0 && i != 2 && i != 3) || (women ? s.women : s.men) <= .02f) { if (line[PLAYED + n].on) endLine(line[PLAYED + n]); continue; } sings(PLAYED + n, k[i], followLevel() * SHARE[n] * (canon ? .66f : 1), touch, women, hit, follow.struck); } }
        /* the canon: you are in front, the women come in after you, then the tenors. A voice keeps its octave as long as the tune fits into it, or nobody would know it again */
        const bool both = s.men > .02f && s.women > .02f;
        for (int i = 0; i < follow.calls; ++i) { const auto &q = follow.call[i]; const int n = q.who ? F_B : F_A; Line &l = line[n]; const bool women = both ? q.who == 0 : s.women > .02f; if (q.on) { int lo, hi, &o = octave[q.who]; const int LO = women ? 55 : 43, HI = women ? 80 : 66; if (follow.span(lo, hi) && (o == 99 || lo + o < LO || hi + o > HI)) { float best = 1e9f; for (int d = -36; d <= 36; d += 12) { const float x = 4.f * (float)(std::max(0, LO - lo - d) + std::max(0, hi + d - HI)) + std::abs(.5f * (float)(lo + hi) + (float)d - (women ? 68.f : 56.f)); if (x < best) { best = x; o = d; } } } int k = q.sing + (o == 99 ? 0 : o); while (k > HI + 4) k -= 12; while (k < LO - 4) k += 12; sings(n, k, followLevel() * 1.25f, touchOf(q.vel), women, false, false); calledKey[q.who] = q.key; } else if (l.on && calledKey[q.who] == q.key) endLine(l); }
    }
    int calledKey[2] = {};
};
}
