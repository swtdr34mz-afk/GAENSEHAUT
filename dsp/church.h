/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - the church. The late sound is in hall.h, as long as that of HEILANDZACK's BREATH, so that choir and organ stand in one room;
 * the first walls every singer hears for himself: nine places in the gallery, each with its own reflections (one pair for all made standing lines on one side). */
#pragma once
#include "hall.h"
namespace gh
{
static const float TAPT[2][9] = {{.0113f, .0197f, .0271f, .0389f, .0467f, .0613f, .0797f, .1013f, .131f}, {.0131f, .0179f, .0307f, .0359f, .0521f, .0587f, .0839f, .0967f, .139f}}, TAPG[9] = {.75f, -.62f, .6f, .5f, -.48f, .42f, -.36f, .3f, .26f};
/* the places at 24 kHz: straight sound and first walls */
struct Gallery
{
    static constexpr int PLACES = 9, LEN = 8192; std::vector<float> dry[2], late[2], send[PLACES][2];      /* late: what the hall gets. A melody sends less into it than chords, or it would sing against its own last tones */
    int at = 0, tap[PLACES][2][9] = {}; float tg[PLACES][2][9] = {}, el[2] = {}, eh[2] = {}; bool used[PLACES] = {}; int quietFor[PLACES] = {};
    void prepare() { for (auto &x : dry) x.assign(LEN, 0.f); for (auto &x : late) x.assign(LEN, 0.f); for (auto &p : send) for (auto &x : p) x.assign(LEN, 0.f); at = 0; Rng r(3); for (int p = 0; p < PLACES; ++p) { quietFor[p] = LEN; for (int c = 0; c < 2; ++c) for (int q = 0; q < 9; ++q) { tap[p][c][q] = (int)(TAPT[c][q] * (1 + .12f * std::clamp(r.gauss(), -2.f, 2.f)) * FS); tg[p][c][q] = TAPG[q] * (.85f + .3f * r.uni()); } } std::memset(el, 0, sizeof el); std::memset(eh, 0, sizeof eh); }
    void put(const float *y, const Seat &s, float pan, float gain, float gainTo, float hall)
    {
        const float p = .8f * pan, g[2] = {std::cos((p + 1) * PI / 4) * 1.2f, std::sin((p + 1) * PI / 4) * 1.2f}; const int dl = (int)((.001f + .012f * s.away) * FS), it = (int)std::lround(std::abs(p) * .00015f * FS), pl = std::clamp((int)std::lround((p + 1) * 4), 0, 8); quietFor[pl] = 0;
        for (int c = 0; c < 2; ++c) { const int k = at + dl + ((p > 0) == (c == 0) ? it : 0); float *a = dry[c].data(), *z = late[c].data(), *b = send[pl][c].data(); const float dg = (gainTo - gain) / Q; for (int i = 0; i < Q; ++i) { const float v = y[i] * g[c] * (gain + dg * (float)i); const int w = (k + i) & (LEN - 1); a[w] += v; z[w] += v * hall; b[w] += v; } }
    }
    /* straight and early sound of this step; what was read is wiped */
    void get(float *dL, float *dR, float *eL, float *eR, float *hL, float *hR)
    {
        float *D[2] = {dL, dR}, *H[2] = {hL, hR}, *E[2] = {eL, eR}; static const float qh = 1 - std::exp(-2 * PI * 5400.f / FS), ql = 1 - std::exp(-2 * PI * 150.f / FS);
        for (int c = 0; c < 2; ++c) { for (int i = 0; i < Q; ++i) { const int w = (at + i) & (LEN - 1); D[c][i] = dry[c][(size_t)w]; dry[c][(size_t)w] = 0; H[c][i] = late[c][(size_t)w]; late[c][(size_t)w] = 0; E[c][i] = 0; } }
        for (int p = 0; p < PLACES; ++p) { if (quietFor[p] > 4096) continue; quietFor[p] += Q; for (int c = 0; c < 2; ++c) for (int q = 0; q < 9; ++q) { const float *x = send[p][(q & 1) ? 1 - c : c].data(), g = tg[p][c][q]; const int k = at - tap[p][c][q]; for (int i = 0; i < Q; ++i) E[c][i] += g * x[(k + i) & (LEN - 1)]; } }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < Q; ++i) { eh[c] += qh * (E[c][i] - eh[c]); el[c] += ql * (eh[c] - el[c]); E[c][i] = eh[c] - .75f * el[c]; }
        /* the far end of the rings: clean for what comes */
        for (auto &p : send) for (auto &x : p) for (int i = 0; i < Q; ++i) x[(size_t)((at + i + 1024) & (LEN - 1))] = 0;
        at = (at + Q) & (LEN - 1);
    }
};
/* 24 to 48 kHz */
struct Double { static constexpr int T = 32; float x[T + Q] = {}; const float *h() const { static const struct H { float v[T]; H() { double s = 0; for (int i = 0; i < T; ++i) { const double t = i - (T / 2 - .5), w = std::cos(PI * t / T), z = PI * t; v[i] = (float)(std::sin(z) / z * w * w); s += v[i]; } for (auto &q : v) q /= (float)s; } } H_; return H_.v; }
    void run(const float *in, float *out) { std::memcpy(x + T, in, sizeof(float) * Q); const float *c = h(); for (int i = 0; i < Q; ++i) { const float *p = x + i + 1; float y = 0; for (int j = 0; j < T; ++j) y += c[j] * p[j]; out[2 * i] = p[T / 2 - 1]; out[2 * i + 1] = y; } std::memmove(x, x + Q, sizeof(float) * T); } };
}
