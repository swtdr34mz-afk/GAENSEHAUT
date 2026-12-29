/* SPDX-License-Identifier: MPL-2.0
 * GAENSEHAUT - what FOLLOW sings: rounds of chords as churches have them. CHORALE: hymns, plain chords that walk home. GOSPEL: slow and wide, sevenths, tones held over, the fourth
 * that turns minor. CANON: a ground of four chords that comes round again and again; one and three are relatives, two and four too, so a melody still fits when it is sung two chords later.
 * How to read: the step of the major scale (b, #), m minor, 7 and j the small and the large seventh, s the fourth instead of the third, /x the bass; a|b: b is sung as soon as the melody rubs against a. */
#pragma once
#include "scales.h"
namespace rounds
{
enum { CHORALE, GOSPEL, CANON, STYLES };
constexpr int SONGS = scales::SONGS, MOST = 16;
static const char *const T[STYLES][6][SONGS] = {
    {   {"1m b6 b3 b7 1m 4m 5 1m b6 b3 4m 1m b6 4m 5 1m", "1m 4m b7 b3 b6 4m 5 1m 1m 4m b7 b3 b6 b2/4|4m 5 1m", "1m b7 b6 5 4m 1m 5 1m 1m 5/7|5m/b7 b7 4/6|4m/b6 b6 1m/5 5 1m"},
        {"1 5 6m 4 1 4 5 1 1 5/7 6m 3m 4 1/3 5 1", "1 6m 2m 5 1 4 5 1 1 6m 4 1/3 2m 4 5 1", "1 3m 4 5 6m 4 5 1 6m 3m 4 1 2m 1/3 5 1"},
        {"1m 1m 4 4 b7 b7 1m 1m b3 b7 4 1m b3 4 5m 1m", "1m 4 1m 5m b3 4 5m 1m", "1m b7 4 1m b3 b7 5m 1m"},
        {"1m 1m b2 b2 b7m b2 1m 1m", "1m 4m b2 1m b6 4m b2 1m", "1m b3 b2 1m 4m b7m b2 1m"},
        {"1 1 b2 b2 b7m b2 1 1", "1 4m b2 1 4m b7m b2 1", "1 b2 b7m 1 4m b7m b2 1"},
        {"1m 1m 5 5 b6 5 1m 1m", "1m b6 5 1m b6 1m 5 1m", "1m 5 b6 5 1m b6 5 1m"} },
    {   {"1m 1m b6j b6 4m7 4m7 5s 5 b6j b7 1m 1m/b3 4m7 b6j 5s 5", "1m b3/5 b6j b7 1m/b3 4m7 b6 b7 1m 5m/b7|5/7 b6j b3/5 4m7 1m/5 b2j/4|4m7 5", "1m 4m/1 1m 1m b6j b3 4m7 1m b6j b7 1m/b3 4m7 1m/5 b6 4m7 1m"},
        {"1 17/3|1/3 4 4m|4 1/5 6m7 5s 5 1 3|3m 6m7 17/3|1/3 4 1/5 5s 1", "1 5/7 6m7 4 1/3 4 5s 5 6m7 3m7 4j 1/3 2m7 1/3 4 5s", "1 4/1 1 5/7 6m7 2m7 4 1 4 1/3 2m7 6m7 1/5 4 4m|4 1"},
        {"1m 1m 4 4 1m/b3 b7 4/6 1m", "1m7 b7 4/6 4 b3 b7 4 1m", "1m 5m7 b7 4 1m/5 5m7 4 1m"},
        {"1m 1m b2j b2j b6 b7m b2 1m", "1m b6 b2j b2j 4m7 1m/b3 b2 1m", "1m b3 b6 b2j 4m7 b6 b2 1m"},
        {"1 1 b2j b2j 4m b2 b2 1", "1 4m/1 1 b2 4m b7m b2 1", "1 b2/1 1 1 4m 4m b2 1"},
        {"1m 1m b6j b6j 1m/5 1m/5 5 1m", "1m b6 1m/5 5 1m/b3 b6 5 1m", "1m 5/7 1m/b3 b6 1m/5 5 1m 1m"} },
    {   {"1m b7 b6 5m|5", "1m 5m|5 b3 b7", "1m 4m b3 b6"}, {"1 5 6m 3m", "1 4 6m 2m", "1 2m 3m 4"}, {"1m b7 b3 b7", "1m 5m b3 b7", "1m 4 1m 4"},
        {"1m b2 1m b2", "1m b7m b3 b2", "1m 4m b6 b2"}, {"1 b2 1 b2", "1 b2 1 b7m", "1 4m 1 b2"}, {"1m 5 1m 5", "1m 5 b6 5", "1m 5/7 b6 5"} } };
/* the Amen when the melody has ended: the chord before the last one, and the last one, in minor with the bright third of old churches */
static const char *const AMEN[6][2] = {{"4m", "1"}, {"4", "1"}, {"4", "1"}, {"b2", "1"}, {"b2", "1"}, {"5", "1m"}};
struct Chord { int root = 0, n = 0, pc[5] = {}, third = -1, base = 0; };      /* semitones above the key. root: the bass. base: what it is built on */
inline int family(int scale) { return scale < 2 ? 0 : scale - 1; }
inline const char *skip(const char *s, int words) { while (words > 0 && *s) if (*s++ == ' ') --words; return s; }
inline int length(int style, int scale, int song) { int n = 1; for (const char *s = T[style][family(scale)][song]; *s; ++s) n += *s == ' '; return n; }
inline int step(const char *&s) { static const int M[8] = {0, 0, 2, 4, 5, 7, 9, 11}; int a = 0; while (*s == 'b' || *s == '#') a += *s++ == 'b' ? -1 : 1; const int d = *s >= '1' && *s <= '7' ? *s++ - '0' : 1; return (M[d] + a + 12) % 12; }
inline Chord read(const char *s, int scale, bool other)
{
    if (other) { const char *q = s; while (*q && *q != ' ' && *q != '|') ++q; if (*q == '|') s = q + 1; }
    Chord c; c.base = step(s); int third = 4, seven = -1; for (; *s && *s != ' ' && *s != '|' && *s != '/'; ++s) { if (*s == 'm') third = 3; else if (*s == '7') seven = 10; else if (*s == 'j') seven = 11; else if (*s == 's') third = 5; } int bass = c.base; if (*s == '/') { ++s; bass = step(s); }
    if (scale == 1) { if (c.base == 3) { c.base = 0; third = 3; if (bass == 3) bass = 0; } else if (c.base == 10) { c.base = 7; third = 4; if (bass == 10) bass = 7; } else if (c.base == 7 && third == 3) { third = 4; if (bass == 10) bass = 11; } if (c.base == 0 && seven == 10) seven = -1; }      /* HARMONIC has no small seventh: the third and the seventh give way */
    c.root = bass; auto add = [&](int x) { x %= 12; for (int i = 0; i < c.n; ++i) if (c.pc[i] == x) return; c.pc[c.n++] = x; }; add(bass); add(c.base); add(c.base + third); add(c.base + 7); if (seven > 0) add(c.base + seven); c.third = third == 5 ? -1 : (c.base + third) % 12; return c;
}
inline Chord chord(int style, int scale, int song, int bar, bool other = false) { return read(skip(T[style][family(scale)][song], bar % length(style, scale, song)), scale, other || scale == 1); }
inline Chord amen(int style, int scale, bool last) { return read(style == GOSPEL && scale == scales::MAJOR && !last ? "4m" : AMEN[family(scale)][last ? 1 : 0], scale, false); }
}
