/* SPDX-License-Identifier: MPL-2.0
 * every key by itself, at the pitch it is really sung (women and men, no octave folding), for even.py: keys PCMDIR OUT.f32 WHO(0 men, 1 women, 2 both) FIRST LAST RISE NAVE SIZE   two tones of 5 s for every key */
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include "../../dsp/choir.h"
using namespace gh;
int main(int, char **a)
{
    static Tank t; const std::string dir = a[1]; auto slurp = [](const std::string &n) { std::ifstream f(n, std::ios::binary); return std::vector<char>((std::istreambuf_iterator<char>(f)), {}); };
    auto d = slurp(dir + "/voices.bin"); t.parse(d.data(), d.size()); for (int g = 0; g < 2; ++g) { auto x = slurp(dir + (g ? "/women.s16" : "/men.s16")); t.pcm[g].assign(x.size() / 2 + 4096, 0); std::memcpy(t.pcm[g].data(), x.data(), x.size()); } t.people([] { return false; });
    const int who = std::stoi(a[3]); std::ofstream o(a[2], std::ios::binary); auto c = std::make_unique<Choir>();
    c->s.follow = who == 2; c->s.hand = true; c->s.asIPlay = false; c->s.rise = std::stof(a[6]); c->s.legato = false; c->s.nave = std::stof(a[7]); c->s.size = std::stof(a[8]); if (who < 2) (who ? c->s.men : c->s.women) = 0; c->prepare(&t); float L[Choir::B], R[Choir::B]; auto run = [&](int n) { while (n-- > 0) { c->render(L, R); for (int i = 0; i < Choir::B; ++i) { o.write((const char *)&L[i], 4); o.write((const char *)&R[i], 4); } } };
    for (int k = std::stoi(a[4]); k <= std::stoi(a[5]); ++k) for (int i = 0; i < 2; ++i) { c->idle = 0; c->noteOn(k, .7f); run(1275); c->noteOff(k); run(600); }
}
