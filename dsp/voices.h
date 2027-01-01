/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - what the choir is made of: level tones of real singers (their voices), the shapes of their mouths, and how real people begin a tone, go to the next one and sing a short one.
 * Written by tools/voices/pack.py. A seat is one person of the choir: a singer, a size of head, and his mouth ready as short filters for every third key. */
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
struct Tone { float k = 0, vib = 0; bool hard = false, rough = false; int at = 0, n = 0, nd = 0; const int8_t *dev = nullptr; std::vector<float> turn;      /* where in its swing the ground tone is, every 60 samples: what is left of it beside the even pitch k, in turns */
    double at9(double p) const { const double x = std::clamp(p / 60, 0., (double)turn.size() - 1.001); const int i = (int)x; const float r = turn[(size_t)i] + (turn[(size_t)i + 1] - turn[(size_t)i]) * (float)(x - i); return 440 * std::exp2((k - 69) / 12.) * p / FS + r; } };
struct Singer { bool wom = false; std::vector<Tone> t; int grids = 0; float g0 = 0; const uint8_t *mouth = nullptr; };
struct Move { float iv = 0, dur = 0; const int8_t *c = nullptr, *l = nullptr; float go = 14; };      /* 90 steps of 10 ms, the middle of the way at 35. go: from here on something is heard */
struct Begin { const int8_t *p, *l; };
struct Short { bool wom, loud; float len, k; int n, peak, from; const int8_t *l, *p; };
constexpr int NTAP = 320, NLOW = 576, SHAPES = 18;      /* 3 strengths x 6 openings, from the hum to Ah */
/* ---- who sits where */
enum Desk { MEL, ROOT, SUB, L2, L3, L4, L5, W0, W1, W2, DESKS };
struct DeskDef { int n; const char *who; float size, width, away, gain; int lo, hi; const char *from; };      /* from: at which bar of the rise each one comes in */
/* who: men by one letter (1..9, a 10, b 11), women 1..9 */
static const DeskDef DESK[DESKS] = {
    {14, "165ab27341b672", -.02f, .62f, .12f, 1.12f, 36, 66, "00001111222344"}, {10, "84a15684a8", -.06f, .32f, .30f, 1.45f, 33, 51, "0000112244"}, {3, "888", -.09f, .18f, .35f, 1.70f, 30, 42, "444"},
    {7, "84a1565", -.04f, .60f, .45f, .70f, 39, 54, "0011234"}, {7, "165b237", -.02f, .72f, .50f, .66f, 45, 57, "0112234"}, {7, "b273613", -.01f, .85f, .50f, .62f, 48, 63, "1223344"}, {6, "b27361", 0.f, .90f, .55f, .50f, 54, 66, "444444"},
    {16, "1234567895271643", -.03f, .90f, .62f, .40f, 53, 84, "4444444444555566"}, {7, "9876543", -.04f, .95f, .68f, .36f, 57, 78, "4444444"}, {7, "3456789", -.04f, .95f, .70f, .34f, 57, 78, "4444444"}};
constexpr float MORE = 1.4f;      /* CROWD all the way up: so many times the people of the accepted example */
inline int seatsOf(int d) { return (int)std::lround(DESK[d].n * MORE); }
inline bool ofWomen(int d) { return d >= W0; }
struct Seat { int desk = 0, rank = 0, singer = 0, g0 = 0, ng = 0, place = 0; float from = 0, pan = 0, away = 0, gain = 1, size = 0; bool wom = false; std::vector<float> fir; std::vector<int> at; int taps(int g) const { return g0 + 3 * g < 50 && !wom ? NLOW : NTAP; } const float *h(int g, int shape) const { return &fir[(size_t)(at[(size_t)g] + shape * taps(g))]; } };

