/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - FOLLOW: one hand plays the melody, the choir finds what belongs under it. Rounds of chords with a way home (rounds.h), in the time of the song; the melody never chooses the chords
 * (a new chord for every tone sounded unnatural in WINDBEUTEL, from where this comes). Who holds a chord of three keys or more is the conductor: then the choir sings that one.
 * That is how it goes when the choir finds the chords by itself (the menu). Usually the left hand gives them (`hand`, lefthand.h): then nothing begins and nothing changes but by the player.
 * CANON: two voices sing the same melody again, two chords and four chords later, over a ground that comes round every four chords. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "rounds.h"
#include "lefthand.h"
namespace gh
{
struct Follow
{
    enum Style { OFF, CHORALE, GOSPEL, CANON };
    struct Harmony { int root = -1, n = 0, pc[7] = {}, third = -1; bool operator==(const Harmony &o) const { if (root != o.root || n != o.n) return false; for (int i = 0; i < n; ++i) if (pc[i] != o.pc[i]) return false; return true; } };
    struct Clock { double bpm = 120, ppq = 0, bar = 0; int beats = 4; bool runs = false; };
    struct Echo { double at; int key; float vel; bool on; };
    bool brief = false; int style = OFF, fixed = 0, scale = 0, song = 0;      /* fixed: 0 finds the key itself, 1..12 C to B, then in this scale */
    int key = -1, bar = 0; bool going = false; double barLen = 4;      /* key: 0..11 major, 12..23 minor. barLen: beats of one chord */
    Harmony now; bool hand = false; LeftHand left; bool struck = false, rest = false;      /* struck: the same chord, but played again. rest: the hand is up, the chord ends */
    /* what came out of the last step */
    bool fresh = false, over = false, cut = false; int calls = 0; struct Call { int who, key, sing; float vel; bool on; } call[24];      /* sing: the key bent to the chord, when a long tone would bite */

