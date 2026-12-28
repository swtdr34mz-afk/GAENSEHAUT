/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - FOLLOW: one hand plays the melody, the choir finds what belongs under it. Rounds of eight chords with a way home, in the time of the song; the melody never chooses the chords
 * (a new chord for every tone sounded unnatural in WINDBEUTEL, from where this comes). Who holds a chord of three keys or more is the conductor: then the choir sings that one. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "scales.h"
namespace gh
{
struct Follow
{
    enum Style { OFF, CHORALE, RITUAL, CANON };
    struct Harmony { int root = -1, n = 0, pc[7] = {}, third = -1; bool operator==(const Harmony &o) const { if (root != o.root || n != o.n) return false; for (int i = 0; i < n; ++i) if (pc[i] != o.pc[i]) return false; return true; } };
    struct Clock { double bpm = 120, ppq = 0, bar = 0; int beats = 4; bool runs = false; };
    struct Echo { double at; int key; float vel; bool on; };
    int style = OFF, fixed = 0, scale = 0, song = 0;      /* fixed: 0 finds the key itself, 1..12 C to B, then in this scale */
    int key = -1, bar = 0; bool going = false; double barLen = 4;      /* key: 0..11 major, 12..23 minor. barLen: beats of one chord */
    Harmony now;
    /* what came out of the last step */
    bool fresh = false, over = false; float hit = 0; bool heavy = false; int calls = 0; struct Call { int who, key; float vel; bool on; } call[24];

