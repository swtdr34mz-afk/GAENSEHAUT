/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - small things everybody needs: numbers, chance, curves, a filter. */
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <vector>
namespace gh
{
constexpr int FS = 24000, Q = 64;      /* the singers work at 24 kHz in steps of 64; the church at 48 */
constexpr float DT = (float)Q / FS, PI = 3.14159265f;
struct Rng { uint32_t s = 0x9e3779b9u; explicit Rng(uint32_t a = 1) { s = a * 2654435761u + 77u; if (!s) s = 1; uni(); uni(); } float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.f / 16777216.f); } float bi() { return 2 * uni() - 1; } float gauss() { return (uni() + uni() + uni() + uni() + uni() + uni() - 3) * 1.4142f; } };
inline float smo(float u) { u = std::clamp(u, 0.f, 1.f); return u * u * (3 - 2 * u); }
inline float smo(float a, float b, float x) { return smo((x - a) / (b - a)); }
template <int N> inline float line(const float (&x)[N], const float (&y)[N], float v) { if (v <= x[0]) return y[0]; for (int i = 1; i < N; ++i) if (v < x[i]) return y[i - 1] + (y[i] - y[i - 1]) * (v - x[i - 1]) / (x[i] - x[i - 1]); return y[N - 1]; }
struct Biquad { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x = 0, y = 0; float run(float v) { const float o = b0 * v + x; x = b1 * v - a1 * o + y; y = b2 * v - a2 * o; return o; } void clear() { x = y = 0; }
    void pass(float f, float sr, bool high) { const float w = 2 * PI * f / sr, c = std::cos(w), al = std::sin(w) * .70710678f, n = 1 / (1 + al), q = high ? (1 + c) / 2 : (1 - c) / 2; b0 = b2 = q * n; b1 = (high ? -2 : 2) * q * n; a1 = -2 * c * n; a2 = (1 - al) * n; }
    void peak(float f, float sr, float db, float wide) { const float a = std::pow(10.f, db / 40), w = 2 * PI * f / sr, c = std::cos(w), q = std::sin(w) / (2 * wide), n = 1 / (1 + q / a); b0 = (1 + q * a) * n; b1 = a1 = -2 * c * n; b2 = (1 - q * a) * n; a2 = (1 - q / a) * n; }
    void shelf(float f, float sr, float db) { const float a = std::pow(10.f, db / 40), w = 2 * PI * f / sr, c = std::cos(w), q = std::sin(w) * .70710678f * 2 * std::sqrt(a), n = 1 / ((a + 1) - (a - 1) * c + q); b0 = a * ((a + 1) + (a - 1) * c + q) * n; b1 = -2 * a * ((a - 1) + (a + 1) * c) * n; b2 = a * ((a + 1) + (a - 1) * c - q) * n; a1 = 2 * ((a - 1) - (a + 1) * c) * n; a2 = ((a + 1) - (a - 1) * c - q) * n; } };
}
