/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - the late sound of a church, as one answer of the room and not as paths that run in circles: up to 1.4 those had to be kept
 * moving, and a tone that was held trembled by 3 to 4 dB in there. Here a tone that stands still stands still in the room too.
 * The answer is noise that dies away, the deep ones slowly, the high ones soon, left and right related in the deep as in a real nave. It is
 * played by folding in steps of 512 at 24 kHz (every part lies in the middle of its frame with room before and behind, or the seams would tick); SIZE only changes how fast every part of it dies away, so it can be turned while it sounds. */
#pragma once
#include "voices.h"
#include <complex>
namespace gh
{
struct Hall
{
    static constexpr int P = 512, N = 2048, K = N / 2 + 1, OFF = 256, ROWS = 288, SIDE = 48, STEPS = P / Q; using C = std::complex<float>;
    std::vector<C> xm, xs, hl, hr, sl, sr; std::vector<uint8_t> some; C tw[N / 2], acc[2][2][K]; int rev[N] = {}, row = 0, fill = 0, lim[2][ROWS] = {}, quiet = ROWS + 2; float in[2][N] = {}, out[2][P] = {}, tone[K] = {}, fall[2][K] = {}, start[2][K] = {}, now[2][K] = {}, t60 = 3.8f, to = 3.8f; bool idle = true, turning = false;      /* [0]: as SIZE stands now, [1]: as it stood one block ago. While it turns both are played and melt, or every block would begin with a step */
    void fft(C *a, bool back) const
    {
        for (int i = 0; i < N; ++i) if (rev[i] > i) std::swap(a[i], a[rev[i]]);
        for (int n = 2; n <= N; n *= 2) { const int h = n / 2, st = N / n; for (int i = 0; i < N; i += n) for (int j = 0; j < h; ++j) { const C w = tw[j * st]; const float wi = back ? -w.imag() : w.imag(); const C b = a[i + j + h], u = a[i + j], v(b.real() * w.real() - b.imag() * wi, b.real() * wi + b.imag() * w.real()); a[i + j] = u + v; a[i + j + h] = u - v; } }
    }
    void prepare(float t)
    {
        for (int i = 0; i < N; ++i) { int r = 0; for (int b = 1, v = i; b < N; b *= 2, v >>= 1) r = r * 2 + (v & 1); rev[i] = r; } for (int i = 0; i < N / 2; ++i) tw[i] = C((float)std::cos(2 * PI * i / N), (float)-std::sin(2 * PI * i / N));
        xm.assign((size_t)(ROWS * K), C()); xs.assign((size_t)(SIDE * K), C()); some.assign(ROWS, 0); for (auto *h : {&hl, &hr}) h->assign((size_t)(ROWS * K), C()); for (auto *h : {&sl, &sr}) h->assign((size_t)(SIDE * K), C());
        Rng r(ROOM); std::vector<C> a(N), b(N); for (int k = 0; k < ROWS; ++k) for (int side = 0; side < (k < SIDE ? 2 : 1); ++side) {
            for (int i = 0; i < N; ++i) { const float g = i < OFF || i >= OFF + P ? 0 : k ? 1.f : smo((float)(i - OFF) / (.012f * FS)); a[(size_t)i] = C(r.gauss() * g, r.gauss() * g); } fft(a.data(), false); auto &L = side ? sl : hl; auto &R = side ? sr : hr;
            for (int f = 0; f < K; ++f) { const C z = a[(size_t)f], y = std::conj(a[(size_t)((N - f) & (N - 1))]), p = .5f * (z + y), d = z - y, q(.5f * d.imag(), -.5f * d.real()); const float x = 2 * PI * (float)f * FS / N * .45f / 343, c = side ? 0 : x < .01f ? .98f : .98f * std::max(0.f, std::sin(x) / x) * (x < PI ? 1.f : 0.f); L[(size_t)(k * K + f)] = p; R[(size_t)(k * K + f)] = c * p + std::sqrt(1 - c * c) * q; } }
        for (int f = 0; f < K; ++f) { const float hz = (float)f * FS / N, low = hz / 150; tone[f] = (1 - .42f / (1 + low * low)) / std::sqrt(1 + hz * hz / (5200.f * 5200.f)); }
        std::memset(in, 0, sizeof in); std::memset(out, 0, sizeof out); row = fill = 0; quiet = ROWS + 2; idle = true; t60 = to = t; shape(); turning = false; wipe();
    }
    void size(float t) { to = t; }
    void wipe() { for (auto &w : acc) for (auto &q : w) std::fill(q, q + K, C()); }
    /* how fast each height dies away: as before at 500 Hz, the deep a little slower, the high ones much faster */
    void shape()
    {
        static const float X[8] = {90, 180, 500, 1000, 2000, 4000, 8000, 12000}, Y[8] = {1.12f, 1.08f, 1, .95f, .82f, .56f, .30f, .20f}; const float loud = .0073f * std::sqrt(3.8f / t60) * std::pow(t60 / 3.8f, t60 > 3.8f ? .16f : .30f);      /* (a bigger room is longer, but hardly louder: or it would bury who sings in it) */
        std::memcpy(fall[1], fall[0], sizeof fall[0]); std::memcpy(start[1], start[0], sizeof start[0]); std::memcpy(lim[1], lim[0], sizeof lim[0]);
        int top = K; for (int f = 0; f < K; ++f) { fall[0][f] = std::pow(10.f, -3.f * P / FS / (t60 * line(X, Y, (float)f * FS / N))); start[0][f] = loud * tone[f] * std::sqrt(fall[0][f]) * smo((12000 - hz(f)) / 2500); }
        for (int k = 0; k < ROWS; ++k) { while (top > 1 && k * std::log10(fall[0][top - 1]) < -3.6f) --top; lim[0][k] = top; }
    }
    static float hz(int f) { return (float)f * FS / N; }
    uint32_t ROOM = 204;      /* of 300 rooms the one that answers all keys most evenly */
    void add(int a, int b) { add(a, b, 0); if (turning) add(a, b, 1); }      /* rows a to b-1 of the answer to what is already known */
    void first() { for (int g = 0; g < 2; ++g) std::memcpy(now[g], start[g], sizeof now[g]); }
    void add(int a, int b, int which)
    {
        float *now9 = now[which]; const float *fall9 = fall[which];
        for (int k = a; k < b; ++k) { const int n = lim[which][k], at = (row - k + ROWS) % ROWS; if (some[(size_t)at]) { const float *x = (const float *)&xm[(size_t)(at * K)], *l = (const float *)&hl[(size_t)(k * K)], *r = (const float *)&hr[(size_t)(k * K)]; float *A = (float *)acc[which][0], *B = (float *)acc[which][1];
                for (int f = 0; f < n; ++f) { const float g = now9[f], xr = x[2 * f] * g, xi = x[2 * f + 1] * g; A[2 * f] += xr * l[2 * f] - xi * l[2 * f + 1]; A[2 * f + 1] += xr * l[2 * f + 1] + xi * l[2 * f]; B[2 * f] += xr * r[2 * f] - xi * r[2 * f + 1]; B[2 * f + 1] += xr * r[2 * f + 1] + xi * r[2 * f]; }
                if (k < SIDE) { const float e = 1 - (float)k / SIDE; x = (const float *)&xs[(size_t)((((row - k) % SIDE + SIDE) % SIDE) * K)]; l = (const float *)&sl[(size_t)(k * K)]; r = (const float *)&sr[(size_t)(k * K)]; for (int f = 0; f < n; ++f) { const float g = now9[f] * e, xr = x[2 * f] * g, xi = x[2 * f + 1] * g; A[2 * f] += xr * l[2 * f] - xi * l[2 * f + 1]; A[2 * f + 1] += xr * l[2 * f + 1] + xi * l[2 * f]; B[2 * f] += xr * r[2 * f] - xi * r[2 * f + 1]; B[2 * f + 1] += xr * r[2 * f + 1] + xi * r[2 * f]; } } }
            for (int f = 0; f < n; ++f) now9[f] *= fall9[f]; }
    }
    /* Q samples at 24 kHz; it answers after 32 ms, that is the way to the walls and back */
    void run(const float *L, const float *R, float *oL, float *oR)
    {
        std::memcpy(oL, out[0] + fill, sizeof(float) * Q); std::memcpy(oR, out[1] + fill, sizeof(float) * Q); std::memcpy(in[0] + N - P + fill, L, sizeof(float) * Q); std::memcpy(in[1] + N - P + fill, R, sizeof(float) * Q);
        const int j = fill / Q; if (!idle) { if (j == 0) { for (int g = 0; g < 2; ++g) for (int f = 0; f < K; ++f) now[g][f] = start[g][f] * fall[g][f]; } add(1 + (ROWS - 1) * j / STEPS, 1 + (ROWS - 1) * (j + 1) / STEPS); }
        fill += Q; if (fill < P) return; fill = 0;
        float pk = 0; for (int c = 0; c < 2; ++c) for (int i = N - P; i < N; ++i) pk = std::max(pk, std::fabs(in[c][i])); quiet = pk < 1e-7f ? std::min(quiet + 1, ROWS + 2) : 0; const bool sleeps = quiet > ROWS;
        if (sleeps) { if (!idle) { std::fill(some.begin(), some.end(), (uint8_t)0); std::memset(out, 0, sizeof out); std::memset(in, 0, sizeof in); idle = true; } if (t60 != to) { t60 = to; shape(); } turning = false; return; }
        C a[N]; const bool was = idle; idle = false; some[(size_t)row] = quiet < N / P;
        { for (int i = 0; i < N; ++i) a[i] = C(.5f * (in[0][i] + in[1][i]), .5f * (in[0][i] - in[1][i])); fft(a, false); C *m = &xm[(size_t)(row * K)], *s = &xs[(size_t)((row % SIDE) * K)]; for (int f = 0; f < K; ++f) { const C z = a[f], y = std::conj(a[(N - f) & (N - 1)]), d = z - y; m[f] = .5f * (z + y); s[f] = C(.5f * d.imag(), -.5f * d.real()); } }
        if (was) wipe();
        first(); add(0, 1);
        for (int g = turning ? 1 : 0; g >= 0; --g) { for (int f = 0; f < K; ++f) { const C l = acc[g][0][f], r = acc[g][1][f]; a[f] = C(l.real() - r.imag(), l.imag() + r.real()); if (f && f < N / 2) a[N - f] = C(l.real() + r.imag(), -l.imag() + r.real()); } fft(a, true);
            for (int i = 0; i < P; ++i) { const float w = turning && g == 0 ? ((float)i + .5f) / P : 1; out[0][i] = (g ? 0 : (1 - w) * out[0][i]) + w * a[N - P + i].real() / N; out[1][i] = (g ? 0 : (1 - w) * out[1][i]) + w * a[N - P + i].imag() / N; } }
        wipe();
        for (auto &x : in) std::memmove(x, x + P, sizeof(float) * (N - P)); if (++row >= ROWS) row = 0; turning = false;
        if (t60 != to) { turning = true; const float d = std::log(to / t60); t60 = std::fabs(d) < .002f ? to : t60 * std::exp(std::clamp(.08f * d, -.03f, .03f)); shape(); }
    }
};
}
