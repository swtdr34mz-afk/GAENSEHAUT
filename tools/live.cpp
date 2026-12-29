/* the choir alone, without a plugin: live VOICES.pcmdir EVENTS OUT.f32 [seconds]. EVENTS: "seconds on|off key [velocity]", "seconds set NAME value", "0 bpm X", "0 play 1" */
#include "../dsp/choir.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <sstream>
#include <string>
using namespace gh;
static std::vector<char> slurp(const std::string &n) { std::ifstream f(n, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
int main(int c, char **a)
{
    if (c < 4) return 1; static Tank t; const std::string d = a[1]; auto b = slurp(d + "/voices.bin"); if (!t.parse(b.data(), b.size())) { puts("no bank"); return 1; } for (int g = 0; g < 2; ++g) { auto x = slurp(d + (g ? "/women.s16" : "/men.s16")); t.pcm[g].assign(x.size() / 2 + 4096, 0); std::memcpy(t.pcm[g].data(), x.data(), x.size()); } t.people([] { return false; });
    auto h = std::make_unique<Choir>(); Choir &q = *h; q.prepare(&t); std::multimap<double, std::string> ev; { std::ifstream f(a[2]); std::string l; while (std::getline(f, l)) { double s; if (std::istringstream(l) >> s) ev.insert({s, l}); } }
    const double len = c > 4 ? atof(a[4]) : (ev.empty() ? 1 : ev.rbegin()->first + 6); FILE *o = fopen(a[3], "wb"); double busy = 0, worst = 0; int most = 0; auto e = ev.begin(); auto t0 = std::chrono::steady_clock::now(); double lastPrint = 0;
    for (long n = 0; n * Choir::B < len * 48000; ++n) {
        const double now = n * Choir::B / 48000.; for (; e != ev.end() && e->first <= now; ++e) { std::istringstream s(e->second); double x; std::string w; s >> x >> w; if (w == "on") { int k; float v = .7f; s >> k >> v; q.noteOn(k, v); } else if (w == "off") { int k; s >> k; q.noteOff(k); } else if (w == "bpm") s >> q.song.bpm; else if (w == "play") { s >> q.song.runs; q.song.ppq = 0; } else if (w == "set") { std::string p; float v; s >> p >> v; auto &z = q.s; std::map<std::string, float *> M {{"men", &z.men}, {"women", &z.women}, {"crowd", &z.crowd}, {"mouth", &z.mouth}, {"press", &z.press}, {"swell", &z.swell}, {"life", &z.life}, {"nave", &z.nave}, {"size", &z.size}, {"rise", &z.rise}, {"expr", &z.expr}}; if (M.count(p)) *M[p] = v; else if (p == "follow") z.follow = (int)v; else if (p == "song") z.song = (int)v; else if (p == "level") z.level = (int)v; else if (p == "key") z.fixed = (int)v; else if (p == "scale") z.scale = (int)v; else if (p == "asiplay") z.asIPlay = v > 0; else if (p == "brief") z.brief = v > 0; else if (p == "legato") z.legato = v > 0; } }
        float L[Choir::B], R[Choir::B], x[2 * Choir::B]; const auto t1 = std::chrono::steady_clock::now(); q.render(L, R); const double us = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count(); busy += us; worst = std::max(worst, us); most = std::max(most, q.singers()); for (int i = 0; i < Choir::B; ++i) { x[2 * i] = L[i]; x[2 * i + 1] = R[i]; } fwrite(x, 4, 2 * Choir::B, o);
        if (c > 5 && now - lastPrint > 1.7) { lastPrint = now; printf("%6.1f rise %.2f bar %d root %d singers %d men %.2f women %.2f share %.2f keys", now, q.rise, q.follow.bar, q.follow.now.root, q.singers(), q.menNow, q.womenNow, q.share); for (auto &l : q.line) if (l.on) printf(" %d", l.key); puts(""); } }
    fclose(o); printf("%.1f s of sound in %.1f s = %.1f %% of one core, worst block %.2f of its time, at most %d singers\n", len, busy, 100 * busy / len, worst / (Choir::B / 48000.), most); (void)t0; return 0;
}
