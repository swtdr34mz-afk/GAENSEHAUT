// the choir through the church of HEILANDZACK: in.f32 (stereo) out.f32 gain
#include "hzdsp/sounds.h"
#include <cstdio>
#include <cstdlib>
int main(int c, char **a) { auto S = hz::sounds(); static hz::Organ o; o.prepare(48000); hz::choose(o, S[1]); o.church.still = false; if (c > 7) o.church.hi = 1 - std::exp(-hz::TAU * (float)atof(a[7]) / 48000.f); const float g = (float)atof(a[3]), dk = c > 4 ? (float)atof(a[4]) : 1, wk = c > 5 ? (float)atof(a[5]) : 1; const bool glue = c <= 6 || atoi(a[6]); FILE *f = fopen(a[1], "rb"), *h = fopen(a[2], "wb"); float b[64], L[32], R[32]; const int BL = hz::BL;
    while (fread(b, 8, (size_t)BL, f) == (size_t)BL) { for (int i = 0; i < BL; ++i) { L[i] = g * b[2 * i]; R[i] = g * b[2 * i + 1]; } o.church.run(L, R, BL, o.dry * dk, o.wet * wk); if (glue) o.glue(L, R); for (int i = 0; i < BL; ++i) { b[2 * i] = L[i]; b[2 * i + 1] = R[i]; } fwrite(b, 8, (size_t)BL, h); } fclose(h); printf("BL %d dry %.2f wet %.2f noble %.1f\n", BL, o.dry, o.wet, o.church.noble); }
