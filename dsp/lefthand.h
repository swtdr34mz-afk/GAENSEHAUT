/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - the left hand gives the chords, as in LAPIDAR (from where these rules come). One finger is the chord it has in the key, two are filled in, three or more are exactly what is held, the
 * lowest one in the bass. The choir changes when the hand does and stops with it. Seconds; no memory is taken. */
#pragma once
#include <algorithm>
#include <cmath>
#include "scales.h"
namespace gh
{
struct LeftHand
{
    int fixed = 0, scale = 0; bool wide = false;      /* the key as in Follow; wide: GOSPEL, a finger or two bring the seventh along */
    unsigned set = 0; int root = 0, bass = 0, third = -1; bool on = false; float vel = .7f;      /* what the hand holds now: tones, what they are built on, the lowest one */
    bool changed = false, struck = false, let = false;      /* out of the last step: another chord; the keys came down anew; the hand is up */
    int home = -1; bool dark = false;      /* the key heard from the chords: its major root; the first chord was a minor one */

    void reset() { const LeftHand o = *this; *this = LeftHand(); fixed = o.fixed; scale = o.scale; wide = o.wide; }
    int keys() const { return n; }
    void press(int k, float v) { if (k < 0 || k > 127 || down[k]) return; down[k] = true; born[k] = clock; if (n++ == 0) { anew = true; vel = v; } else vel = std::max(vel, v); gather = n == 1 ? GATHER : std::max(gather, GATHER); }
    void lift(int k) { if (k < 0 || k > 127 || !down[k]) return; down[k] = false; if (--n > 0) { if (gather <= 0) again = .12; } }
    void look() { if (n > 0) again = 1e-6; }      /* (FOLLOW or the key has been changed under the hand) */
    /* grace: how long the hand may be up between two chords before the choir stops */
    void run(double dt, double grace)
    {
        changed = struck = let = false; clock += dt; if (n == 0 && !on) rest += dt;
        if (again > 0 && (again -= dt) <= 0) { again = 0; if (n > 0 && gather <= 0) take(true); }
        if (gather > 0 && (gather -= dt) <= 0) { gather = 0; if (n > 0) take(false); }
        if (on && n == 0 && gather <= 0) { up += dt; if (up > grace) { on = false; let = true; set = 0; } } else up = 0;
    }
private:
    static constexpr double GATHER = .022;
    bool down[128] = {}, anew = false; double born[128] = {}, clock = 0, gather = 0, again = 0, up = 0, rest = 99; int n = 0;
    struct Seen { int root = 0; unsigned triad = 0; } seen[8]; int nseen = 0;
    static unsigned bit(int i) { return 1u << (((i % 12) + 12) % 12); }
    static unsigned major(int k) { unsigned m = 0; for (int i : {0, 2, 4, 5, 7, 9, 11}) m |= bit(k + i); return m; }
    unsigned tones() const { if (!fixed) return major(std::max(0, home)); unsigned m = 0; for (int s : scales::SCALES[scale].st) m |= bit(fixed - 1 + s); return m; }
    /* the white keys, C major and A minor, until the last chords clearly belong to another key */
    static float fits(int k, const Seen &c) { const unsigned m = major(k); if ((m & c.triad) == c.triad) return 1; if (m & bit(c.root)) return .6f; const int i = (c.root - k + 12) % 12; return i == 10 || i == 8 || i == 3 ? .5f : 0; }
    void hear()
    {
        const bool min = (set & bit(root + 3)) && !(set & bit(root + 4)); const Seen c {root, set & (bit(root) | bit(root + (min ? 3 : 4)) | bit(root + 7))}; if (home < 0) { home = 0; dark = min; }
        if (rest > 6 && fits(home, c) < 1) nseen = 0; rest = 0; if (nseen > 0 && seen[0].triad == c.triad) return; for (int i = 7; i > 0; --i) seen[i] = seen[i - 1]; seen[0] = c; nseen = std::min(8, nseen + 1);
        auto sum = [&](int k) { float a = 0; for (int i = 0; i < nseen; ++i) a += fits(k, seen[i]); const int f = k * 7 % 12; return a - .12f * (float)std::min(f, 12 - f); }; int best = home; float w = sum(home) + .6f; for (int k = 0; k < 12; ++k) { const float q = sum(k); if (q > w + .01f) { w = q; best = k; } } if (best != home) { home = best; dark = min; }
    }
    unsigned finger(int &r) const
    {
        const unsigned m = tones(); auto in = [&](int i) { return (m & bit(r + i)) != 0; };
        if (!in(0) || in(4)) return bit(r) | bit(r + 4) | bit(r + 7); if (!in(7) && in(6)) { r = (r + (in(8) ? 8 : 5)) % 12; return bit(r) | bit(r + 4) | bit(r + 7) | bit(r + 10); } return bit(r) | bit(r + 3) | bit(r + 7);
    }
    unsigned pair(int low, int high, int &r) const
    {
        const int i = (high - low + 12) % 12; const unsigned both = bit(low) | bit(high); r = low; auto thirdOf = [&](int q) { int z = q; const unsigned f = finger(z); return z != q ? bit(q + 3) : f & (bit(q + 3) | bit(q + 4)); };
        if (i == 3) { int z = low; const unsigned f = finger(z); if (z != low) { r = z; return f; } return both | bit(low + 7); } if (i == 4) return both | bit(low + 7); if (i == 8 || i == 9) { r = high; return both | bit(high + 7); }
        if (i == 7 || i == 10 || i == 11) return both | thirdOf(low); if (i == 5) { r = high; return both | thirdOf(high); } return finger(r);
    }
    /* a chord that has a name; its root, or -1 */
    static int named(unsigned s, int low)
    {
        static const int K[][5] = {{4, 7, -1}, {3, 7, -1}, {4, 7, 10, -1}, {4, 7, 11, -1}, {3, 7, 10, -1}, {3, 7, 11, -1}, {4, 7, 2, -1}, {3, 7, 2, -1}, {5, 7, -1}, {2, 7, -1}, {3, 6, -1}, {4, 8, -1}, {3, 6, 10, -1}, {3, 6, 9, -1}, {4, 7, 9, -1}, {3, 7, 9, -1}, {5, 7, 10, -1}, {4, 7, 10, 2, -1}, {4, 7, 11, 2, -1}, {3, 7, 10, 2, -1}, {4, 10, -1}, {3, 10, -1}, {4, 11, -1}};
        for (auto &k : K) for (int i = 0; i < 12; ++i) { const int r = (low + i) % 12; unsigned m = bit(r); for (int j = 0; k[j] >= 0; ++j) m |= bit(r + k[j]); if (m == s) return r; } return -1;
    }
    struct Read { unsigned set = 0; int root = 0, bass = 0; bool good = false; };
    Read read(const bool *q) const
    {
        Read a; int p[2] = {}, c = 0, low = -1; for (int i = 0; i < 128; ++i) if (q[i]) { if (low < 0) low = i; if (!(a.set & bit(i))) { if (c < 2) p[c] = i % 12; ++c; a.set |= bit(i); } } if (c == 0) return a;
        if (c > 2) { a.bass = low % 12; const int r = named(a.set, a.bass); a.good = r >= 0; a.root = r < 0 ? a.bass : r; return a; }
        int r = p[0]; a.set = c == 1 ? finger(r) : pair(p[0], p[1], r); a.root = a.bass = r; a.good = true;
        if (wide) { const unsigned m = tones(); const bool min = (a.set & bit(r + 3)) != 0, max = (a.set & bit(r + 4)) != 0; if (!(a.set & (bit(r + 10) | bit(r + 11)))) { const int t = fixed ? fixed - 1 : std::max(0, home); if (min && (m & bit(r + 10))) a.set |= bit(r + 10); else if (max && (r == t || !(m & bit(r)))) { if (m & bit(r + 2)) a.set |= bit(r + 2); } else if (max && (m & bit(r + 10))) a.set |= bit(r + 10); else if (max && (m & bit(r + 11))) a.set |= bit(r + 11); } }
        return a;
    }
    /* played bound, the old finger still lies on its key when the new one comes: then only the new ones count. What is still held together a moment later was meant so */
    void take(bool settled)
    {
        Read now = read(down); if (!settled) { bool young[128] = {}; int y = 0, o = 0; for (int i = 0; i < 128; ++i) if (down[i]) { if (clock - born[i] < .12) { young[i] = true; ++y; } else ++o; } if (y > 0 && o > 0) { if (!(o >= 3 && y == 1 && now.good)) now = read(young); again = .35; } }
        else if (on && (!now.good || (now.set == set && now.bass == bass))) return;
        changed = !on || now.set != set || now.bass != bass; struck = anew; anew = false; on = true; set = now.set; root = now.root; bass = now.bass; third = set & bit(root + 4) ? (root + 4) % 12 : set & bit(root + 3) ? (root + 3) % 12 : -1; if (!fixed) hear();
    }
};
}