    void reset() { const Follow o = *this; *this = Follow(); hand = o.hand; left = o.left; left.reset(); style = o.style; fixed = o.fixed; scale = o.scale; song = o.song; }
    void noteOn(int k, float v) { for (auto &h : held) if (h.key == k) h.key = -1; Tone *t = &held[0]; for (auto &h : held) { if (h.key < 0) { t = &h; break; } if (h.age > t->age) t = &h; } *t = {k, 0}; hist[mod(k)] += .5f; listen(); silent = 0; if (style == CANON) keep(k, v, true); }
    void noteOff(int k) { for (auto &h : held) if (h.key == k) { h.key = -1; if (style == CANON) keep(k, 0, false); } }
    bool rubs(int k) const { for (auto &h : held) if (h.key >= 0 && (mod(h.key - k) == 1 || mod(k - h.key) == 1)) return true; return false; }
    /* from the lowest to the highest tone the canon still has to sing */
    bool span(int &lo, int &hi) const { lo = 999; hi = -1; for (auto &e : echo) if (e.key >= 0 && e.on) { lo = std::min(lo, e.key); hi = std::max(hi, e.key); } return hi >= 0; }
    double per(const Clock &c) const { return std::max(20., c.bpm) / 60; }
    void run(float dt, const Clock &c)
    {
        fresh = over = struck = rest = cut = false; calls = 0; bool any = false; int n = 0; for (auto &h : held) if (h.key >= 0) { any = true; ++n; h.age += dt; if (h.age < 1) hist[mod(h.key)] += dt; } silent = any ? 0 : silent + dt;
        const float fade = std::exp(-dt / 25.f); if (any) for (auto &h : hist) h *= fade; else if (silent > 6) { std::fill(hist, hist + 12, 0.f); if (!fixed) key = -1; } if (fixed) key = -1;
        if (hand != wasHand) { if (going) { over = true; stop(); } wasHand = hand; left.on = false; left.look(); }
        if (hand) { byLeftHand(dt, c); return; }
        if (style != last || c.runs != ran) { if (going) { over = true; stop(); } last = style; ran = c.runs; }
        if (style == OFF) { going = false; return; }
        const double q = per(c), was = beat, meter = c.runs && c.beats >= 2 && c.beats <= 7 ? (c.beats < 3 ? 4 : c.beats) : 4; const double sec = meter / q; barLen = meter * (sec < (style == GOSPEL ? 2.8 : style == CANON ? 1.9 : 2.4) ? 2 : 1);
        if (closing && any) { closing = false; going = false; }
        if (!going) {
            if (!any) return;
            going = true; closing = false; own = key; home = 0; bar = -1; byHand = false; now = {};
            if (c.runs) { const bool same = c.beats > 0 && std::fmod((double)c.beats, meter) == 0; shift = same ? c.bar : std::round(c.ppq); beat = c.ppq - shift; if (same) { const double in = beat - meter * std::floor(beat / meter); home = meter * std::floor(beat / meter); if (in > .45) home += meter; } } else { shift = 0; beat = 0; } }
        else { beat = c.runs ? c.ppq - shift : beat + dt * q; if (std::fabs(beat - was) > .5 + 4 * dt * q) for (auto &e : echo) e.key = -1; }
        if (closing) { if (amenAt > 0 && beat >= amenAt) { amenAt = 0; now = made(rounds::amen(tab(), kind(), true)); fresh = true; } if (beat > endAt) { over = true; stop(); } return; }
        const int at = std::max(0, (int)std::floor((beat - home) / barLen + 1e-6)), len = rounds::length(tab(), kind(), song); if (at != bar) gives = false;
        Harmony h = chordOf(at); if (style != CANON && n >= 3) { hands(h); byHand = true; handsAge = 0; } else if (byHand) { handsAge += dt; if (handsAge < (n == 0 ? 1.4f : .5f) && now.root >= 0) h = now; else byHand = false; }
        if (at != bar) { const bool newBar = bar >= 0; bar = at;
            if (newBar && !any && silent * q > 1.9 && !pending()) { closing = fresh = true; const int away = now.root < 0 ? 0 : mod(now.root - root()); const bool amen = !byHand && away != 5 && away != 7 && away != 11 && away != 1; now = made(rounds::amen(tab(), kind(), !amen)); amenAt = amen ? beat + std::max(barLen * .5, 1.8 * q) : 0; endAt = std::max(amenAt, beat) + std::max(2.4, 2.2 * q); return; }
            if (!fixed && any && key >= 0 && (at < 2 || at % (style == CANON ? 4 * len : len) == 0)) { own = key; if (!byHand) h = chordOf(at); } }
        /* a colour gives way as soon as the melody rubs against it, and stays away until the next chord */
        if (!byHand && !gives && bites(h)) { gives = true; h = chordOf(at); }
        if (!(h == now) && (style == CANON || n < 3 || settled())) { now = h; fresh = true; }
        if (style == CANON) sing(was, q);
    }
private:
    void sing(double was, double q) { for (auto &e : echo) if (e.key >= 0) { for (int w = 0; w < 2; ++w) { const double t = e.at + LATER[w] * barLen; if (t > was && t <= beat && calls < 24) call[calls++] = {w, e.key, e.on ? fit(e, q) : e.key, e.vel, e.on}; } if (e.at + (LATER[1] + .1) * barLen < beat) e.key = -1; } }
    bool wasHand = false;
    void byLeftHand(float dt, const Clock &c)
    {
        const double q = per(c), was = beat, meter = c.runs && c.beats >= 2 && c.beats <= 7 ? (c.beats < 3 ? 4 : c.beats) : 4, sec = meter / q; barLen = meter * (sec < 1.9 ? 2 : 1); const bool jump = c.runs != ran; ran = c.runs;
        left.fixed = fixed; left.scale = scale; left.wide = style == GOSPEL; if (style != last) { if (going) { over = true; stop(); } last = style; left.look(); left.on = false; } if (fixed != lastFixed || scale != lastScale) { lastFixed = fixed; lastScale = scale; left.look(); }
        left.run(dt, brief ? 0 : .11); if (!fixed) key = left.home < 0 ? -1 : left.dark ? (left.home + 9) % 12 + 12 : left.home; if (style == OFF) { going = false; return; }
        beat = c.runs ? c.ppq : beat + dt * q; if (jump || std::fabs(beat - was) > .5 + 4 * dt * q) clear();
        if (left.let) { rest = true; now = {}; }
        if (left.on && (left.changed || left.struck || song != lastSong)) { Harmony h; h.root = left.bass; h.third = left.third; for (int i = 0; i < 12 && h.n < 7; ++i) if (left.set >> ((h.root + i) % 12) & 1) h.pc[h.n++] = (h.root + i) % 12; struck = left.struck; now = h; fresh = true; } lastSong = song;
        if (style == CANON) sing(was, q); const bool will = left.on || pending(); if (going && !will) over = true; if (!will) now = {}; going = will;
    }
    int lastSong = 0, lastFixed = 0, lastScale = 0;
    struct Tone { int key = -1; float age = 99; }; Tone held[12]; float hist[12] = {}, silent = 99; double beat = 0, shift = 0, home = 0, endAt = 0; double amenAt = 0; float handsAge = 9; bool gives = false; static constexpr double LATER[2] = {2, 4}; int own = 0, last = -1, echoAt = 0; bool ran = false, closing = false, byHand = false; Echo echo[192] = {}; bool cleared = clear();
    bool clear() { cut = true; for (auto &e : echo) e.key = -1; return true; }
    static int mod(int k) { return ((k % 12) + 12) % 12; }
    void stop() { going = closing = gives = false; amenAt = 0; now = {}; bar = -1; clear(); }
    void keep(int k, float v, bool on) { echo[echoAt] = {beat, k, v, on}; echoAt = (echoAt + 1) % 192; }
    bool pending() const { if (style != CANON) return false; for (auto &e : echo) if (e.key >= 0 && !e.on && e.at + LATER[1] * barLen > beat) return true; return false; }
    /* the follower sings what the leader sang; only a long tone that would rub against the chord goes to the tone of the chord beside it, as the answer in a fugue does */
    int fit(const Echo &e, double q) const { double end = 1e18; for (auto &o : echo) if (o.key == e.key && !o.on && o.at > e.at) end = std::min(end, o.at); if ((end - e.at) / q < .40) return e.key; bool in = false; int go = 0; for (int i = 0; i < now.n; ++i) { const int d = mod(now.pc[i] - e.key); in |= d == 0; if (d == 11) go = -1; else if (d == 1 && go == 0) go = 1; } return in ? e.key : e.key + go; }
    bool bites(const Harmony &h) const { for (auto &t : held) if (t.key >= 0 && t.age > .10f) { bool in = false, rub = false; for (int i = 0; i < h.n; ++i) { const int d = mod(t.key - h.pc[i]); in |= d == 0; rub |= d == 1 || d == 11; } if (rub && !in) return true; } return false; }
    bool settled() const { float y = 99; for (auto &h : held) if (h.key >= 0) y = std::min(y, h.age); return y > .045f; }
    int root() const { return fixed ? fixed - 1 : std::max(own, 0) % 12; } int kind() const { return fixed ? scale : own >= 12 ? scales::MINOR : scales::MAJOR; }
    int tab() const { return style == CANON ? rounds::CANON : style == GOSPEL ? rounds::GOSPEL : rounds::CHORALE; }
    Harmony made(const rounds::Chord &c) const { Harmony h; h.root = mod(root() + c.root); h.third = c.third < 0 ? -1 : mod(root() + c.third); h.n = c.n; for (int i = 0; i < c.n; ++i) h.pc[i] = mod(root() + c.pc[i]); return h; }
    Harmony chordOf(int b) const { return made(rounds::chord(tab(), kind(), song, b, gives)); }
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