struct Fft { int n; std::vector<std::complex<float>> w; std::vector<int> r; explicit Fft(int n_) : n(n_), w((size_t)n_ / 2), r((size_t)n_) { for (int i = 0; i < n / 2; ++i) w[(size_t)i] = std::polar(1.f, -2 * PI * (float)i / (float)n); int l = 0; while (1 << l < n) ++l; for (int i = 0; i < n; ++i) { int q = 0; for (int b = 0; b < l; ++b) if (i >> b & 1) q |= 1 << (l - 1 - b); r[(size_t)i] = q; } }
    void run(std::complex<float> *x) const { for (int i = 0; i < n; ++i) if (r[(size_t)i] > i) std::swap(x[i], x[r[(size_t)i]]); for (int m = 2; m <= n; m *= 2) { const int h = m / 2, s = n / m; for (int a = 0; a < n; a += m) for (int i = 0; i < h; ++i) { const auto u = x[a + i]; const auto &c = w[(size_t)(i * s)]; const auto &y = x[a + i + h]; const std::complex<float> v(y.real() * c.real() - y.imag() * c.imag(), y.real() * c.imag() + y.imag() * c.real()); x[a + i] = u + v; x[a + i + h] = u - v; } } } };

struct Tank
{
    std::vector<int16_t> pcm[2]; std::vector<uint8_t> file; std::vector<Singer> singer; std::vector<Move> move[2]; std::vector<Begin> begin[2]; std::vector<Short> brief; std::vector<Seat> seat; int first[DESKS + 1] = {}; int variants = 3, bins = 100; std::vector<float> sinc; std::atomic<bool> ready {false};
    static constexpr int TAP = 16, PH = 256;
    bool parse(const void *data, size_t size)
    {
        file.assign((const uint8_t *)data, (const uint8_t *)data + size); const uint8_t *p = file.data(), *end = p + size; bool ok = size > 20 && std::memcmp(p, "GAEN", 4) == 0; if (!ok) return false; p += 4;
        auto i32 = [&]() { int v = 0; if (p + 4 <= end) std::memcpy(&v, p, 4); p += 4; return v; }; auto f32 = [&]() { float v = 0; if (p + 4 <= end) std::memcpy(&v, p, 4); p += 4; return v; };
        if (i32() != 1) return false; const int n = i32(); variants = i32(); bins = i32(); singer.resize((size_t)n);
        for (auto &s : singer) { s.wom = i32() != 0; s.t.resize((size_t)i32()); s.grids = i32(); s.g0 = f32(); for (auto &t : s.t) { t.k = f32(); t.vib = f32(); t.hard = i32() != 0; t.at = i32(); t.n = i32(); t.nd = i32(); t.dev = (const int8_t *)p; p += t.nd; } s.mouth = p; p += variants * s.grids * 9 * bins; if (p > end) return false; }
        for (int g = 0; g < 2; ++g) { move[g].resize((size_t)i32()); begin[g].resize((size_t)i32()); for (auto &m : move[g]) { m.iv = f32(); m.dur = f32(); m.c = (const int8_t *)p; m.l = m.c + 90; p += 180; if (p > end) return false; int k = 14; while (k < 30 && std::abs(m.c[k]) < 6 && m.l[k] > -14) ++k; m.go = (float)std::max(14, k - 1); } for (auto &b : begin[g]) { b.p = (const int8_t *)p; b.l = b.p + 90; p += 180; } }
        brief.resize((size_t)i32()); for (auto &b : brief) { b.wom = i32() != 0; b.loud = i32() != 0; b.len = (float)i32(); b.n = i32(); b.k = f32(); b.l = (const int8_t *)p; b.p = b.l + b.n; p += 2 * b.n; if (p > end) return false; b.peak = 0; for (int i = 0; i < b.n; ++i) if (b.l[i] > b.l[b.peak]) b.peak = i; b.from = 0; while (b.from < b.peak && b.l[b.from] < -44) ++b.from; }
        sinc.assign((PH + 1) * TAP, 0.f); for (int q = 0; q <= PH; ++q) { double sum = 0; for (int t = 0; t < TAP; ++t) { const double x = t - (TAP / 2 - 1) - (double)q / PH, a = PI * x * .94, z = x / (TAP / 2.), w = std::abs(z) < 1 ? std::pow(std::cos(PI * z / 2), 1.6) : 0., v = (std::abs(a) < 1e-9 ? 1. : std::sin(a) / a) * w; sinc[(size_t)(q * TAP + t)] = (float)v; sum += v; } for (int t = 0; t < TAP; ++t) sinc[(size_t)(q * TAP + t)] /= (float)sum; }
        return p <= end;
    }
    /* the people take their seats; a second or two of work, once for all windows of the plugin */
    template <class Stop> bool people(Stop &&stop)
    {
        /* recordings with more noise than tone, or whose overtones lie beside the ground tone: only sung when there is nothing else (tools/voices/clean.py) */
        static const int ROUGH[][2] = {{1, 2}, {3, 4}, {4, 4}, {5, 0}, {6, 0}, {6, 11}, {8, 1}, {8, 3}, {9, 5}, {9, 7}, {10, 4}, {11, 3}, {11, 5}, {12, 3}, {16, 4}, {16, 8}, {16, 10}, {17, 9}, {19, 5}, {19, 7}}; for (auto &q : ROUGH) if (q[0] < (int)singer.size() && q[1] < (int)singer[(size_t)q[0]].t.size()) singer[(size_t)q[0]].t[(size_t)q[1]].rough = true;
        mend(); for (auto &g : singer) for (auto &t : g.t) { if (stop()) return false; swing(g, t); } seat.clear(); static const float BAR[7] = {0, .113f, .197f, .283f, .41f, .567f, .74f};
        for (int d = 0; d < DESKS; ++d) { first[d] = (int)seat.size(); const auto &D = DESK[d]; const int n = seatsOf(d); for (int i = 0; i < n; ++i) { Rng r((uint32_t)(d * 100 + i + 3)), two((uint32_t)(d * 100 + i / 2 + 59)); Seat s;      /* two and two stand alike on both sides, so that no side is louder */
            s.desk = d; s.rank = i; s.wom = ofWomen(d); const char c = D.who[i % D.n]; const int no = c >= 'a' ? c - 'a' + 10 : c - '0'; s.singer = no - 1 + (s.wom ? 11 : 0); s.from = BAR[D.from[i % D.n] - '0'];
            /* the first ones stand in the middle and to both sides: a few men are not a crowd in one corner */
            const float u = (float)(i / 2 + 1) * .6180340f, z = u - std::floor(u); s.pan = std::clamp(D.width * z * ((i ^ d) & 1 ? 1.f : -1.f), -1.f, 1.f); s.away = std::clamp(D.away + .25f * two.gauss(), 0.f, 1.f); s.gain = D.gain * std::pow(10.f, two.gauss() * .06f); s.size = (D.size + .075f * r.gauss()) * .55f; s.place = (int)std::lround((.8f * s.pan + 1) * 4); s.g0 = D.lo; s.ng = (D.hi - D.lo) / 3 + 1; seat.push_back(std::move(s)); } }
        first[DESKS] = (int)seat.size(); Fft fft(2048); for (auto &s : seat) { if (stop()) return false; shape(s, fft); } return true;
    }
private:
    /* Lips and tongues: places in the recordings where a mouth smacks. The same tone a few periods earlier goes over them. (tools/voices/smacks.py finds them) */
    void mend()
    {
        struct Smack { int wom, at; }; static const Smack ALL[] = {{0, 5812846}, {0, 450349}, {0, 6273725}, {0, 5844563}, {0, 5850059}, {0, 5182154}, {0, 6037612}, {0, 5907679}, {0, 5960609}, {0, 3819708}, {1, 566292}, {1, 440905}, {1, 1813701}, {1, 396908}, {1, 1841380}, {1, 2800920}, {1, 748428}, {1, 2629434}};
        for (auto &m : ALL) for (auto &g : singer) if (g.wom == (m.wom != 0)) for (auto &t : g.t) if (m.at >= t.at && m.at < t.at + t.n && (int)pcm[m.wom].size() >= t.at + t.n) {
            constexpr int W = 216, EDGE = 60; const double P = FS / (440 * std::exp2((t.k - 69) / 12)), D = std::ceil((2 * W + 4) / P) * P; auto &x = pcm[m.wom]; if (m.at - W - D < t.at + 8) continue;
            for (int i = -W; i <= W; ++i) { const double q = m.at + i - D; const int j = (int)q; const float z = (float)(q - j), *h = &sinc[(size_t)((int)(z * PH + .5f) * TAP)]; float y = 0; for (int n = 0; n < TAP; ++n) y += h[n] * (float)x[(size_t)(j - (TAP / 2 - 1) + n)]; const float c = std::min(1.f, (float)(W - std::abs(i)) / EDGE), w = c * c * (3 - 2 * c); auto &o = x[(size_t)(m.at + i)]; o = (int16_t)std::lround(std::clamp((float)o + w * (y - (float)o), -32767.f, 32767.f)); } }
    }
    void swing(const Singer &g, Tone &t)
    {
        const double f = 440 * std::exp2((t.k - 69) / 12.) / FS; const int W = (int)std::lround(1.5 / f), n = t.n / 60 + 2; const int16_t *x = pcm[g.wom].data() + t.at; t.turn.assign((size_t)n, 0.f); std::vector<float> c((size_t)(2 * W + 1)), s((size_t)(2 * W + 1)); for (int i = -W; i <= W; ++i) { const double w = .5 + .5 * std::cos(3.14159265358979 * i / (W + 1)), a = 6.283185307179586 * f * i; c[(size_t)(i + W)] = (float)(w * std::cos(a)); s[(size_t)(i + W)] = (float)(-w * std::sin(a)); }
        double last = 0; for (int q = 0; q < n; ++q) { const int m = std::clamp(q * 60, W, std::max(W, t.n - W - 1)); float a = 0, b = 0; for (int i = 0; i <= 2 * W; ++i) { const float v = (float)x[m - W + i]; a += v * c[(size_t)i]; b += v * s[(size_t)i]; } double r = std::atan2(b, a) / 6.283185307179586 - f * m; r -= std::round(r - last); last = r; t.turn[(size_t)q] = (float)r; }
    }
    void shape(Seat &s, const Fft &fft)
    {
        constexpr int NF = 2048; const Singer &g = singer[(size_t)s.singer]; Rng r((uint32_t)(s.desk * 977 + s.rank * 31 + 5)); const int var = (int)(r.uni() * (float)variants) % variants; s.at.clear(); int all = 0; for (int i = 0; i < s.ng; ++i) { s.at.push_back(all); all += SHAPES * s.taps(i); } s.fir.assign((size_t)all, 0.f);
        std::vector<float> X((size_t)bins), E[3], L((size_t)bins), base((size_t)bins); for (int i = 0; i < bins; ++i) X[(size_t)i] = std::log2(50.f) + (float)i / 12.f; for (auto &e : E) e.resize((size_t)bins);
        auto lg = [](float f) { return std::log2(f); }; auto hump = [&](float x, float f, float w) { const float z = (x - lg(f)) / w; return std::exp(-z * z); };
        static const float HX[5] = {7.6439f, 8.8138f, 9.8138f, 10.9658f, 12.2877f}, HY[5] = {0, 6, 13, 16, 18}, AX[5] = {11.7313f, 12.1674f, 12.5507f, 13.0532f, 13.5507f}, AY[5] = {0, 2, 3, -2, -6}, PX[6] = {11.5018f, 11.8533f, 12.1674f, 12.5507f, 13.0532f, 13.5507f}, PY[6] = {0, -5, -7, -4, -5, -9}, GX[7] = {9.3443f, 9.9658f, 10.5507f, 11.0362f, 11.5507f, 12.0362f, 12.9658f}, GY[7] = {0, -2.5f, -6, -11, -14, -15, -15}, DX[6] = {8.8138f, 9.4512f, 9.9658f, 10.5507f, 11.2288f, 11.9658f}, DY[6] = {0, -2, -5, -11, -21, -25}, WX[5] = {9.2288f, 9.7313f, 10.5507f, 11.6439f, 12.0362f}, WY[5] = {0, 4, 4, 1, -4}, MX[4] = {9.0224f, 9.6439f, 11.5507f, 12.0362f}, MY[4] = {0, 4.5f, 5.5f, 10};
        /* the strokes of the vocal cords of a deep voice, spread over a few thousandths of a second: a ground, no flutter */
        std::vector<std::complex<float>> spread((size_t)NF / 2 + 1); { float z[40]; for (auto &q : z) q = r.uni(); double ph = 0; for (int i = 0; i <= NF / 2; ++i) { const float f = (float)i * FS / NF, u = std::clamp((lg(std::max(f, 20.f)) - lg(20.f)) / (lg(24000.f) - lg(20.f)) * 39, 0.f, 38.99f); const int a = (int)u; ph += (z[a] + (z[a + 1] - z[a]) * (u - (float)a)) * .009 * std::clamp((f - 220) / 500, 0.f, 1.f); spread[(size_t)i] = std::polar(1.f, (float)std::fmod(-2 * 3.14159265358979 * ph * FS / NF - 2 * 3.14159265358979 * f * .0035, 6.283185307179586)); } }
        std::vector<std::complex<float>> c((size_t)NF); std::vector<float> dbs((size_t)NF / 2 + 1);
        for (int gi = 0; gi < s.ng; ++gi) {
            const float k = (float)(s.g0 + 3 * gi); const int mg = std::clamp((int)std::lround((k - g.g0) / 3), 0, g.grids - 1), taps = s.taps(gi), soft = taps / 2;
            for (int i = 0; i < bins; ++i) { const float x = X[(size_t)i], ge = line(GX, GY, x), de = line(DX, DY, x); base[(size_t)i] = s.wom ? ge : k < 50 ? de + (x < 6.8826f ? 7.f : 0.f) : ge + (de - ge) * std::clamp((57 - k) / 7, 0.f, 1.f); }
            for (int d = 0; d < 3; ++d) {
                const uint8_t *m = g.mouth + ((var * g.grids + mg) * 9 + d * 3) * bins; for (int v = 0; v < 3; ++v) for (int i = 0; i < bins; ++i) E[v][(size_t)i] = -.5f * (float)m[v * bins + i];
                for (int o = 0; o < 6; ++o) {
                    auto raw = [&](int i) { const float u = E[0][(size_t)i], oo = E[1][(size_t)i], a = E[2][(size_t)i]; switch (o) { case 0: return u - line(HX, HY, X[(size_t)i]); case 1: return u; case 2: return .5f * (u + oo); case 3: return oo; case 4: return .65f * oo + .35f * a; default: return .5f * (oo + a); } }; const float form = s.wom ? -9.f : -7.f; double sum = 0;
                    for (int i = 0; i < bins; ++i) {
                        const float x = X[(size_t)i], at = std::clamp((float)i - 12 * s.size, 0.f, (float)bins - 1.001f); const int a = (int)at; float e = raw(a); e += (raw(a + 1) - e) * (at - (float)a);
                        if (d == 2) e += line(PX, PY, x) + 3.5f * hump(x, 1500, .36f) - (s.wom ? 2.5f : 6.f) * hump(x, 2500, .40f);
                        else e += (d ? line(AX, AY, x) : 0) + (d ? form : form - 7) * hump(x, 2800, .26f) - 3 * hump(x, 1950, .22f) - 3 * hump(x, 1150, .40f) - (s.wom ? 0 : 1.5f) * hump(x, 720, .25f);
                        if (d == 0) e += s.wom ? line(WX, WY, x) : -line(MX, MY, x);
                        L[(size_t)i] = e + base[(size_t)i]; sum += std::pow(10., L[(size_t)i] * .1); }
                    const float n = 10 * std::log10((float)sum);
                    for (int i = 0; i <= NF / 2; ++i) { const float u = std::clamp((lg(std::max((float)i * FS / NF, 30.f)) - X[0]) * 12, 0.f, (float)bins - 1.001f); const int a = (int)u; dbs[(size_t)i] = std::max(-85.f, L[(size_t)a] - n + (L[(size_t)a + 1] - L[(size_t)a]) * (u - (float)a)) * .11512925f; }
                    for (int i = 0; i < NF; ++i) c[(size_t)i] = dbs[(size_t)(i <= NF / 2 ? i : NF - i)]; fft.run(c.data()); for (int i = 0; i < NF; ++i) c[(size_t)i] = c[(size_t)i].real() / NF * (i == 0 || i == NF / 2 ? 1.f : i < NF / 2 ? 2.f : 0.f); fft.run(c.data());
                    for (int i = 0; i <= NF / 2; ++i) { auto z = std::exp(c[(size_t)i]); if (taps == NLOW) z *= spread[(size_t)i]; c[(size_t)i] = std::conj(z); if (i > 0 && i < NF / 2) c[(size_t)(NF - i)] = z; } c[NF / 2] = c[NF / 2].real(); fft.run(c.data());
                    float *h = &s.fir[(size_t)(s.at[(size_t)gi] + (d * 6 + o) * taps)]; for (int i = 0; i < taps; ++i) h[i] = c[(size_t)i].real() / NF * (taps == NLOW && i < 72 ? .5f - .5f * std::cos(PI * ((float)i + .5f) / 72) : 1.f) * (i > soft ? .5f + .5f * std::cos(PI * (float)(i - soft) / (float)(taps - soft)) : 1.f);
                } } }
    }
};
}
