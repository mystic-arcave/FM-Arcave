/* The search for sy_sine's three constants and its rounding (docs/reports/own-sine/REPORT.md).
   sin(pi/2 x) ~= x (a - x^2 (b - x^2 c)) on the quarter wave; t = 0..32768 is x = 0..1 (15 bits and the top).
     x2 = (t * t + r1) >> S;  u = B - ((x2 * C + r2) >> X);  v = A - ((x2 * u + r3) >> X);  y = (t * v + r4) >> 16
   with x2 in Q(X) (X = 30 - S: 15 or 16) and A, B, C in Q16, all products unsigned (the largest, t * v, is under
   2^32). r1..r4 are 0 (floor) or half (round). Every one of the quarter's 32769 values is tried (the other three
   quarters are this one mirrored and negated, exactly). Kept: y(0) = 0, y(32768) >= 32767 (the top, brought to
   32767); printed with the number of places where it steps back down (by one; 0: never decreasing), the largest
   and the RMS error against 32767 sin.
   (A first search with everything in Q15, as the lead's sketch has it, found nothing: v in Q15 moves in steps big
   enough that y goes back down by one now and then, e.g. at t = 21748 with A 51454, B 21027, C 2342.)
   cc -O3 -o sine_search sine_search.c -lm && ./sine_search ROUNDING(0-15) X(15|16) > candidates-R-X.txt
   (sort -n: the never-decreasing ones first, then by the largest error) */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static double ref[32769];

int main(int argc, char **argv)
{
    const double PI = 3.14159265358979323846;
    int rm = argc > 1 ? atoi(argv[1]) : 0, X = argc > 2 ? atoi(argv[2]) : 16, S = 30 - X;
    uint32_t r1 = rm & 1 ? 1u << (S - 1) : 0, r2 = rm & 2 ? 1u << (X - 1) : 0, r3 = rm & 4 ? 1u << (X - 1) : 0,
             r4 = rm & 8 ? 1u << 15 : 0;
    int32_t t, A, B, C;
    for (t = 0; t <= 32768; t++) ref[t] = 32767.0 * sin(PI / 2 * t / 32768.0);
    printf("# rounding %d X %d; nominal Q16: A %.1f B %.1f C %.1f\n", rm, X, PI / 2 * 65536, (PI - 2.5) * 65536,
           (PI / 2 - 1.5) * 65536);
    for (A = 102860; A <= 102960; A++)
        for (B = 41990; B <= 42110; B++)
            for (C = 4560; C <= 4760; C++) {
                uint32_t x2, u, v, y, prev = 0;
                double mx = 0, ss = 0, e;
                int ok = 1, back = 0;
                x2 = (32768u * 32768u + r1) >> S; u = (uint32_t)B - ((x2 * (uint32_t)C + r2) >> X);
                v = (uint32_t)A - ((x2 * u + r3) >> X); y = (32768u * v + r4) >> 16;
                if (y < 32767 || y > 32780) continue;
                for (t = 0; t <= 32768; t++) {
                    x2 = ((uint32_t)t * (uint32_t)t + r1) >> S;
                    u = (uint32_t)B - ((x2 * (uint32_t)C + r2) >> X);
                    v = (uint32_t)A - ((x2 * u + r3) >> X);
                    y = ((uint32_t)t * v + r4) >> 16;
                    if (y > 32767) y = 32767;
                    if (t == 0 && y != 0) { ok = 0; break; }
                    if (y < prev) back++;
                    prev = y;
                    e = fabs((double)y - ref[t]);
                    if (e > mx) { mx = e; if (mx > 6.0) { ok = 0; break; } }
                    ss += e * e;
                }
                if (ok) printf("%d %.4f %.4f A %d B %d C %d r %d X %d\n", back, mx, sqrt(ss / 32769), A, B, C, rm, X);
            }
    return 0;
}
