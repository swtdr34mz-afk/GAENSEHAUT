/* SPDX-License-Identifier: MPL-2.0
 * SCALE: only tones of the scale come out of the keyboard, as on the flutes of this family. Every white key is a tone of it, middle C the root;
 * or five of them lie on the five black keys. The choir takes its chords from the same scale. Semitones from the root. */
#pragma once
namespace scales
{
enum { OFF, WHITE, BLACK };
struct Scale { const char *name; int st[7]; int five[5]; };
static const Scale SCALES[] = {
    {"MINOR",    {0, 2, 3, 5, 7, 8, 10}, {0, 3, 5, 7, 10}},
    {"HARMONIC", {0, 2, 3, 5, 7, 8, 11}, {0, 3, 5, 7, 11}},
    {"MAJOR",    {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 7, 9}},
    {"DORIAN",   {0, 2, 3, 5, 7, 9, 10}, {0, 3, 5, 7, 10}},
    {"PHRYGIAN", {0, 1, 3, 5, 7, 8, 10}, {0, 1, 5, 7, 10}},
    {"SPANISH",  {0, 1, 4, 5, 7, 8, 10}, {0, 1, 4, 7, 8}},
    {"GYPSY",    {0, 2, 3, 6, 7, 8, 11}, {0, 3, 6, 7, 11}},
};
constexpr int NSCALES = (int)(sizeof(SCALES) / sizeof(SCALES[0])), MINOR = 0, MAJOR = 2;
constexpr int SONGS = 3;      /* CHORDS 1 to 3 (rounds.h) */
inline int floorDiv(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
struct Tone { bool on; int key; int step; };      /* the key it sounds as; how many steps of the scale above the root next to middle C */
inline int home(int root) { return 60 + (root > 6 ? root - 12 : root); }
inline int step(int scale, int n) { const int o = floorDiv(n, 7); return 12 * o + SCALES[scale].st[n - 7 * o]; }
inline Tone map(int key, int mode, int scale, int root)
{
    if (mode == OFF) return {true, key, 0};
    static const int W[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6}, B[12] = {-1, 0, -1, 1, -1, -1, 2, -1, 3, -1, 4, -1};
    const int oct = floorDiv(key, 12) - 5, n = (mode == WHITE ? W : B)[key - 12 * (oct + 5)]; if (n < 0) return {false, key, 0};
    if (mode == WHITE) return {true, home(root) + step(scale, 7 * oct + n), 7 * oct + n};
    int s = 0; while (SCALES[scale].st[s] != SCALES[scale].five[n]) ++s; return {true, home(root) + 12 * oct + SCALES[scale].five[n], 7 * oct + s};
}
}
