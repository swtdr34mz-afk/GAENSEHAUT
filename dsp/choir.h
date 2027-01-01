/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - the choir: who sings what. Every key is a line of several people; under it FOLLOW gives the other desks their tones.
 * RISE is the one big gesture: a few men humming, then more of them, the deep ones, the women above, the mouths open. It grows by people, mouths and register, hardly by loudness. */
#pragma once
#include "singer.h"
#include "church.h"
#include "walls.h"
#include "wallsLeft.h"
#include "follow.h"
#include "guard.h"
namespace gh
{
constexpr int WTOP = 77;      /* as high as the women have really sung */
struct Settings { float men = .80f, women = .55f, crowd = .70f, mouth = .62f, press = .36f, swell = .45f, life = .52f, nave = .60f, size = .72f, rise = 1, expr = 1; int follow = 1, song = 0, level = 1, octave = 0, fixed = 0, scale = 0; bool hold = false, hand = false, asIPlay = true, brief = false, legato = true, dark = false; };
struct Choir
{
    static constexpr int B = 2 * Q, PLAYED = 8, LINES = 20, MAXP = 120, BACK = 8; enum { F_ROOT = PLAYED, F_SUB, F_L2, F_L3, F_L4, F_L5, F_W1, F_W2, F_A, F_B };
    struct Line { bool on = false, brief = false, women = true, men = true; int src = -1, key = 48, ch = 1; float level = 1, vel = .7f, st = .7f, touch = 1;      /* touch: how loud the finger makes it */
        int menKey = -1, womKey = -1; bool high = false, wide = false, kept = false, fresh = true; int tone = 60; bool fades = false; float out = 1, left = 0, sung = 60, let = 0, again = 9, dip = .68f, since = 9, haste = 1; bool moved = false; double wasSwing[BACK] = {};      /* the newest first */
        double swingAt(float x) const { x = std::clamp(x, 0.f, BACK - 1.01f); const int i = (int)x; return wasSwing[i] + (wasSwing[i + 1] - wasSwing[i]) * (double)(x - (float)i); } float menG = 1, womG = 1, age = 0; uint32_t desks = 0; float lowShare = 1; };
    Settings s; const Tank *tank = nullptr; std::vector<Person> p; Line line[LINES]; Follow follow; Follow::Clock song; Gallery gallery; Hall nave; Double up[6]; Biquad air[6][3]; float opened = 1; Rng r {99}; int people = 0;
    float bend[17] = {}, push[17] = {}, bendAll = 0, pushAll = 0, tuned[128] = {};
    float rise = .06f, played = 0, idle = 99;      /* where the rise is now */
    float light = 0, share = 0, menNow = 0, womenNow = 0;      /* for the picture */
    void prepare(const Tank *t) { tank = t; people = std::min(MAXP, (int)t->seat.size()); p.resize((size_t)people); for (int i = 0; i < people; ++i) { const Seat &q = t->seat[(size_t)i]; static const int WAS[DESKS] = {14, 14, 4, 10, 10, 10, 8, 13, 10, 10}; /* (so many sat at each desk before the melody got more people: everybody else stays who he was) */ int n = q.rank; for (int d = 0; d < q.desk; ++d) n += WAS[d]; p[(size_t)i].prepare(t, &q, (uint32_t)(q.rank < WAS[q.desk] ? n + 1 : 500 + i)); } gallery.prepare(); nave.prepare(3.8f); for (auto &u : up) u = Double(); for (auto &l : line) l = {}; follow.reset(); power = 0; gain = 0; opened = s.dark ? 0.f : 1.f; for (auto &a : air) { a[0].shelf(1650, 48000, AIR1); a[1].shelf(4600, 48000, AIR2); a[2].shelf(330, 48000, AIR3); } earAt = 0; for (auto &e : ear) { e = {}; e.k[0].pass(55, FS, true); e.k[1].shelf(1500, FS, 4); } std::memset(gains, 0, sizeof gains); g9 = gTo = 1; for (auto &q : xl) q.clear(); xl[0].pass(150, 48000, false); xl[1] = xl[2] = xl[3] = xl[0]; xh[0].pass(150, 48000, true); xh[1] = xh[2] = xh[3] = xh[0]; el = eh = 0; menUp = womUp = 0; rise = s.asIPlay ? .06f : s.rise; played = 0; idle = 99; }
    /* ---- the keys */
    void noteOn(int key, float vel, int ch = 1)
    {
        key = std::clamp(key, 24, 96); follow.noteOn(key, vel); lastVel = vel; if (idle > 1.5f && active() == 0) freshStart(); idle = 0; for (auto &h : held) if (h.key == key) h.key = -1; Held *h = &held[0]; for (auto &q : held) if (q.key < 0) { h = &q; break; } *h = {key, 0, vel, ch, false};
        if (s.brief) { Line &l = freeLine(key); l = make(key, vel, ch); l.brief = true; l.st = std::clamp(.45f + .5f * vel, .3f, 1.f); staff(l, true); return; }
        /* One voice alone is a melody: bound, it goes to the next key, and slides there. As soon as two or more keys sound (a chord, or what the pedal holds) nothing slides:
           a chord that glides as a whole is a synthesizer. Then a key that was let go hands its people over, with a short new beginning, and all others get people of their own */
        { Line *b = nullptr; int sound = 0; for (int i = 0; i < PLAYED; ++i) { Line &l = line[i]; if (!l.on || l.brief || l.ch != ch) continue; if (l.age <= .065f) { quicken(l); ++sound; continue; } ++sound; }
          const bool alone = sound == 1 && !s.hold; for (int i = 0; i < PLAYED; ++i) { Line &l = line[i]; if (l.on && !l.brief && l.age > .065f && l.ch == ch && (l.key == key || l.let > 0 || (alone && s.legato))) if (!b || std::abs(l.key - key) < std::abs(b->key - key)) b = &l; }
          if (b && std::abs(b->key - key) <= (alone ? 14 : 9)) { const bool anew = !alone || !s.legato || b->key == key || (b->let > 0 && (float)std::abs(b->key - key) > NEAR); /* the same tone once more, or a leap with the first key already up: a new beginning without a gap, no slide */ const int was = b->key; moveLine(*b, key, vel); if (anew) { b->again = 0; b->dip = b->key == was ? .68f : s.legato ? .15f : .68f; quicken(*b); } return; } }
        Line &l = freeLine(key); l = make(key, vel, ch); staff(l, false);
    }
    void noteOff(int key)
    {
        key = std::clamp(key, 24, 96); follow.noteOff(key); for (auto &h : held) if (h.key == key) h.key = -1;
        for (int i = 0; i < PLAYED; ++i) { Line &l = line[i]; if (!l.on || l.key != key || l.let > 0) continue; if (l.brief) { l.on = false; continue; } int back = -1; if (s.legato) for (auto &h : held) if (h.key >= 0 && !sung(h.key) && (back < 0 || std::abs(h.key - key) < std::abs(back - key))) back = h.key; if (back >= 0) moveLine(l, back, l.vel); else { float next = 9; for (int j = 0; j < PLAYED; ++j) if (j != i && line[j].on && line[j].let <= 0) next = std::min(next, line[j].age); l.let = next < .3f ? std::max(.01f, OVER - next) : HOLDS; l.fades = next >= .3f; l.left = 0;      /* let go is let go: it dies away at once. But a key that follows soon catches it again */ /* (the new chord needs a moment until it stands: so long the last one stays) */ } }
    }
    /* a key of the left hand: a chord, or a part of one */
    void lowOn(int key, float vel) { follow.left.press(key, vel); if (idle > 1.5f && active() == 0) { lastVel = vel; freshStart(); } idle = 0; }
    void lowOff(int key) { follow.left.lift(key); }
    void allOff() { for (auto &h : held) h.key = -1; for (auto &l : line) if (l.on) endLine(l); follow.reset(); }
    void silence() { for (auto &h : held) h.key = -1; for (auto &l : line) l.on = false; for (auto &q : p) q.quiet(); follow.reset(); }
    int active() const { int n = 0; for (auto &l : line) n += l.on; return n; }
    int singers() const { int n = 0; for (auto &q : p) n += q.heard(); return n; }
    /* ---- 128 samples at 48 kHz */
    void render(float *L, float *R)
    {
        std::memset(L, 0, sizeof(float) * B); std::memset(R, 0, sizeof(float) * B); if (!people) return;
        steer(); lead(); float o[Q]; float mw = 0, ww = 0; int sing = 0; bool anyLine = false; for (auto &l : line) if (l.on) { l.age += DT; anyLine = true; }
        for (int n = 0; n < PLAYED; ++n) if (Line &l = line[n]; l.fades) { l.left += DT; l.out = std::exp(-l.left / EBB); }
        for (int n = 0; n < LINES; ++n) if (line[n].on) { Line &l = line[n]; l.again += DT; l.since += DT; if (!l.fades) l.out = 1; const int k = baseOf(l); const double turn = 440 * std::exp2((k + tuned[std::clamp(k, 0, 127)] + (n < PLAYED ? bend[l.ch] + bendAll : bendAll) - 69) / 12.) * Q / FS;
            if (l.fresh) { l.fresh = false; for (int i = 0; i < BACK; ++i) { l.wasSwing[i] = -i * turn; } } for (int i = BACK - 1; i > 0; --i) { l.wasSwing[i] = l.wasSwing[i - 1]; } l.wasSwing[0] = l.wasSwing[1] + turn; }
        listen(); weigh(); const Habit hm = habit(); const float menG = std::pow(menUp / .80f, 1.5f), womG = std::pow(womUp / .55f, 1.5f); for (auto &l : line) { l.lowShare = 0; } int lows[LINES] = {}, first[LINES]; std::fill(first, first + LINES, -1);
        for (int i = 0; i < people; ++i) { auto &q = p[(size_t)i]; if (q.line < 0 || !q.heard()) { q.ground = false; continue; } if (!q.seat->wom && q.key < 50.5f) { ++lows[q.line]; if (q.mode == Person::SINGS || q.mode == Person::ENDS || q.mode == Person::BRIEF) { if (first[q.line] < 0 || (q.ground && !p[(size_t)first[q.line]].ground)) first[q.line] = i; } } }
        for (int i = 0; i < people; ++i) {
            auto &q = p[(size_t)i]; const Seat &t = *q.seat; if (q.line >= 0) q.ground = first[q.line] == i; const bool has = q.line >= 0; const Line &l = line[has ? q.line : 0]; const float knob = t.wom ? womG : menG, base = has ? lineG[q.line] * t.gain * l.level * (t.wom ? l.womG : l.menG) * l.touch * even(t.wom, t.wom ? l.womKey : l.menKey) * extra(t.desk, l.brief) : q.wantLevel; if (has) q.wantLevel = base;
            Wish w = wish(t, has ? &l : nullptr, q.line);
            /* who stands further back has to be a little ahead, so that the same slide and the same swing reach the room from everybody at the same time */
            if (has && l.on && q.leaves()) q.locked = false;
            else if (has && l.on) { const float pn = .8f * (q.walk > 0 ? q.goes : q.spot), away = (float)((int)((.001f + .012f * t.away) * FS)) + .5f * std::abs(pn) * .00015f * FS, x = 6 - away / Q; q.tune = q.line < PLAYED || q.line >= F_A; q.locked = !q.ground && !l.brief && !q.tune; q.behind = x; q.lead = l.swingAt(x) * std::exp2(((t.wom && l.womKey > 0 ? l.womKey : l.menKey > 0 ? l.menKey : l.key) - baseOf(l)) / 12.); } else q.locked = false;
            Habit hq = hm; if (has && q.line < PLAYED) { hq.bloom *= BLOOM; hq.quick = QUICK; }      /* the melody is there at once, whether a tone is short or long; the chords may swell */
            if (!q.run(o, w, hq, has && q.line != F_SUB ? 1.55f * std::sqrt((float)std::max(1, lows[q.line])) : 0)) { gains[i] = knob * q.wantLevel; continue; }
            { /* who begins to carry the ground goes to the middle, but not with one step: that would click */
                const float hall = q.line >= PLAYED && q.line < F_A ? 1.f : SEND, spot = q.ground ? 0.f : t.pan, g0 = gains[i], g1 = knob * q.level; float h0 = q.hand, h1 = q.hand;
                if (has) { Ear &e = ear[earOf(q.line)]; if (!q.leaves() && l.on) q.outAt = l.out; h1 = e.hand * pulse(l.again, l.dip) * (q.leaves() && q.line < PLAYED ? q.outAt : l.out); if (q.loud > 1e-5f && q.hand > 0) h1 = std::clamp(h1, q.hand * .87f, q.hand * 1.15f); q.hand = h1; /* (at most 1.2 dB in 2.7 ms: a key that comes in the middle of a new beginning must not click) */ float *b = e.bus; const int at = earAt + (int)((.001f + .012f * t.away) * FS); const float dg = (g1 - g0) / Q; for (int z = 0; z < Q; ++z) b[(at + z) & 1023] += o[z] * (g0 + dg * (float)z);
                    if (l.on && q.singing() && !l.brief && knob > .01f && q.level > 1e-6f) { /* a tone that is held must not sink because newcomers begin softly and others breathe: after the beginning the line is measured against what it should be */
                        const float held9 = smo((l.age - .35f) / .5f), a0 = q.loud / q.level, a = q.mode == Person::SINGS ? a0 + held9 * (q.full - a0) : a0, v = t.gain * (t.wom ? l.womG : l.menG), f = knob * a * room(t.wom, q.now, q.tune) * walls(t.wom, q.now, q.tune) * (q.line < PLAYED && s.men > .02f && s.women > .02f ? both((float)l.tone) * walls(2, (float)l.tone) : 1) * l.level * l.touch * (q.line < PLAYED ? tuneG : q.line >= F_A ? .8f : CHORD); e.env += v * v * f * f * std::pow(10.f, (1 - w.dyn) * 1.1f); e.sum += v * v; } }
                if (q.loud < 1e-5f && q.walk == 0) q.spot = spot; if (q.walk == 0 && q.spot != spot) { q.goes = spot; q.walk = 1e-6f; }
                if (q.walk > 0) { const float a = q.walk, b = std::min(1.f, a + 1 / 24.f); gallery.put(o, t, q.spot, h0 * g0 * (1 - smo(a)), h1 * g1 * (1 - smo(b)), hall); gallery.put(o, t, q.goes, h0 * g0 * smo(a), h1 * g1 * smo(b), hall); q.walk = b; if (b >= 1) { q.spot = q.goes; q.walk = 0; } } else gallery.put(o, t, q.spot, h0 * g0, h1 * g1, hall); gains[i] = g1; }
            if (q.singing() && has) ++sing; { const float v = q.loud * knob / std::max(1e-6f, has ? lineG[q.line] : q.norm); if (has) { q.norm = lineG[q.line]; q.part = std::min(1.f, t.wom ? l.womG : l.menG); } (t.wom ? ww : mw) += v * v * q.part * q.part; } }
        /* people make it bigger, hardly louder: about 3 dB from the first man to the full choir */
        const float want = 6.98f * std::pow(10.f, (3.5f * rise + 2) / 20) * (s.brief ? 1.6f : 1); if (gain <= 0) gain = want; const float g0 = gain; gain += (want * (.35f + .65f * s.expr * s.expr) - gain) * .08f;
        share += ((float)sing / std::max(1.f, 73.f) - share) * .02f; menNow += (std::sqrt(mw) - menNow) * .06f; womenNow += (std::sqrt(ww) - womenNow) * .06f;
        float d[2][Q], e[2][Q], h[2][Q], D[2][B], E[2][B], W[2][B], w[2][Q]; gallery.get(d[0], d[1], e[0], e[1], h[0], h[1]); for (int c = 0; c < 2; ++c) { up[c].run(d[c], D[c]); up[2 + c].run(e[c], E[c]); } for (int i = 0; i < B; ++i) { const float g = g0 + (gain - g0) * (float)i / B; for (int c = 0; c < 2; ++c) { D[c][i] *= g; E[c][i] *= g; } }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < Q; ++i) h[c][i] *= g0 + (gain - g0) * (float)i / Q; nave.size(3.8f * std::exp2((s.size - .72f) * 2.4f)); nave.run(h[0], h[1], w[0], w[1]); up[4].run(w[0], W[0]); up[5].run(w[1], W[1]);
        /* CLEAR: the voices were made dark for the organ. This opens them again, gently between 2 and 4 kHz, where it would hurt, and more above */
        opened += ((s.dark ? 0.f : 1.f) - opened) * .03f; { float *C[6] = {D[0], D[1], E[0], E[1], W[0], W[1]}; for (int c = 0; c < 6; ++c) for (int i = 0; i < B; ++i) { const float x = C[c][i], y = air[c][2].run(air[c][1].run(air[c][0].run(x))); C[c][i] = x + opened * (y - x); } }
        wetN += ((s.nave < .6f ? s.nave / .6f : 1 + 1.6f * (s.nave - .6f)) - wetN) * .02f; const float wet = .66f * wetN * (s.brief ? .85f : 1), dryG = .46f * (wetN > 1 ? 1 / (1 + .5f * (wetN - 1)) : 1), early = .55f * std::min(1.f, .25f + .75f * wetN);
        for (int i = 0; i < B; ++i) { L[i] = dryG * (D[0][i] + early * E[0][i]) + wet * W[0][i]; R[i] = dryG * (D[1][i] + early * E[1][i]) + wet * W[1][i]; } carpet(L, R, anyLine); idle += DT;
    }
    /* for the test: does somebody jump out of the tune when a line goes on from one key to the next? */
    bool jumps(int from, int next) { Line l; l.key = from; place(l); const int m = l.menKey, w = l.womKey; l.key = next; l.kept = true; place(l); return l.menKey - m != next - from || l.womKey - w != next - from; }
private:
    struct Held { int key = -1; float age = 0, vel = .7f; int ch = 1; bool asked = false; }; Held held[16]; float gains[MAXP] = {}, power = 0, gain = 0, menUp = 0, womUp = 0, g9 = 1, gTo = 1, el = 0, eh = 0, wetN = 1, lastVel = .7f, sideL = 0, sideR = 0, lean = 0; Biquad xl[4], xh[4]; int tick = 0; int was[8] = {}, octave[2] = {99, 99};
    bool sung(int key) const { for (int i = 0; i < PLAYED; ++i) if (line[i].on && line[i].key == key) return true; return false; }
    Habit habit() const { Habit h; h.press = s.press < .36f ? s.press / .36f * .5f : .5f + (s.press - .36f) / .64f * .5f; h.bloom = 4 * s.swell / .45f; h.life = s.life / .52f; h.binding = 1; h.late = 1; return h; }
    /* what the conductor wants of somebody in this line */
    Wish wish(const Seat &t, const Line *l, int n) const { Wish w; const float ri = rise; if (t.wom) { const bool tune = l && (n < PLAYED || n >= F_A); const float up = smo(ri / .7f); w.open = tune ? OPEN0 + OPEN1 * up : .15f + .42f * ri; w.dyn = tune ? FORCE0 + FORCE1 * up : .10f + .72f * ri; } else { const bool tune = l && (n < PLAYED || n >= F_A); w.open = tune ? .30f + .46f * smo(ri / .7f) : .06f + .58f * std::pow(ri, .8f); w.dyn = tune ? .46f + .38f * smo(ri / .7f) : .38f + .46f * ri; } if (l && l->brief) w.open = .50f + .30f * ri; if (l && n >= F_A) { if (!t.wom) { w.open = .16f + .48f * ri; w.dyn = .46f + .38f * ri; } } w.open = std::clamp(w.open + (s.mouth - .62f) * (s.mouth > .62f ? 1.6f : 1.1f), 0.f, 1.f); if (l && n < PLAYED) { w.dyn += .30f * (l->vel - .65f); w.bend = bend[l->ch] + bendAll; w.push = std::max(push[l->ch], pushAll); } else { w.bend = bendAll; w.push = pushAll; } w.dyn = std::clamp(w.dyn * (.55f + .45f * s.expr), 0.f, 1.f); return w; }
    /* How loud a line gets does not hang on who sings it and how many they are: every line of the melody has its own measure, the chord has one for all its voices.
       (One measure for everybody made the melody jump by up to 10 dB, where women took it over from the men or somebody came in) */
    float lineG[LINES] = {};
    /* And then the choir listens to itself, as a conductor does: what a line (or all voices of the chord together) really sounds like against what it should. Out comes the hand that evens it out */
    struct Ear { float bus[1024] = {}, power = 0, hand = 1, env = 0, sum = 0, wantP = 0, was = 1; Biquad k[2]; float late[4] = {}; }; Ear ear[LINES]; int earAt = 0; float tuneG = 1;
    static int earOf(int line) { return line >= PLAYED && line < F_A ? PLAYED : line; }
    void listen()
    {
        for (int n = 0; n < LINES; ++n) {
            if (n > PLAYED && n < F_A) continue; Ear &e = ear[n]; float m = 0; e.was = e.hand; for (int i = 0; i < Q; ++i) { float &x = e.bus[(size_t)((earAt + i) & 1023)]; const float v = e.k[1].run(e.k[0].run(x)); m += v * v; x = 0; } m /= Q;
            if (e.sum <= 0) { e.power *= .97f; e.wantP *= .97f; std::fill(e.late, e.late + 4, 0.f); e.hand += (1 - e.hand) * .02f; continue; } const float want = e.late[0]; for (int z = 0; z < 3; ++z) e.late[z] = e.late[z + 1]; e.late[3] = e.env / e.sum;      /* (the sound needs its time to get to the ear) */ const float a = 1 - std::exp(-DT / (n == PLAYED ? EARS : EAR)); e.power += (m - e.power) * a; e.wantP += (want - e.wantP) * a;
            if (e.wantP > 1e-6f && e.power > 1e-9f) { const float to = std::clamp(std::sqrt(e.wantP / e.power) * REF * aim[n], LEAST, MOST); e.hand += (to - e.hand) * (n == PLAYED ? HAND : HAND + (EASY - HAND) * smo((line[n].age - .8f) / .7f)); }
        }
        earAt = (earAt + Q) & 1023; for (auto &e : ear) e.env = e.sum = 0;
    }
    /* How far the ear would have to help, for each kind of line and by RISE (measured, dB): it is given beforehand. With RISE open the ear stood at its stop, 8 dB up, all the time, began every tone at 0
       and had to pull it up: melody and chord fought like two compressors. Now it rests in the middle and only smooths. aim: what is more than that stop stays as soft as it has been */
    float aim[LINES] = {}, filled = -1;      /* filled: RISE as far as those who came with it are really there */
    float helped(int n)
    {
        static const float X[7] = {0, .15f, .30f, .45f, .60f, .80f, 1}, H[5][7] = {{1.9f, 2.7f, 4.3f, 5.4f, 5, 5.4f, 6.1f}, {2.3f, 3.5f, 6.2f, 7.2f, 6.8f, 6.6f, 6.6f}, {1.6f, 1.8f, 2.5f, 3.3f, 3, 2.9f, 2.9f}, {7.1f, 9.1f, 13.1f, 14.2f, 13.1f, 12.8f, 12.9f}, {-5, -3.9f, -.7f, 1.1f, 3.4f, 5.1f, 5.3f}};
        const Line &l = line[n]; const bool wom = s.women > .02f, men = s.men > .02f; const int kind = n >= F_A ? (l.women ? 2 : 1) : n >= PLAYED ? 4 : !wom ? 1 : !men ? 2 : l.wide ? 0 : 3; const float h = gh::line(X, H[kind], filled), g = std::min(h, 8.f); aim[n] = std::pow(10.f, .05f * (g - h)); return std::pow(10.f, .05f * g);
    }
    void weigh()
    {
        if (filled < 0 || people == 0) filled = rise; { bool any = false; for (auto &l : line) any = any || (l.on && l.age > .4f); filled = any ? filled + (rise - filled) * (1 - std::exp(-DT / (rise > filled ? .28f : .08f))) : rise; }
        float E[LINES] = {}, A[LINES] = {}, D[LINES] = {}, pw = 0, deep = 0, tunes = 0;
        for (auto &q : p) if (q.line >= 0 && line[q.line].on && q.singing() && (q.seat->wom ? womUp : menUp) > .01f) { const int n = q.line; const Line &l = line[n]; const Seat &t = *q.seat; const Wish w = wish(t, &l, n); const float g = t.gain * (t.wom ? l.womG : l.menG) * extra(t.desk, l.brief);
            const float e = g * g * (l.brief ? std::pow(10.f, (l.st - 1) * 1.3f) : std::pow(10.f, (w.dyn - 1) * 1.1f)) * openLoud(w.open) * (t.wom ? WOMEN : 1); if (q.lastLine != n) { q.lastLine = n; q.present = l.age < .4f ? 1.f : 0.f; } q.present += (1 - q.present) * (1 - std::exp(-DT / .35f)); /* (who joins a held tone comes in softly, and counts only as far as he is there) */ const float c = q.present; E[n] += e * c * c; A[n] += std::sqrt(e) * c; if (n >= PLAYED && n < F_A && !t.wom && q.key <= 50.5f) D[n] = 1; }
        /* those who swing together add up more than those who do not */
        for (int n = 0; n < LINES; ++n) if (E[n] > 0) { if (!line[n].brief) E[n] += (n < PLAYED || n >= F_A ? .1f : TOGETHER) * (A[n] * A[n] - E[n]); if (n >= PLAYED && n < F_A) (D[n] > 0 ? deep : pw) += E[n]; }
        for (int n = 0; n < PLAYED; ++n) { tunes += E[n] > 0; } tuneG = std::pow(std::max(1.f, tunes), -.45f);
        for (int n = 0; n < LINES; ++n) { if ((n >= PLAYED && n < F_A) || E[n] <= 0) continue; const float to = (n < PLAYED ? tuneG : .8f) / std::pow(E[n], .47f) * helped(n); lineG[n] += (to - lineG[n]) * (line[n].age < .03f || lineG[n] <= 0 ? 1 : 1 - std::exp(-DT / .02f)); }
        pw = std::max(pw + .25f * deep, .5f * deep); if (pw > 0) { if (power <= 0) power = pw; const float to = std::max(pw, power * std::exp(-DT / 1.6f)); power += (to - power) * (1 - std::exp(-DT / (to > power ? .12f : .5f))); const float g = helped(PLAYED) / std::pow(power, .47f); for (int n = PLAYED; n < F_A; ++n) lineG[n] = g; }
    }
    /* an open mouth is heard as louder than a hum of the same strength (measured on the accepted example) */
    static float openLoud(float o) { static const float X[7] = {.10f, .20f, .27f, .34f, .42f, .51f, .64f}, Y[7] = {-3, -3, -2, -.5f, 2, 4.5f, 5.5f}; return std::pow(10.f, .1f * gh::line(X, Y, o) / .88f); }
    /* every key about as loud as its neighbours (measured, felt loudness; tools/voices/even.py) */
    /* The walls answer every tone differently, all the more when everybody swings together. So much a line is taken back or lifted, key by key (tools/voices/even.py measures it) */
    static float room(bool wom, float k, bool tune = true) { static const float RM[43] = {3.5f, 5.6f, 4.5f, 4.2f, 4.3f, 4.2f, 4.6f, 4.1f, 5.1f, 4.3f, 4.2f, 4.6f, 4.2f, 4.2f, 3.6f, 3.8f, 3.5f, 3.6f, 3.4f, 3.0f, 3.4f, 2.6f, 2.8f, 2.9f, 2.6f, 2.4f, 1.3f, 1.9f, 2.1f, 2.1f, 2.0f, 1.4f, 1.6f, 1.3f, 1.5f, 1.8f, 1.1f, 1.4f, 1.6f, 1.6f, 1.7f, 1.8f, 1.8f}, RW[37] = {1.9f, 1.8f, 1.7f, 1.9f, 1.7f, 1.8f, 1.8f, 1.9f, 1.6f, 1.8f, 2.0f, 1.9f, 1.9f, 1.9f, 2.0f, 1.5f, 1.4f, 1.3f, 1.4f, 1.1f, 1.0f, 1.5f, 1.3f, 1.2f, 1.0f, 1.0f, 1.2f, 1.0f, 1.2f, 1.4f, 0.9f, 0.8f, 1.5f, 1.1f, 1.3f, 0.9f, 0.5f}; const float x = std::clamp(k - (wom ? 48.f : 30.f), 0.f, wom ? 35.99f : 41.99f), *t = tune ? wom ? RW : RM : wom ? left::RW : left::RM; const int i = (int)x; return std::pow(10.f, .05f * (t[i] + (t[i + 1] - t[i]) * (x - (float)i))); }
    /* the same for a melody that men and women sing together, on top of the two */
    /* and the church: its first walls put out a part of one key and lift its neighbour, up to 4 dB between them, the more of the church is heard (NAVE), and otherwise for every SIZE. wet: so many dB a key gains or loses there against the others */
    float walls(int wom, float k, bool tune = true) const
    {
        const float z = std::clamp((s.size - .35f) / .37f, 0.f, 1.f) + std::clamp((s.size - .72f) / .28f, 0.f, 1.f), u = std::clamp((rise - .2f) / .5f, 0.f, 1.f), x = std::clamp(k - (wom ? 48 : 30), 0.f, wom ? 35.99f : 41.99f); const int i = (int)x, c = std::min(1, (int)z); float w = 0;
        for (int b = 0; b < 2; ++b) for (int r = 0; r < 2; ++r) { const float q = (b ? z - (float)c : 1 - z + (float)c) * (r ? u : 1 - u); const float *t = wom == 2 ? wet::B[c + b][r] : wom ? (tune ? wet::W : left::W)[c + b][r] : (tune ? wet::M : left::M)[c + b][r]; w += q * (t[i] + (t[i + 1] - t[i]) * (x - (float)i)); }
        return std::pow(10.f, -.05f * std::clamp(w * (wetN < 1 ? wetN : .5f + .5f * wetN), -5.f, 5.f));
    }
    static float both(float k) { static const float RB[38] = {0.0f, 0.0f, -0.2f, -0.0f, 0.3f, 0.0f, 0.1f, 0.3f, 0.3f, 0.4f, 0.4f, 0.4f, 0.4f, 0.5f, 0.2f, 0.5f, 0.7f, 0.4f, 0.4f, 0.4f, 1.0f, 0.4f, 0.5f, 0.3f, 0.6f, 0.7f, 0.5f, 0.6f, 0.6f, 0.2f, 0.4f, 0.5f, -0.3f, 0.4f, 0.0f, 0.4f, 0.3f, 0.3f}; const float x = std::clamp(k - 48, 0.f, 36.99f); const int i = (int)x; return std::pow(10.f, .05f * (RB[i] + (RB[i + 1] - RB[i]) * (x - (float)i))); }
    static float even(bool wom, int k) { static const float M[38] = {-4.1f, -4.5f, -3.2f, -2.9f, -2.1f, -2.1f, -1.8f, -1.0f, -2.4f, -1.2f, -0.6f, -1.0f, 0.2f, -0.5f, 0.8f, 1.5f, 2.8f, 2.1f, 3.4f, 6.2f, 2.0f, 0.6f, 1.9f, 0.9f, -1.3f, 2.8f, 2.5f, 0.1f, -0.1f, -0.1f, 1.1f, 1.4f, 1.1f, -1.0f, 0.1f, -1.1f, 0.2f, 0.6f}, W[30] = {1.9f, 2.6f, 2.3f, 1.9f, 2.2f, 2.2f, 5.5f, 1.0f, 1.3f, 1.0f, -0.1f, -0.3f, 2.3f, -1.6f, -2.7f, -1.9f, -3.1f, -2.8f, -0.7f, -2.7f, -5.5f, -4.8f, -7.0f, -5.6f, -5.1f, -4.7f, -1.8f, 0.7f, 0.4f, 2.6f}; const float d = wom ? W[std::clamp(k - 55, 0, 29)] : M[std::clamp(k - 30, 0, 37)]; return d == 0 ? 1.f : std::pow(10.f, .05f * d); }
    static float touchOf(float v) { return std::pow(10.f, (std::clamp(v, .05f, 1.f) - .7f) * .45f); }
    static float extra(int desk, bool brief) { static const float X[DESKS] = {1, 1, .88f, 1.36f, 1.29f, 1.16f, 1.24f, 1.55f, 1.33f, 1.24f}; return brief ? X[desk] : 1; }
    void freshStart() { if (s.asIPlay) rise = .06f + .10f * lastVel; played = 0; power = 0; std::fill(was, was + 8, 0); }
    /* Where people sing a key. Every key is its own tone: whoever carries the melody sings it as it is played, or two keys an octave apart would sound the same.
       The men can do it up to C4, the women from G2 on; above C4 the men stay softly an octave below. OCTAVE -1 counts first */
    /* a chord in the right hand, and nobody sings another one under it: then the whole choir sings it, not only those of the melody */
    bool full(const Line &l) const { if (s.follow == Follow::CANON) return false; for (int n = PLAYED; n < LINES; ++n) if (line[n].on) return false; for (int i = 0; i < PLAYED; ++i) if (&line[i] != &l && line[i].on && line[i].let <= 0) return true; return false; }
    void place(Line &l)
    {
        int j = l.key - 12 * (s.octave != 0); while (j > 84) j -= 12; while (j < 24) j += 12; const bool canon = s.follow == Follow::CANON, wom = s.women > .02f, men = s.men > .02f;
        l.tone = j; l.high = wom && j >= WLOW; l.desks = s.follow == Follow::OFF ? 0x3ffu : full(l) ? 0x3ffu : canon ? (men && j <= 67 ? 1u << MEL : 1u << W0) : 1u << MEL | 1u << W0;
        l.wide = wom && men && !(canon && j <= 67) && j >= (l.kept ? l.wide ? WLOW - 3 : WLOW + 5 : WLOW);      /* (a line that goes on keeps its way of singing over the border, or the whole choir would jump an octave in the middle of a tune) */
        l.menKey = l.wide ? j - 12 : j; while (l.menKey > 72) l.menKey -= 12; l.womKey = l.wide || j >= 43 || !men ? j : -1; if (l.womKey > 0 && !l.wide) while (l.womKey < WLOW) l.womKey += 12; blend(l);
    }
    /* (evened out key by key: as loud as they are felt.) Who sings the melody is the same on every key: the women, as it is played, and the men an octave below them, as many as RISE says. None at 0, half at the middle, all of them when it is open.
       (Before, the key decided: here men, there women, a bit of both between them. So every tone had another colour.) Below C2, where no woman can go, the men sing it and the women join above */
    void blend(Line &l) const
    {
        const bool wom = s.women > .02f, men = s.men > .02f; if (!wom) { l.menG = l.womG = 1; return; } if (!men) { l.menG = l.womG = 2.5f; return; }      /* (beside the men the women are softer by 10 dB) */
        if (l.wide) { l.womG = 2.5f; l.menG = MENBELOW * rise * even(true, l.womKey) * room(true, (float)l.womKey) / (even(false, l.menKey) * room(false, (float)l.menKey)) * std::pow(10.f, -.55f * (.28f - .26f * rise)); } else { l.menG = 1; l.womG = rise; }
    }
    /* the breath between two equal tones: down to a third and back within a seventh of a second */
    static float pulse(float t, float dip) { return t > .15f ? 1 : 1 - dip * (t < .045f ? smo(t / .045f) : 1 - smo((t - .045f) / .105f)); }
    int baseOf(const Line &l) const { return id(l) < PLAYED ? l.tone : l.menKey > 0 ? l.menKey : l.key; }
    /* bound to the next key: how fast they go there. Who plays fast is followed fast */
    float pace(Line &l)
    {
        const float v = (id(l) >= PLAYED && id(l) < F_A ? UNDER : PACE) * std::clamp(.45f / std::max(.05f, l.since), 1.f, 2.2f) * l.haste; l.haste = 1; if (std::abs((float)baseOf(l) - l.sung) > .05f) l.since = 0; l.sung = (float)baseOf(l); return v;
    }
    void quicken(Line &l) { for (auto &q : p) if (q.line == id(l)) q.hurry(); }
    /* a line goes to another key. Whoever would have to jump an octave stops, and others begin there */
    void to(Line &l, int key) { const int k = l.key, m = l.menKey, w = l.womKey; const bool h = l.high; l.key = key; l.kept = true; place(l); const int iv = key - k; const bool men = l.menKey - m == iv, wom = l.womKey - w == iv && (l.womKey > 0) == (w > 0); go(l, men, wom); if (!men || !wom || h != l.high) staff(l, false); }
    bool low = false;
    /* the switch also moves what is being held */
    void lay() { if (low == (s.octave != 0)) return; low = !low; for (int i = 0; i < PLAYED; ++i) if (line[i].on && !line[i].brief) { const Line o = line[i]; endLine(line[i]); drop(i); line[i] = make(o.key, o.vel, o.ch); staff(line[i], false); } }
    Line make(int key, float vel, int ch) { Line l; l.on = true; l.key = key; l.vel = vel; l.touch = touchOf(vel); l.ch = std::clamp(ch, 1, 16); l.level = 1; l.kept = false; place(l); return l; }
    Line &freeLine(int key) { for (int i = 0; i < PLAYED; ++i) if (line[i].on && line[i].key == key) { endLine(line[i]); return line[i]; } for (int i = 0; i < PLAYED; ++i) if (!line[i].on) { drop(i); return line[i]; } int o = 0; for (int i = 1; i < PLAYED; ++i) if (line[i].age > line[o].age) o = i; endLine(line[o]); drop(o); return line[o]; }
    void drop(int i) { for (auto &q : p) if (q.line == i && q.mode != Person::ENDS && q.mode != Person::BRIEF) q.line = -1; }
    int id(const Line &l) const { return (int)(&l - line); }
    void endLine(Line &l) { l.on = false; const int n = id(l); bool next = false; for (int i = 0; i < PLAYED; ++i) next = next || (line[i].on && line[i].age < .5f);      /* (another chord is there already: the last one makes room) */ for (auto &q : p) if (q.line == n) q.end(.03f * r.uni(), n < PLAYED && !next ? LETGO : .9f); }
    float keyFor(const Seat &t, const Line &l) const { const int k = t.wom ? l.womKey : l.menKey; return k < 0 ? -1.f : (float)k + tuned[std::clamp(k, 0, 127)]; }
    /* does he come in yet? CROWD: how many of a desk there are; RISE: from when on */
    bool wanted(const Seat &t, bool high = false) const { const int n = DESK[t.desk].n, most = std::max(1, (int)std::lround((float)n * (s.crowd <= .7f ? s.crowd / .7f : 1 + (s.crowd - .7f) / .3f * (MORE - 1)))); if (t.rank >= most) return false; const bool alone = t.wom && (high || s.men < .03f); return t.from - (alone ? .41f : 0) <= rise + 1e-3f; }
    /* who sings the canon after you does not wait for the rise: a few from the first tone on */
    bool comes(const Seat &t, int n) const { return wanted(t, line[n].high) || (n >= F_A && t.rank < 3 + (int)(rise * 8) && t.rank < DESK[t.desk].n && (t.wom ? s.women : s.men) > .02f && s.crowd > .1f); }
    bool fits(const Seat &t, float k) const { const auto &D = DESK[t.desk]; return k >= 0 && k >= (float)D.lo - 5 && k <= (float)D.hi + (t.desk == MEL ? 6 : 3); }
    int most(bool wom) const { int n = 0; for (int i = 0; i < PLAYED; ++i) n += line[i].on; static const int M[6] = {18, 18, 12, 9, 7, 6}, W[6] = {16, 16, 10, 8, 6, 5}; const float c = s.crowd <= .7f ? s.crowd / .7f : 1 + (s.crowd - .7f) * 1.33f; const int at = n > 5 ? 5 : n; return std::max(1, (int)std::lround((float)(wom ? W[at] : M[at]) * c)); }
    /* people for a line: first who is free, then from lines that have more than their share */
    void staff(Line &l, bool brief)
    {
        if (l.age <= 0 && !l.moved) { l.sung = (float)baseOf(l); l.fresh = true; } l.moved = false;
        const int n = id(l); if (n >= PLAYED) { for (auto &q : p) if (l.desks >> q.seat->desk & 1) { const float k = keyFor(*q.seat, l); if (!comes(*q.seat, n) || k < 0) continue; give(q, l, k, brief); } return; }
        for (int w = 0; w < 2; ++w) {
            /* fairly: every tone of a chord gets its share of those who can sing there, or the first key would have seventeen and the third two */
            int cap = most(w), have = 0, due = 0; { int can = 0, tones = 0; for (auto &q : p) can += q.seat->wom == (w == 1) && (l.desks >> q.seat->desk & 1) && wanted(*q.seat, l.high) && fits(*q.seat, keyFor(*q.seat, l)); for (int i = 0; i < PLAYED; ++i) tones += line[i].on; if (tones > 1) cap = std::min(cap, std::max(1, (can + tones / 2) / tones)); } if (!brief) for (auto &q : p) have += q.line == n && q.seat->wom == (w == 1) && q.singing();
            /* rounds 0 to 2: who belongs to this rise. Round 3: all of them may still be busy with the tone before, then others step in for them, or the new tone would stay silent until they are free */
            for (int round = 0; round < 4 && have < cap; ++round) for (int rank = 0; rank < 24 && have < cap; ++rank) for (int d = w ? W0 : MEL; d < (w ? DESKS : W0) && have < cap; ++d) {
                if (!(l.desks >> d & 1)) continue; const int i = tank->first[d] + rank; if (i >= tank->first[d + 1]) continue; auto &q = p[(size_t)i]; const float k = keyFor(*q.seat, l); if (!fits(*q.seat, k)) continue; const bool of = wanted(*q.seat, l.high); if (round == 0 && of) ++due;
                if (round < 3 ? !of : of || have >= due) continue; if (q.line == n && q.singing()) continue;
                const bool busy = q.line >= 0 && line[q.line].on && q.singing(); if ((round == 0 || round == 3) && (busy || q.heard())) continue; if (round == 1 && busy) continue; if (round == 2) { if (!busy || q.line >= PLAYED) continue; int c = 0; for (auto &z : p) c += z.line == q.line && z.seat->wom == q.seat->wom && z.singing(); if (c <= cap) continue; }
                give(q, l, k, brief); ++have; } }
    }
    /* a tone has ended: its people go straight on to the chord that has just begun */
    static constexpr float EASE = .18f, OVER = .20f;
    void refill() { for (int i = 0; i < PLAYED; ++i) if (Line &l = line[i]; l.on && !l.brief && l.let <= 0 && l.age < .5f) staff(l, false); }
    void give(Person &q, Line &l, float k, bool brief) { q.line = id(l); if (brief) q.brief(k, 0, 230.f, l.st, habit()); else { q.begin(k, 0, habit()); if (id(l) < PLAYED && q.letsGo()) { int n = 0; for (int i = 0; i < PLAYED; ++i) n += line[i].on; if (n > 1) q.leave = .70f + EASE * r.uni(); } } }
    void moveLine(Line &l, int key, float vel) { l.haste = l.let > 0 ? HASTE : 1; /* (after a gap there is no time to lose) */ l.let = 0; l.fades = false; l.vel = l.vel + (vel - l.vel) * .5f; l.touch = touchOf(l.vel); l.age = 0; to(l, key); }
    void go(Line &l, bool men = true, bool wom = true) { const int n = id(l); const float v = pace(l); l.moved = true; const Habit h = habit(); for (auto &q : p) if (q.line == n && q.singing()) { const float k = keyFor(*q.seat, l); if (k < 0 || (n < PLAYED && (!fits(*q.seat, k) || !(l.desks >> q.seat->desk & 1) || !(q.seat->wom ? wom : men)))) q.end(0); else q.go(k, .018f * r.uni(), h, v); } }
    /* the slow things: who comes in while the rise grows, who takes over a held key */
    void steer()
    {
        lay(); for (int i = 0; i < PLAYED; ++i) if (line[i].on) { blend(line[i]); if (line[i].let > 0 && (line[i].let -= DT) <= 0) { endLine(line[i]); refill(); } }
        follow.hand = s.hand; follow.brief = s.brief; follow.style = s.follow; follow.song = s.song; follow.fixed = s.fixed; follow.scale = s.scale; menUp += (s.men - menUp) * (menUp == 0 ? 1.f : .03f); womUp += (s.women - womUp) * (womUp == 0 ? 1.f : .03f);
        const bool any = std::any_of(std::begin(held), std::end(held), [](const Held &h) { return h.key >= 0; }) || active() > 0 || (s.follow != Follow::OFF && follow.left.keys() > 0); if (any) idle = 0;
        if (!s.asIPlay) rise += (std::max(s.rise, wheel) - rise) * .03f;
        else { const double bar = follow.style != Follow::OFF && follow.going ? follow.barLen / follow.per(song) : 3.0; if (any) { played += DT; /* seven bars up to the top; then it breathes between three quarters and all of it */ const float b = played / (float)bar; static const float X[8] = {0, 1.5f, 3.5f, 4.5f, 6, 7, 8, 9}, Y[8] = {.06f, .14f, .34f, .48f, .74f, 1, .96f, .86f}; float to = b < 9 ? gh::line(X, Y, b) : .86f + .14f * std::sin((b - 9) * PI / 4); to = std::max(.06f + (std::min(1.f, to * (.75f + .4f * lastVel)) - .06f) * s.rise, wheel); rise += (std::clamp(to, .05f, 1.f) - rise) * .012f; } else if (idle > .8f) { rise += (.06f - rise) * .004f; } }
        for (auto &h : held) if (h.key >= 0) { h.age += DT; if (h.age > .28f && !h.asked && !s.brief) { h.asked = true; if (!sung(h.key)) { Line &l = freeLine(h.key); l = make(h.key, h.vel, h.ch); staff(l, false); } } }
        if (++tick % 18 == 0) {      /* every 48 ms one of every line may come in */
            for (int n = 0; n < LINES; ++n) { Line &l = line[n]; if (!l.on || l.brief || l.age < .15f) continue; int have[2] = {}; for (auto &q : p) if (q.line == n && q.singing()) ++have[q.seat->wom]; for (int w = 0; w < 2; ++w) { if (n < PLAYED && have[w] >= most(w)) continue; for (auto &q : p) { const Seat &t = *q.seat; if (t.wom != (w == 1) || !(l.desks >> t.desk & 1) || !comes(t, n) || (q.line >= 0 && line[q.line].on && q.singing()) || (q.heard() && q.mode != Person::ENDS)) continue; const float k = keyFor(t, l); if (k < 0 || (n < PLAYED && !fits(t, k))) continue; q.line = n; q.begin(k, .25f * r.uni(), habit(), -5); break; } } } }
    }
public:
    float wheel = 0;      /* the wheel lifts the rise by hand, also while it follows the playing */
private:
    float followLevel() const { static const float a[] = {.62f, 1.f, 1.45f}; return a[std::clamp(s.level, 0, 2)]; }
    /* the tones of a chord for the desks: what lies near stays, a third lies never deep, the melody is not rubbed */
    /* The melody lies on top, as in a hymn: the women of the chord stay a third or more below it. When it comes down to them they make room, once it has stayed there for a moment */
    int top = 99, tune = 0; float narrow = 0;
    void melody() { top = 99; tune = 0; for (int i = 0; i < PLAYED; ++i) if (line[i].on && line[i].age > .02f) { const int m = s.women > .02f && line[i].womKey > 0 ? line[i].womKey : line[i].menKey; if (tune == 0 || line[i].menKey > tune) tune = line[i].menKey; top = top == 99 ? m : std::max(top, m); } }
    bool crossed() const { for (int i = 4; i < 8; ++i) if (line[PLAYED + i].on && line[PLAYED + i].key > top - (i < 6 ? 0 : 3)) return true; return false; }
    void voicing(const Follow::Harmony &h, int *k)
    {
        k[0] = 36 + ((h.root - 36) % 12 + 12) % 12; k[1] = 31 + ((h.root - 31) % 12 + 12) % 12; /* CHORDS with the left hand: how the choir lays your chord. 1 as people stand, 2 wide with high women, 3 dark and close */
        static const float CS[3][8] = {{0, 0, 45, 50, 54.5f, 59.5f, 65, 69.5f}, {0, 0, 44, 52, 57, 62, 69, 74}, {0, 0, 43, 47, 51, 55, 59.5f, 63}}; static const int LS[3][8] = {{0, 0, 41, 46, 50, 55, 57, 57}, {0, 0, 41, 47, 52, 57, 60, 62}, {0, 0, 41, 44, 47, 51, 57, 57}}, HS[3][8] = {{0, 0, 49, 55, 60, 65, 71, 76}, {0, 0, 49, 58, 63, 68, 74, 79}, {0, 0, 48, 53, 57, 61, 66, 69}}; const int lay = follow.hand ? std::clamp(s.song, 0, 2) : 0; const float *C = CS[lay]; const int *LO = LS[lay], *HI = HS[lay];
        int count[12] = {};
        static const int ORDER[6] = {2, 4, 6, 3, 5, 7}; for (int o : ORDER) { float best = 1e9f; int b = LO[o]; for (int t = LO[o]; t <= HI[o]; ++t) { bool in = false; for (int i = 0; i < h.n; ++i) in |= h.pc[i] == t % 12; if (!in) continue; float c = std::abs((float)t - C[o]) * .5f + (was[o] ? std::abs((float)(t - was[o])) * .8f : 0) + 1.6f * (float)count[t % 12] + (o != 2 && t == k[2] ? 3 : 0); if (h.third == t % 12) c += t < 49 ? 9.f : h.third == h.root ? 2.f : o == 4 || o == 6 ? -1.5f : 1.f; if (o >= 5 && follow.rubs(t)) c += 4; if ((o >= 6 && t > top - 3) || (o >= 4 && t > top)) c += 60; else if (o >= 4 && t != tune && std::abs(t - tune) <= 2) c += 3; for (int z = 2; z < 8; ++z) if (z != o && k[z]) { const int d = std::abs(k[z] - t); if (d == 0) c += 1.5f; else if (d == 1) c += 7; else if (d == 2 && t < 55) c += 2.5f; } if (c < best) { best = c; b = t; } } if (best >= 60) { k[o] = 0; continue; }      /* (no room under the melody: then these sing nothing) */ k[o] = b; ++count[b % 12]; }
        for (int i = 0; i < 8; ++i) if (k[i]) was[i] = k[i];
    }
    void lead()
    {
        if (song.runs) song.ppq += DT * song.bpm / 60; follow.run(DT, song); static const int DESKOF[8] = {ROOT, SUB, L2, L3, L4, L5, W1, W2}; const int st = follow.style;
        if (follow.over || !follow.going) octave[0] = octave[1] = 99; if (follow.over || st == Follow::OFF) for (int i = PLAYED; i < LINES; ++i) if (line[i].on) endLine(line[i]);
        if (st == Follow::OFF) return;
        if (follow.rest) for (int i = PLAYED; i < PLAYED + 8; ++i) { Line &l = line[i]; if (l.on) { if (l.brief) l.on = false; else endLine(l); } }
        /* a jump in the song: whoever sang after you is not told any more when to stop */
        if (follow.cut) for (int i : {F_A, F_B}) if (line[i].on) endLine(line[i]);
        const bool canon = st == Follow::CANON; for (int i = PLAYED; i < LINES; ++i) if (line[i].on) line[i].level = followLevel() * (i >= F_A ? 1 : canon ? .66f : 1); melody(); narrow = !canon && !follow.fresh && follow.now.n > 0 && !(follow.hand && s.brief) && crossed() ? narrow + DT : 0; const bool room = narrow > .16f; if (room) narrow = -1.2f;      /* (where there is no better place it is not tried all the time) */
        if (follow.fresh || room) { int k[8] = {}; voicing(follow.now, k); for (int i = 0; i < 8; ++i) { Line &l = line[PLAYED + i]; if (canon && i != 0 && i != 2 && i != 3) { if (l.on) endLine(l); continue; } if (k[i] == 0) { if (l.on) { if (l.brief) l.on = false; else endLine(l); } continue; } l.desks = 1u << DESKOF[i]; const bool hit = follow.hand && s.brief; if (l.on && (hit || l.brief || follow.struck)) { if (l.brief) l.on = false; else endLine(l); } const bool same = l.on && l.key == k[i]; l.key = l.menKey = l.womKey = k[i]; l.level = followLevel() * (canon ? .66f : 1); l.touch = std::sqrt(touchOf(follow.hand ? follow.left.vel : lastVel)); l.brief = hit; l.st = std::clamp(.45f + .5f * follow.left.vel, .3f, 1.f); l.ch = 1; if (same) continue; if (l.on) { go(l); l.age = 0; } else { l.on = true; l.age = 0; l.moved = false; staff(l, hit); } } }
        /* the canon: you are the men in front, the women come in after you, then the tenors at the back. A voice keeps its octave as long as the tune fits into it, or nobody would know it again */
        const bool both = s.men > .02f && s.women > .02f; const uint32_t WHO[2] = {both ? 1u << W0 | 1u << W1 | 1u << W2 : s.men > .02f ? 1u << L5 : 1u << W1, both || s.men > .02f ? 1u << L4 | (both ? 1u << L5 : 0) : 1u << W2};
        for (int i = 0; i < follow.calls; ++i) { const auto &q = follow.call[i]; Line &l = line[q.who ? F_B : F_A]; const bool women = WHO[q.who] >= 1u << W0; if (q.on) { int lo, hi, &o = octave[q.who]; const int LO = women ? 55 : 43, HI = women ? 80 : 67; if (follow.span(lo, hi) && (o == 99 || lo + o < LO || hi + o > HI)) { float best = 1e9f; for (int d = -36; d <= 36; d += 12) { const float x = 4.f * (float)(std::max(0, LO - lo - d) + std::max(0, hi + d - HI)) + std::abs(.5f * (float)(lo + hi) + (float)d - (women ? 68.f : 56.f)); if (x < best) { best = x; o = d; } } } int k = q.sing + (o == 99 ? 0 : o); while (k > HI + 4) k -= 12; while (k < LO - 4) k += 12;
            l.desks = WHO[q.who]; l.women = women; l.level = followLevel(); l.key = q.key; l.menKey = l.womKey = k; l.brief = false; l.touch = touchOf(q.vel); if (l.on) { go(l); l.age = 0; } else { l.on = true; l.age = 0; l.moved = false; staff(l, false); } } else if (l.on && l.key == q.key) endLine(l); }
    }
    /* the ground lies under the choir like a carpet: always the same share, whatever the key */
    void carpet(float *L, float *R, bool on)
    {
        float lo[2][B], a = 0, b = 0; for (int i = 0; i < B; ++i) { float x = L[i], y = R[i]; lo[0][i] = xl[1].run(xl[0].run(x)); lo[1][i] = xl[3].run(xl[2].run(y)); L[i] = xh[1].run(xh[0].run(x)); R[i] = xh[3].run(xh[2].run(y)); a += lo[0][i] * lo[0][i] + lo[1][i] * lo[1][i]; b += L[i] * L[i] + R[i] * R[i]; }
        a /= 2 * B; b /= 2 * B; el += (a - el) * (1 - std::exp(-DT / (s.brief ? .60f : .16f))); eh += (b - eh) * (1 - std::exp(-DT / .45f)); if (on && eh > 1e-7f) { const float d = 20 * std::log10(.42f * std::sqrt(eh / (el + 1e-12f))); gTo = std::pow(10.f, std::clamp(d, -14.f, 9.f) * .9f / 20); } const float g0 = g9; g9 += (gTo - g9) * (1 - std::exp(-DT / .14f));
        for (int i = 0; i < B; ++i) { const float g = g0 + (g9 - g0) * (float)i / B, m = .5f * (lo[0][i] + lo[1][i]); L[i] += g * (.85f * m + .15f * lo[0][i]); R[i] += g * (.85f * m + .15f * lo[1][i]); }
        /* a church has its corners: over a few seconds both sides get the same */
        float l2 = 0, r2 = 0; for (int i = 0; i < B; ++i) { l2 += L[i] * L[i]; r2 += R[i] * R[i]; } const float k = 1 - std::exp(-DT / 1.8f); sideL += (l2 / B - sideL) * k; sideR += (r2 / B - sideR) * k; const float d = sideL + sideR > 1e-7f ? std::clamp(5 * std::log10((sideL + 1e-9f) / (sideR + 1e-9f)), -2.f, 2.f) : 0, a0 = std::pow(10.f, -.05f * lean), b0 = std::pow(10.f, .05f * lean); lean += (d - lean) * .010f; const float a2 = std::pow(10.f, -.05f * lean), b2 = std::pow(10.f, .05f * lean); for (int i = 0; i < B; ++i) { const float u = (float)i / B; L[i] *= a0 + (a2 - a0) * u; R[i] *= b0 + (b2 - b0) * u; }
    }
};
}
