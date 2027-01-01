/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - one person. He has ONE voice: he holds a tone (a recording), really goes over to the next (a recording in which he sings this very step), and holds that one.
 * Where one recording takes over from the other, both are on the same pitch and in phase, for a few hundredths of a second: nobody ever hears two tones out of one throat. */
#pragma once
#include "voices.h"
namespace gh
{
/* what he is asked for at this moment */
struct Wish { float loud = .6f, bend = 0, life = 1, bloom = 1; bool tune = true; };
struct Person
{
    enum Mode { OFF, WAITS, SINGS, ENDS };
    struct Head { const Piece *c = nullptr; double p = 0; float key = 60, from = 60, gain = 1, goal = 1; };
    const Tank *tank = nullptr; const Singer *s = nullptr; Rng r {1}; int singer = 0, kind = 0; bool wom = false; float pan = 0, away = 0, own = 0, size = 1;      /* kind: the second and third one of the same singer takes higher or lower recordings: another throat */
    Mode mode = OFF; int line = -1; float key = 60, next = -1, delay = 0, hold = 0, env = 0, since = 0, fall = .25f, age = 0, tone = 99, later = 3, breath = 9, miss = 0, loudNow = .5f, level = 0, rest = 0; bool quick = false, brief = false; float len = .3f;
    Head a, b; float join = -1, joinBy = 0; float out1 = 0;
    void prepare(const Tank *t, int who, int k, float p, float w, uint32_t seed) { *this = Person(); tank = t; singer = who; s = &t->singer[(size_t)who]; wom = s->wom; kind = k; pan = p; away = w; r = Rng(seed); own = (wom ? .050f : .070f) * std::clamp(r.gauss(), -1.8f, 1.8f); size = std::pow(10.f, r.gauss() * .05f); }
    bool heard() const { return mode == SINGS || mode == ENDS || env > 0; }
    bool busy() const { return mode == SINGS || mode == WAITS; }
    void quiet() { mode = OFF; env = 0; a.c = b.c = nullptr; join = -1; line = -1; next = -1; }
    float low() const { return s->low - (wom ? 5.5f : 7.5f); } float high() const { return s->high + (wom ? 6.f : 4.f); }
    bool can(float k) const { return k >= low() && k <= high(); }
    /* a tone of its own: whoever still sings lets go first */
    void begin(float k, float in, float l, bool fast = true) { key = k; next = -1; delay = in; loudNow = l; mode = WAITS; quick = fast; brief = false; age = 0; rest = 0; }
    void shortly(float k, float in, float l, float how) { begin(k, in, l); brief = true; len = how; }
    /* on to the next tone without letting go */
    void go(float k, float in) { if (mode != SINGS) { key = k; if (mode == WAITS) return; begin(k, in, loudNow); return; } if (std::fabs(k - key) > 9.5f) { begin(k, in, loudNow); return; } next = k; hold = in; }
    void end(float in) { if ((mode == WAITS || rest > 0) && env <= 0) { quiet(); return; } rest = 0; if (mode == SINGS || mode == WAITS) { mode = ENDS; next = -1; since = -in; endFrom = env; fall = (brief ? .10f : .17f) + .15f * r.uni(); } }
    /* Q samples; false: he is silent */
    bool run(float *o, const Wish &w)
    {
        if (mode == OFF) return false; age += DT; float to = 1;
        if (mode == WAITS) { if ((delay -= DT) <= 0 && env <= .001f) { if (!start(w)) { quiet(); return false; } } else if (delay <= .025f) to = 0; if (mode == WAITS && env <= 0) { level = 0; return false; } }
        if (mode == ENDS) { since += DT; const float u = std::clamp(since / fall, 0.f, 1.f); to = endFrom * std::pow(std::cos(u * PI / 2), 1.5f); if (u >= 1) { quiet(); return false; } }
        if (rest > 0) { to = 0; if ((rest -= DT) <= 0) { if (next >= 0) key = next; next = -1; if (!start(w)) { quiet(); return false; } quick = false; } }
        if (mode == SINGS) { tone += DT; if (next >= 0) hold -= DT; if (brief && tone > len) end(0); }
        if ((mode == SINGS || mode == ENDS) && rest <= 0 && a.c) change(w);
        const float e0 = env, speed = mode == WAITS ? DT / .022f : rest > 0 ? DT / .12f : mode == ENDS ? 1 : DT / (quick ? .006f : .11f); env += std::clamp(to - env, -speed, speed); if (!a.c) { env = 0; return mode != OFF; }
        float x[Q], y[Q]; const float off = (own + miss) * w.life + w.bend; sing(a, off, x); if (b.c && join >= 0) { sing(b, off, y); const float d = DT / joinBy; for (int i = 0; i < Q; ++i) { const float u = smo(join + d * (float)i / Q); x[i] += (y[i] - x[i]) * u; } if ((join += d) >= 1) { a = b; b.c = nullptr; join = -1; } }
        const float bloom = 1 - .24f * std::min(1.5f, w.bloom) * std::exp(-tone0 / .22f); tone0 += DT; const float g0 = out1, g1 = env * size * bloom; out1 = g1; (void)e0; for (int i = 0; i < Q; ++i) o[i] = x[i] * (g0 + (g1 - g0) * (float)i / Q); level = g1; return true;
    }
    bool stepping() const { return a.c && a.c->step && a.p < a.c->lo + 1200; }
private:
    float tone0 = 9;
    static float half(double p, const Piece &c) { return smo(((float)(p - c.lo) + 960) / 1920); }
    /* how fast the recording runs here, so that he is at this key */
    float speed(const Head &h, double p, float off) const { const Piece &c = *h.c; const float k = h.key + off; if (c.step) { const float s0 = h.from + off - c.k0, s1 = k - c.k1; return std::exp2((s0 + (s1 - s0) * half(p, c) - c.pitch(p)) / 12); } return std::exp2((k - c.pitch(p)) / 12); }
    void sing(Head &h, float off, float *o)
    {
        const Piece &c = *h.c; constexpr int X = 960; const double L = c.hi - c.lo; double p = h.p; const float v0 = speed(h, p, off), v1 = speed(h, p + v0 * Q, off), dv = (v1 - v0) / Q, g0 = h.gain, g1 = h.gain + (h.goal - h.gain) * (1 - std::exp(-DT / .05f)); h.gain = g1;
        for (int i = 0; i < Q; ++i) { float y; if (!c.step) { if (p >= c.hi) p -= L; y = tank->at(c, p); if (p > c.hi - X) { const float u = smo((float)(p - (c.hi - X)) / X); y += (tank->at(c, p - L) - y) * u; } } else y = tank->at(c, p); o[i] = y * (g0 + (g1 - g0) * (float)i / Q); p += v0 + dv * (float)i; }
        h.p = p;
    }
    float liking(const Piece &c, float k, float l, bool first) const
    {
        const float d = c.k0 - k, side = kind == 0 ? 0.f : kind == 1 ? 1.f : -1.f; return -std::fabs(c.loud - l) * 1.1f - .15f * std::fabs(d) - .5f * std::max(0.f, std::fabs(d) - 3) + .12f * side * std::clamp(d, -1.5f, 1.5f) + (first && c.first ? 1.1f : 0) + ((l < .45f) == c.o ? .15f : 0) + std::min((float)(c.hi - c.lo) / FS, 1.6f) * .2f;
    }
    bool start(const Wish &w)
    {
        loudNow = w.loud; miss = .035f * r.gauss(); const Piece *best = nullptr; float top = -99; for (int i : s->held) { const Piece &c = tank->piece[(size_t)i]; const float f = liking(c, key, w.loud, true) + .35f * r.uni(); if (f > top) { top = f; best = &c; } } if (!best) return false;
        a = {best, best->first ? 330. : (double)best->lo, key, key, 1 / best->r0, 1 / best->r0}; if (!best->first) quick = false; b.c = nullptr; join = -1; mode = SINGS; env = 0; out1 = 0; tone = tone0 = 0; later = 1.4f + 1.8f * r.uni(); if (breath <= 0 || breath > 20) breath = 6 + 6 * r.uni(); return true;
    }
    void change(const Wish &w)
    {
        if (join >= 0) return; const float off = (own + miss) * w.life + w.bend;
        if (next >= 0 && hold <= 0 && !(a.c->step && a.p < a.c->lo + 500)) { const float k = next, iv = k - key; next = -1; if (std::fabs(iv) < .3f) { key = k; return; }
            struct T { float f = -99; const Piece *c = nullptr; } t[5]; for (int i : s->steps) { const Piece &c = tank->piece[(size_t)i]; const float v = c.k1 - c.k0; if ((v > 0) != (iv > 0)) continue; const float f = -.55f * std::fabs(v - iv) - .13f * std::fabs(.5f * (key + k - c.k0 - c.k1)) - .45f * std::fabs(c.loud - w.loud) + .2f * r.uni(); int j = 4; if (f <= t[4].f) continue; while (j > 0 && f > t[j - 1].f) { t[j] = t[j - 1]; --j; } t[j] = {f, &c}; }
            const Piece *c[5]; double p0[5]; int n = 0; for (auto &q : t) if (q.c) { c[n] = q.c; p0[n++] = q.c->lo - .060 * FS * std::exp2((key + off - q.c->k0) / 12); }
            miss = .035f * r.gauss(); if (n && fits(c, p0, n, k, off, 150, .025f)) { b.goal = 1 / b.c->r1; key = k; tone = 0; later = 9; } else begin(k, 0, loudNow); return; }
        /* the recording of the step ends before the tone does, or a held one has gone round often enough: another one of the same person takes over */
        const bool tail = a.c->step && a.p > std::min((double)a.c->lo + .30 * FS + later0 * .25 * FS, a.c->hi - .085 * FS * 1.3), must = a.c->step && a.p > a.c->hi - .075 * FS * 1.35; later -= DT; if (std::fabs(w.loud - loudNow) > .22f) later = std::min(later, .5f * r.uni());
        if (tail || must || (!a.c->step && later <= 0)) { loudNow = w.loud; struct T { float f = -99; const Piece *c = nullptr; } t[4]; for (int i : s->held) { const Piece &c = tank->piece[(size_t)i]; if (&c == a.c) continue; const float f = liking(c, key, w.loud, false) - std::fabs(std::min(c.vib, 45.f) - std::min(a.c->vib, 45.f)) / 45 + .3f * r.uni(); int j = 3; if (f <= t[3].f) continue; while (j > 0 && f > t[j - 1].f) { t[j] = t[j - 1]; --j; } t[j] = {f, &c}; }
            const Piece *c[4]; double p0[4]; int n = 0; for (auto &q : t) if (q.c) { c[n] = q.c; p0[n++] = q.c->lo + r.uni() * std::max(0.f, (float)(q.c->hi - q.c->lo) - 6000); } later0 = r.uni(); if (n && fits(c, p0, n, key, off, 620, .040f)) b.goal = 1 / b.c->r0; later = 1.6f + 2.2f * r.uni(); }
        /* everybody breathes, but not at the same time */
        if (mode == SINGS && (breath -= DT) <= 0 && !a.c->step && tone > 2.5f && w.life > .05f && !w.tune) { rest = .30f + .2f * r.uni(); breath = 0; } else if (breath <= 0) breath = .8f + r.uni();
    }
    float later0 = .5f, endFrom = 1;
    /* which of these, and from which place on, sings what he sings at this moment: pitch and phase (6 kHz, 25 ms). From there on it takes over */
    bool fits(const Piece *const *c, const double *p0, int n, float to, float k, int lags, float by)
    {
        constexpr int W = 150, MOST = 800; float x[W], y[W + MOST]; double at[W + MOST]; { Head h = a; double p = h.p; float v = 1; const double L = h.c->hi - h.c->lo; for (int i = 0; i < W; ++i) { if (i % 8 == 0) v = speed(h, p, k); if (!h.c->step && p >= h.c->hi) p -= L; x[i] = tank->rough(*h.c, p) * a.gain; p += 4 * v; } } float ex = 1e-12f; for (float q : x) ex += q * q;
        float best = -2, scale = 1; for (int j = 0; j < n; ++j) { Head h; h.c = c[j]; h.key = to; h.from = key; double p = p0[j]; float v = 1; const double L = h.c->hi - h.c->lo; const int N = W + std::min(lags, MOST); for (int i = 0; i < N; ++i) { if (i % 8 == 0) v = speed(h, p, k); if (!h.c->step && p >= h.c->hi) p -= L; at[i] = p; y[i] = tank->rough(*h.c, p); p += 4 * v; }
            float ey = 1e-12f; for (int i = 0; i < W; ++i) ey += y[i] * y[i]; for (int l = 0; l + W < N; ++l) { float m = 0; for (int i = 0; i < W; ++i) m += x[i] * y[l + i]; const float q = m / std::sqrt(ex * ey); if (q > best) { best = q; b.c = h.c; b.p = at[l]; scale = std::sqrt(ex / ey); } ey += y[l + W] * y[l + W] - y[l] * y[l]; ey = std::max(ey, 1e-12f); } }
        fit = best; fitSum += best; ++fitN; if (!b.c) return false; b.gain = std::clamp(scale, .2f / b.c->r0, 4.f / b.c->r0); b.key = to; b.from = key; join = 0; joinBy = by; return true;
    }
public:
    float fit = 1; double fitSum = 0; int fitN = 0;
};
}
