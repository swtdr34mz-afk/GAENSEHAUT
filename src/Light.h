/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (GAENSEHAUT) */
/* The sun behind the choir, out of three pictures: no rays (a part of the choir), some sun (women and men), full light (all together). Their differences are the light: it comes in at the
 * window, spreads into the room and shimmers. As accepted on 28.12.2026 (docs/light0-2.jpg). Works on plain memory, away from the window's own thread. */
#pragma once
#include "Pictures.h"
#include "Places.h"
#include <random>
namespace light {
struct Layers      /* everything at the window's size */
{
    int w = 0, h = 0, hw = 0, hh = 0; std::vector<uint8_t> base, book, edge; std::vector<int16_t> d1, d2; std::vector<float> bg, win, away, nearHalf; std::vector<int16_t> angle; float sc = 1; std::vector<float> tab[3], cloud[4];
    static constexpr int NA = 1500, CW = 240, CH = 100; static constexpr float CX = 750, CY = 34; struct Mote { float x, y, vx, vy, s, p, o; }; std::vector<Mote> dust;
    void make(double px)
    {
        sc = (float)px; w = juce::jmax(16, juce::roundToInt(1500 * px)); h = juce::jmax(16, juce::roundToInt(places::SCENE_H * px)); hw = w / 2 + 1; hh = h / 2 + 1; const auto n = (size_t)(w * h); pics::Rgb s[3], b; pics::Rgb before, al;
        pics::each(6, [&](int i) { if (i < 3) s[i] = pics::sized("s" + juce::String(i) + "_jpg", w, h); else if (i == 3) { const auto g = pics::grey(pics::load("before_png")); before.p.resize(n); pics::scale(g.p.data(), g.w, g.h, g.w, before.p.data(), w, h, 1); }
            else if (i == 4) { const auto full = pics::unpack(pics::load("dark_jpg")); const int bh = juce::jmax(1, h - juce::roundToInt(places::BOOK_Y * px)), rows = juce::roundToInt((double)(places::SCENE_H - places::BOOK_Y) / (1000 - places::BOOK_Y) * full.h); b.w = w; b.h = bh; b.p.resize((size_t)(w * bh * 3)); pics::scale(full.p.data(), full.w, rows, full.w * 3, b.p.data(), w, bh, 3); }
            else { const auto g = pics::grey(pics::load("edge_png")); const int bh = juce::jmax(1, h - juce::roundToInt(places::BOOK_Y * px)); al.p.resize((size_t)(w * bh)); pics::scale(g.p.data(), g.w, g.h, g.w, al.p.data(), w, bh, 1); } });
        base = s[0].p; d1.resize(n * 3); d2.resize(n * 3); for (size_t i = 0; i < n * 3; i++) { d1[i] = (int16_t)(s[1].p[i] - s[0].p[i]); d2[i] = (int16_t)(s[2].p[i] - s[1].p[i]); } book = b.p; edge = al.p;
        bg.resize(n); win.resize(n); away.resize(n); auto ell = [](float x, float y, float cx, float cy, float a, float c, float s_) { const float q = juce::jmax(0.f, std::hypot((x - cx) / a, (y - cy) / c) - 1) / s_; return std::exp(-q * q); };
        pics::each(h, [&](int y) { for (int x = 0; x < w; x++) { const auto i = (size_t)(y * w + x); const float X = ((float)x + .5f) / sc, Y = ((float)y + .5f) / sc; bg[i] = 1 - before.p[i] / 255.f; away[i] = .6f * juce::jmin(1.f, std::hypot(X - CX, Y - CY) / 820); win[i] = Y > 130 ? 0 : juce::jlimit(0.f, 1.f, ell(X, Y, 750, 20, 104, 100, .06f) + ell(X, Y, 580, 72, 40, 92, .10f) + ell(X, Y, 918, 72, 40, 92, .10f)) * bg[i] * juce::jlimit(0.f, 1.f, (130 - Y) / 60); } });
        angle.resize((size_t)(hw * hh)); nearHalf.resize((size_t)(hw * hh)); for (int y = 0; y < hh; y++) for (int x = 0; x < hw; x++) { const float X = (2 * (float)x + .5f) / sc - CX, Y = (2 * (float)y + .5f) / sc - CY; angle[(size_t)(y * hw + x)] = (int16_t)juce::jlimit(0, NA - 1, (int)((round(Y, X) + .25f) / (3.14159265f + .5f) * (NA - 1))); nearHalf[(size_t)(y * hw + x)] = juce::jlimit(0.f, 1.f, (std::hypot(X, Y) - 70) / 110); }
        std::mt19937 r(5); std::uniform_real_distribution<float> u(0, 1); std::normal_distribution<float> g(0, 1); const int N[3] = { 11, 24, 52 }; for (int q = 0; q < 3; q++) { tab[q].resize((size_t)(400 * N[q])); for (auto &v : tab[q]) v = u(r); }
        const float sig[4] = { 2.4f, 2.4f, 4, 4 }; for (int q = 0; q < 4; q++) { std::vector<float> a((size_t)(CW * CH)), t(a.size()); for (auto &v : a) v = u(r); const int R = (int)(3 * sig[q]); auto blur = [&](int dx, int dy) { for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { float v = 0, z = 0; for (int k = -R; k <= R; k++) { const int X = x + k * dx, Y = y + k * dy; if (X < 0 || Y < 0 || X >= CW || Y >= CH) continue; const float c = std::exp(-.5f * (float)(k * k) / (sig[q] * sig[q])); v += c * a[(size_t)(Y * CW + X)]; z += c; } t[(size_t)(y * CW + x)] = v / z; } a.swap(t); }; blur(1, 0); blur(0, 1); float m = 0, sd = 0; for (float v : a) m += v; m /= (float)a.size(); for (float v : a) sd += (v - m) * (v - m); sd = std::sqrt(sd / (float)a.size()); for (float &v : a) v = (v - m) / sd; cloud[q] = a; }
        dust.clear(); for (int i = 0; i < 260; i++) { const float z = u(r); dust.push_back({ 40 + 1420 * u(r), 610 * u(r), 5 * g(r), -4 + 5 * g(r), .5f + 1.6f * z * z * z, 6.28f * u(r), .5f + 1.3f * u(r) }); }
    }
    /* how bright each ray is at this moment, 0..1 */
    void rays(float t, float off, float *o) const
    {
        static const int N[3] = { 11, 24, 52 }; static const float W[3] = { .50f, .32f, .18f }, SP[3] = { .20f, .31f, .46f }, DR[3] = { .07f, -.11f, .15f }; float a[NA] = {};
        for (int q = 0; q < 3; q++) { const int n = N[q]; const float tt = t * SP[q] + off; const int i = (int)tt; float k = tt - (float)i; k = k * k * (3 - 2 * k); const float *A = &tab[q][(size_t)(i % 400 * n)], *B = &tab[q][(size_t)((i + 1) % 400 * n)]; for (int j = 0; j < NA; j++) { float x = (float)j / (NA - 1) * (float)n + DR[q] * t; x -= (float)n * std::floor(x / (float)n); const int c = juce::jmin(n - 1, (int)x); float g = x - (float)c; g = g * g * (3 - 2 * g); const int d = (c + 1) % n; a[j] += W[q] * ((A[c] * (1 - k) + B[c] * k) * (1 - g) + (A[d] * (1 - k) + B[d] * k) * g); } }
        for (int j = 0; j < NA; j++) { float s = 0; for (int k = -4; k <= 4; k++) s += a[juce::jlimit(0, NA - 1, j + k)]; o[j] = juce::jlimit(0.f, 1.f, (s / 9 - .28f) / .44f); }
    }
    /* the direction seen from the window: 0 to the right, pi to the left, and on without a break above both (atan2 begins again at the left, that was an edge across the picture) */
    static float round(float y, float x) { const float a = std::atan2(y, x); return a < -1.5707963f ? a + 6.2831853f : a; }
    static float grow(float x) { x = juce::jlimit(0.f, 1.f, x); return x * x * (3 - 2 * x); }
    /* s: 0 no rays, 1 some sun, 2 all of it. o: w x h pixels */
    void frame(float s, float t, uint32_t *o) const
    {
        const float w1 = juce::jmin(s, 1.f), w2 = juce::jmax(0.f, s - 1); const bool one = s > .002f, two = w2 > .002f; float r1[NA], r2[NA]; if (one) rays(t, 0, r1); if (two) rays(t, 7.3f, r2); std::vector<float> wa((size_t)(CW * CH), .5f); if (one) { static const float SP[4] = { 1.45f, 1.1f, .8f, 1.f }; for (size_t i = 0; i < wa.size(); i++) { float a = 0; for (int q = 0; q < 4; q++) a += cloud[q][i] * std::sin(t * SP[q] + 1.7f * (float)q) * .62f; wa[i] = 1 / (1 + std::exp(-1.8f * a)); } }
        const float br = 1 + .05f * std::sin(t * .8f) + .03f * std::sin(t * 2.1f + 1), calm = 1 - .35f * w2; const int first = h - (int)(edge.size() / (size_t)w);
        constexpr int bands = 1; const auto band = [&](int b) {      /* one quiet thread does it alone. New helpers on every core, thirty times a second, got in the way of the sound */
            std::vector<float> F1((size_t)w), F2((size_t)w), W((size_t)w), a1((size_t)w), a2((size_t)w); const int y0 = h * b / bands, y1 = h * (b + 1) / bands;
            for (int y = y0; y < y1; y++) {
                const auto row = (size_t)(y * w); const uint8_t *S = &base[row * 3]; uint32_t *out = o + row;
                if (one) {
                    const int hy = y / 2, hy2 = juce::jmin(hh - 1, hy + 1); const float fy = (y & 1) ? .5f : 0; const float *n0 = &nearHalf[(size_t)(hy * hw)], *n1 = &nearHalf[(size_t)(hy2 * hw)]; const int16_t *g0 = &angle[(size_t)(hy * hw)], *g1 = &angle[(size_t)(hy2 * hw)];
                    auto field = [&](const float *r, std::vector<float> &F) { auto at = [&](int x) { return (r[g0[x]] * n0[x] + .5f * (1 - n0[x])) * (1 - fy) + (r[g1[x]] * n1[x] + .5f * (1 - n1[x])) * fy; }; float v = at(0); for (int x = 0; x < w; x += 2) { const float q = at(juce::jmin(hw - 1, x / 2 + 1)); F[(size_t)x] = v; if (x + 1 < w) F[(size_t)x + 1] = .5f * (v + q); v = q; } };
                    field(r1, F1); if (two) field(r2, F2); const float Y = ((float)y + .5f) / sc; const bool glass = Y < 130; if (glass) { const float cy = juce::jlimit(0.f, CH - 1.01f, Y / 2 - .5f); const int j = (int)cy; const float gy = cy - (float)j; for (int x = 0; x < w; x++) { const float X = ((float)x + .5f) / sc, cx = juce::jlimit(0.f, CW - 1.01f, (X - 510) / 2 - .5f); const int i = (int)cx; const float gx = cx - (float)i; const float *c = &wa[(size_t)(j * CW + i)]; W[(size_t)x] = X < 510 || X > 990 ? .5f : (c[0] * (1 - gx) + c[1] * gx) * (1 - gy) + (c[CW] * (1 - gx) + c[CW + 1] * gx) * gy; } }
                    const float *B = &bg[row], *V = &win[row], *Fa = &away[row]; if (glass) for (int x = 0; x < w; x++) a1[(size_t)x] = grow(w1 * 1.6f - Fa[x]) * (1 + ((F1[(size_t)x] - .5f) * .70f * B[x] + (W[(size_t)x] - .5f) * .45f * V[x]) * calm); else for (int x = 0; x < w; x++) a1[(size_t)x] = grow(w1 * 1.6f - Fa[x]) * (1 + (F1[(size_t)x] - .5f) * .70f * B[x] * calm);
                    if (two) for (int x = 0; x < w; x++) { const float g = grow(w2 * 1.6f - Fa[x]), v = glass ? V[x] : 0; a2[(size_t)x] = g * (1 - v) * juce::jmin(1.18f, .97f + (F2[(size_t)x] - .5f) * .92f * B[x]) * br + (v > 0 ? g * v * (.34f + .50f * W[(size_t)x]) : 0); } else std::fill(a2.begin(), a2.end(), 0.f);
                    const int16_t *A = &d1[row * 3], *C = &d2[row * 3];
                    for (int x = 0; x < w; x++) { float c[3]; for (int z = 0; z < 3; z++) c[z] = (float)S[x * 3 + z] + (float)A[x * 3 + z] * a1[(size_t)x] + (float)C[x * 3 + z] * a2[(size_t)x]; const float pk = juce::jmax(c[0], c[1], c[2]); if (pk > 234.6f) { const float to = 234.6f + 20.4f * juce::jmin(1.f, (pk - 234.6f) / 40.8f), k = to / pk, up = .35f * (pk - 234.6f); for (float &z : c) z = z * k + up * (1 - z / pk); }
                        const auto q = [](float z) { return (uint32_t)juce::jlimit(0, 255, (int)(z + .5f)); }; out[x] = 0xff000000u | q(c[0]) << 16 | q(c[1]) << 8 | q(c[2]); } }
                else for (int x = 0; x < w; x++) out[x] = 0xff000000u | (uint32_t)S[x * 3] << 16 | (uint32_t)S[x * 3 + 1] << 8 | S[x * 3 + 2]; } }; band(0);
        /* gold dust in the light */
        if (two) for (auto &m : dust) {
            float X = m.x + m.vx * t, Y = m.y + m.vy * t; X -= 1500 * std::floor(X / 1500); Y -= 600 * std::floor(Y / 600); if (X < 6 || X > 1494 || Y < 6 || Y > 594) continue; const int x = (int)(X * sc), y = (int)(Y * sc), R = juce::jmax(2, juce::roundToInt(7 * sc)); if (x < R || y < R || x >= w - R || y >= h - R) continue; const auto i = (size_t)(y * w + x); const float q = .5f + .5f * std::sin(m.p + m.o * t), d = std::hypot(X - CX, Y - CY) / 540; const int a = angle[(size_t)((y / 2) * hw + x / 2)];
            const float k = q * q * m.s * std::exp(-d * d) * juce::jmin(1.f, Y / 30, (600 - Y) / 40) * (1 - .88f * (1 - bg[i])) * (.35f + 1.3f * r2[a]) * w2; if (k < .02f) continue;
            for (int v = -R; v <= R; v++) for (int u = -R; u <= R; u++) { const float e = (float)(u * u + v * v) / (sc * sc), g = k * (.95f * std::exp(-e / 1.6f) + .155f * std::exp(-e / 24.5f)); if (g < .004f) continue; auto &p = o[(size_t)((y + v) * w + x + u)]; auto lift = [&](int sh, float c) { const float z = 1 - (float)(p >> sh & 255) / 255; return (uint32_t)juce::jlimit(0, 255, (int)(255 * (1 - z * std::exp(-g * c)) + .5f)) << sh; }; p = 0xff000000u | lift(16, 1.f) | lift(8, .86f) | lift(0, .55f); } }
        /* the upper edge of the book lies before it */
        for (int y = first; y < h; y++) for (int x = 0; x < w; x++) { const auto j = (size_t)((y - first) * w + x); const uint32_t a = edge[j]; if (a == 0) continue; auto &p = o[(size_t)(y * w + x)]; const uint8_t *b = &book[j * 3]; if (a == 255) { p = 0xff000000u | (uint32_t)b[0] << 16 | (uint32_t)b[1] << 8 | b[2]; continue; } auto m = [&](int sh, uint32_t v) { return (((p >> sh & 255) * (255 - a) + v * a + 127) / 255) << sh; }; p = 0xff000000u | m(16, b[0]) | m(8, b[1]) | m(0, b[2]); }
    }
};
}
