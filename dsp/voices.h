/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - the recordings (written by tools/real/pack2.py): held tones and real steps from tone to tone of 11 men and 9 women, untouched but for their level.
 * Every piece knows its own pitch line, so that it can be sung at any key by turning its speed, and a held one the place where it can go round. */
#pragma once
#include "base.h"
namespace gh
{
struct Piece
{
    int singer = 0; bool step = false, first = false, o = false, wom = false; float loud = .5f, k0 = 60, k1 = 60, r0 = 1, r1 = 1, vib = 20; int at = 0, n = 0, lo = 0, hi = 0;      /* step: lo is the middle of the way, hi the end. held: it goes round between lo and hi. first: it begins as somebody really begins */
    std::vector<float> line;      /* every 10 ms. held: what is taken out of the pitch (the slow drift, and the vibrato as far as it is too wide). step: only the vibrato after the step */
    float pitch(double p) const { const double f = std::clamp(p / 240., 0., (double)line.size() - 1.001); const int i = (int)f; return line[(size_t)i] + (line[(size_t)i + 1] - line[(size_t)i]) * (float)(f - i); }
};
struct Singer { bool wom = false; std::vector<int> held, steps; float low = 48, high = 60; };
struct Tank
{
    static constexpr int TAPS = 12, PHASES = 512, EDGE = 64; static constexpr float VIB = 28; std::atomic<bool> ready {false}; std::vector<Piece> piece; std::vector<Singer> singer; std::vector<int16_t> pcm[2]; std::vector<float> kern;      /* VIB: cents (rms), a wider vibrato is brought down to it */
    bool parse(const char *d, size_t n)
    {
        size_t at = 0; auto get = [&](void *to, size_t b) { if (at + b > n) return false; std::memcpy(to, d + at, b); at += b; return true; }; char id[4]; int32_t ns = 0, np = 0; if (!get(id, 4) || std::memcmp(id, "GHV2", 4) || !get(&ns, 4) || !get(&np, 4) || ns < 1 || ns > 64 || np < 1 || np > 20000) return false;
        singer.assign((size_t)ns, {}); for (auto &s : singer) { uint8_t w; if (!get(&w, 1)) return false; s.wom = w != 0; s.low = 99; s.high = 0; } piece.assign((size_t)np, {});
        for (int i = 0; i < np; ++i) {
            auto &p = piece[(size_t)i]; uint8_t b[4]; float f[6]; int32_t v[5]; if (!get(b, 4) || !get(f, sizeof f) || !get(v, sizeof v) || b[0] >= ns || v[4] < 3 || v[4] > 4000) return false; std::vector<int16_t> c((size_t)v[4]); if (!get(c.data(), c.size() * 2)) return false;
            p.singer = b[0]; p.step = b[1]; p.first = b[2]; p.loud = (float)(b[3] & 127) / 100; p.o = b[3] >> 7; p.k0 = f[0]; p.k1 = f[1]; p.r0 = f[2]; p.r1 = f[3]; p.vib = f[4]; p.at = v[0]; p.n = v[1]; p.lo = v[2]; p.hi = v[3]; auto &s = singer[(size_t)p.singer]; p.wom = s.wom;
            const int m = v[4]; std::vector<float> x((size_t)m), y((size_t)m); for (int k = 0; k < m; ++k) x[(size_t)k] = (float)c[(size_t)k] * .004f; const int H = p.step ? 17 : 20; for (int k = 0; k < m; ++k) { float a = 0, w = 0; for (int j = -H; j <= H; ++j) { const float g = .5f + .5f * std::cos(PI * (float)j / (float)(H + 1)); a += g * x[(size_t)std::clamp(k + j, 0, m - 1)]; w += g; } y[(size_t)k] = a / w; }
            p.line.resize((size_t)m); const float over = std::max(0.f, 1 - VIB / std::max(1.f, p.vib)); for (int k = 0; k < m; ++k) { const float fast = x[(size_t)k] - y[(size_t)k]; p.line[(size_t)k] = p.step ? over * fast * smo(((float)k * 240 - (float)p.lo - 1800) / 2400) : p.k0 + .8f * y[(size_t)k] + over * fast; }
            (p.step ? s.steps : s.held).push_back(i); if (!p.step) { s.low = std::min(s.low, p.k0); s.high = std::max(s.high, p.k0); } }
        kern.resize((size_t)(PHASES * TAPS)); for (int q = 0; q < PHASES; ++q) { double sum = 0; float *k = &kern[(size_t)(q * TAPS)]; for (int t = 0; t < TAPS; ++t) { const double z = t - (TAPS / 2 - 1) - (q + .5) / PHASES, w = .5 + .5 * std::cos(PI * std::clamp(z / (TAPS / 2), -1., 1.)), a = PI * z * .96; k[t] = (float)((std::fabs(a) < 1e-9 ? 1 : std::sin(a) / a) * w); sum += k[t]; } for (int t = 0; t < TAPS; ++t) k[t] /= (float)sum * 32767.f; }
        return true;
    }
    /* after the sound is there */
    bool good() const { for (auto &p : piece) if ((size_t)(p.at + p.n + EDGE) > pcm[p.wom].size() || p.lo < 0 || p.hi > p.n) return false; return !piece.empty(); }
    float at(const Piece &p, double x) const { const int i = (int)x; if (i < TAPS || i > p.n) return 0; const float *k = &kern[(size_t)((int)((x - i) * PHASES) * TAPS)]; const int16_t *s = pcm[p.wom].data() + p.at + i - (TAPS / 2 - 1); float y = 0; for (int t = 0; t < TAPS; ++t) y += k[t] * (float)s[t]; return y; }
    float rough(const Piece &p, double x) const { const int i = (int)x; if (i < 4 || i > p.n - 4) return 0; const int16_t *s = pcm[p.wom].data() + p.at + i; return (float)((int)s[-2] + 2 * s[-1] + 2 * s[0] + 2 * s[1] + s[2]) * (1.f / 262136.f); }      /* dull and quick, only to find the place where two pieces fit */
};
}