    void reset() { const Follow o = *this; *this = Follow(); style = o.style; fixed = o.fixed; scale = o.scale; song = o.song; }
    void noteOn(int k, float v) { for (auto &h : held) if (h.key == k) h.key = -1; Tone *t = &held[0]; for (auto &h : held) { if (h.key < 0) { t = &h; break; } if (h.age > t->age) t = &h; } *t = {k, 0}; hist[mod(k)] += .5f; listen(); silent = 0; if (style == CANON) keep(k, v, true); }
    void noteOff(int k) { for (auto &h : held) if (h.key == k) { h.key = -1; if (style == CANON) keep(k, 0, false); } }
    bool rubs(int k) const { for (auto &h : held) if (h.key >= 0 && (mod(h.key - k) == 1 || mod(k - h.key) == 1)) return true; return false; }
    bool ending() const { return closing; }      /* the last chord, at home */
    double per(const Clock &c) const { return std::max(20., c.bpm) / 60; }
    void run(float dt, const Clock &c)
    {
        fresh = over = heavy = false; hit = 0; calls = 0; bool any = false; int n = 0; for (auto &h : held) if (h.key >= 0) { any = true; ++n; h.age += dt; if (h.age < 1) hist[mod(h.key)] += dt; } silent = any ? 0 : silent + dt;
        const float fade = std::exp(-dt / 25.f); if (any) for (auto &h : hist) h *= fade; else if (silent > 6) { std::fill(hist, hist + 12, 0.f); if (!fixed) key = -1; } if (fixed) key = -1;
        if (style != last || c.runs != ran) { if (going) { over = true; stop(); } last = style; ran = c.runs; }
        if (style == OFF) { going = false; return; }
        const double q = per(c), was = beat, meter = c.runs && c.beats >= 2 && c.beats <= 7 ? (c.beats < 3 ? 4 : c.beats) : 4; const double sec = meter / q; barLen = meter * (sec < (style == RITUAL ? 1.6 : 2.4) ? 2 : 1);
        if (closing && any) { closing = false; going = false; }
        if (!going) {
            if (!any) return;
            going = true; closing = false; own = key; home = 0; bar = -1; byHand = false; eights = -1000000000L; now = {};
            if (c.runs) { const bool same = c.beats > 0 && std::fmod((double)c.beats, meter) == 0; shift = same ? c.bar : std::round(c.ppq); beat = c.ppq - shift; if (same) { const double in = beat - meter * std::floor(beat / meter); home = meter * std::floor(beat / meter); if (in > .45) home += meter; } } else { shift = 0; beat = 0; } }
        else { beat = c.runs ? c.ppq - shift : beat + dt * q; if (std::fabs(beat - was) > .5 + 4 * dt * q) { eights = (long)std::floor(beat * 2) - 1; for (auto &e : echo) e.key = -1; } }
        if (closing) { if (beat > endAt) { over = true; stop(); } return; }
        /* RITUAL knows what comes and breathes in before it: a short tone needs a moment to rise */
        const double ahead = style == RITUAL ? .062 * q : 0, b = beat + ahead; const int at = std::max(0, (int)std::floor((b - home) / barLen + 1e-6));
        Harmony h = style == CANON ? drone() : chordOf(at); if (n >= 3 && style != CANON) { hands(h); byHand = true; handsAge = 0; } else if (byHand) { handsAge += dt; if (handsAge < (n == 0 ? 1.4f : .5f) && now.root >= 0) h = now; else byHand = false; }
        if (at != bar) { const bool newBar = bar >= 0; bar = at; if (newBar && !any && silent * q > 1.9 && !pending()) { if (!byHand) now = home9(); fresh = true; closing = true; endAt = beat + (style == RITUAL ? 3. : 2.4); return; } if (!fixed && key >= 0 && (at < 2 || at % scales::LONG == 0)) { own = key; if (!byHand) h = style == CANON ? drone() : chordOf(at); } }
        if (!(h == now) && (style != CHORALE || n < 3 || settled())) { now = h; fresh = true; }
        if (style == RITUAL) { const long e = (long)std::floor((b - home) * 8 / barLen + 1e-6); if (e != eights && e >= 0) { eights = e; const int i = (int)(((e % 8) + 8) % 8); static const float ODD[8] = {1.f, 0, 0, .80f, 0, 0, .88f, 0}, EVEN[8] = {1.f, 0, 0, .80f, 0, 0, .88f, .70f}, FILL[8] = {1.f, 0, .80f, .75f, .90f, 0, .90f, .95f}; const float *p = at % 4 == 3 ? FILL : at & 1 ? EVEN : ODD; hit = p[i]; heavy = i == 0; } }
        if (style == CANON) for (auto &e : echo) if (e.key >= 0) { static const double WAY[scales::SONGS][2] = {{1, -1}, {1, 2}, {.5, 1}}; for (int w = 0; w < 2; ++w) { const double d = WAY[song][w]; if (d < 0) continue; const double t = e.at + d * barLen; if (t > was && t <= beat && calls < 24) call[calls++] = {w, e.key, e.vel, e.on}; } if (e.at + 2.1 * barLen < beat) e.key = -1; }
    }
private:
    struct Tone { int key = -1; float age = 99; }; Tone held[12]; float hist[12] = {}, silent = 99; double beat = 0, shift = 0, home = 0, endAt = 0; float handsAge = 9; long eights = 0; int own = 0, last = -1, echoAt = 0; bool ran = false, closing = false, byHand = false; Echo echo[96] = {}; bool cleared = clear();
    bool clear() { for (auto &e : echo) e.key = -1; return true; }
    static int mod(int k) { return ((k % 12) + 12) % 12; }
    void stop() { going = closing = false; now = {}; bar = -1; clear(); }
    void keep(int k, float v, bool on) { echo[echoAt] = {beat, k, v, on}; echoAt = (echoAt + 1) % 96; }
    bool pending() const { if (style != CANON) return false; const double w = (song == 1 ? 2 : 1) * barLen; for (auto &e : echo) if (e.key >= 0 && !e.on && e.at + w > beat) return true; return false; }
    bool settled() const { float y = 99; for (auto &h : held) if (h.key >= 0) y = std::min(y, h.age); return y > .045f; }
    int root() const { return fixed ? fixed - 1 : std::max(own, 0) % 12; } int kind() const { return fixed ? scale : own >= 12 ? scales::MINOR : scales::MAJOR; }
    Harmony chordOf(int b) const { const auto q = scales::chord(kind(), style == RITUAL, song, b); Harmony h; h.root = (root() + q.root) % 12; h.third = (h.root + (q.kind == scales::MIN ? 3 : 4)) % 12; h.pc[0] = h.root; h.pc[1] = h.third; h.pc[2] = (h.root + 7) % 12; h.n = 3; return h; }
    Harmony home9() const { Harmony h; h.root = root(); h.third = (h.root + (scales::SCALES[kind()].st[2])) % 12; h.pc[0] = h.root; h.pc[1] = h.third; h.pc[2] = (h.root + 7) % 12; h.n = style == CANON ? 1 : 3; if (style == CANON) return drone(); return h; }
    Harmony drone() const { Harmony h; h.root = root(); h.pc[0] = h.root; h.pc[1] = (h.root + 7) % 12; h.n = 2; return h; }
    /* the keys that are held are the chord, the lowest one is its bass */
    void hands(Harmony &h) const { int low = 999; bool on[12] = {}; int n = 0; for (auto &q : held) if (q.key >= 0) { low = std::min(low, q.key); if (!on[mod(q.key)]) { on[mod(q.key)] = true; ++n; } } if (n < 3) return; h = {}; h.root = mod(low); for (int i = 0; i < 12 && h.n < 7; ++i) if (on[mod(h.root + i)]) { h.pc[h.n++] = mod(h.root + i); if (i == 3 || i == 4) h.third = mod(h.root + i); } }
    /* the key: how the tones of the last while are spread, against what a major and a minor piece use (Krumhansl) */
    void listen()
    {
        if (fixed) return;
        static const float P[2][12] = {{6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f}, {6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f}};
        float m = 0; for (float h : hist) m += h / 12; const float little = std::exp(-12 * m / 3.f); static const float EASY[24] = {.20f, 0, .04f, 0, 0, .14f, 0, .16f, 0, 0, 0, 0, .10f, 0, .30f, 0, .24f, 0, 0, .10f, 0, .32f, 0, .04f};      /* who has only played a few tones most likely stays on the white keys, and a choir like this one likes minor */
        float best = -9, mine = -9; int at = 0;
        for (int k = 0; k < 24; ++k) { const float *p = P[k / 12]; float pm = 0; for (int i = 0; i < 12; ++i) pm += p[i] / 12; float a = 0, b = 0, d = 0; for (int i = 0; i < 12; ++i) { const float x = hist[(i + k) % 12] - m, y = p[i] - pm; a += x * y; b += x * x; d += y * y; } const float s = a / std::sqrt(b * d + 1e-9f) + (k >= 12 ? .02f : 0.f) + little * EASY[k]; if (k == key) mine = s; if (s > best) { best = s; at = k; } }
        if (key < 0 || best > mine + .05f * (1 - little)) key = at;
    }
};
}
