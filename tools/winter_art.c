/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter page's art (docs/WINTER.md, "The site"), drawn with the game's own functions on this computer:
 * tools/winter_page.py compiles this with the firmware inside it and reads the pictures it writes.
 *   winter_art OUT        OUT-keyart-NNN.ppm (344 x 120), OUT-og-NNN.ppm (200 x 200), OUT-trail-000.ppm (400 x 44),
 *                         OUT-mark-000.ppm (64 x 64), OUT-lights-NNN.ppm (80 x 14) */
#define main fm_host_main
#include "../firmware/src/fm_arcave.c"
#undef main

static const char *art_out;
static void art_save(const char *name, int n, int32_t w, int32_t h)
{
    char p[600]; FILE *f; int32_t x, y;
    snprintf(p, sizeof p, "%s-%s-%03d.ppm", art_out, name, n);
    if (!(f = fopen(p, "wb"))) { perror(p); exit(1); }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            col_t c = *FBP(x - AC_MX, y);
            fputc((c >> 11 & 31) * 255 / 31, f); fputc((c >> 5 & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f);
        }
    fclose(f);
}
/* snow that comes round exactly once the loop does (every flake falls a whole number of times the height) */
static void art_snow(uint32_t t, uint32_t loop, int32_t n, int32_t w, int32_t h, uint32_t seed)
{
    int32_t i;
    for (i = 0; i < n; i++) {
        uint32_t a = ihash(seed + (uint32_t)i * 3u), b = ihash(seed + (uint32_t)i * 3u + 1u), c = ihash(seed + (uint32_t)i * 3u + 2u);
        int32_t big = i % 7 == 0 ? 2 : i % 3 == 0 ? 1 : 0, k = 1 + big + (int32_t)(a & 1u);
        int32_t y = (int32_t)(((uint64_t)t * (uint32_t)(k * (h + 8)) / loop + b * (uint32_t)h / 65536u) % (uint32_t)(h + 8)) - 4;
        int32_t x = (int32_t)(c * (uint32_t)w / 65536u) + (isin((int32_t)((uint64_t)t * 65536u * 2u / loop) + (int32_t)a) * 3 >> 14);
        galpha(big ? 230 : 120 + (int32_t)(a & 63u));
        wn_flake(x - AC_MX, y, big, big ? WNC_SNOW : WNC_ICE);
    }
    galpha(256);
}
/* snow on each letter of a word, as on the title's name */
static void art_cap(const char *s, int32_t x, int32_t y, int32_t sc)
{
    char one[2] = {0, 0};
    for (; *s; s++) { one[0] = *s; if (*s != ' ' && *s != '-') wnc_letter_cap(x, y, *s, sc); x += gtextw(one, sc) + sc + (*s == ' ' ? sc : 0); }
}
static int32_t art_words(const char *s, int32_t x, int32_t y, col_t c, int32_t sc)   /* letter by letter, as the title spaces them */
{
    char one[2] = {0, 0};
    for (; *s; s++) { one[0] = *s; gtext(x, y, one, c, sc); x += gtextw(one, sc) + sc + (*s == ' ' ? sc : 0); }
    return x;
}
/* the ground: a lit line of snow, the ice glow under it in dashes, w wide */
static void art_ground(int32_t w, int32_t y, uint32_t seed)
{
    static const uint32_t C[3] = {0x3f7fae, 0x7a2834, 0x1f6b45};
    int32_t r, x, X0 = -AC_MX;
    ghl(X0, X0 + w, y, WNC_SNOW); ghl(X0, X0 + w, y + 1, WNC_SHADE);
    for (r = 0; r < 3; r++)
        for (x = -(int32_t)(ihash(seed + (uint32_t)r) % 20u); x < w; x += 22 + (int32_t)(ihash(seed + (uint32_t)(x + 60 * r)) % 9u)) {
            int32_t a = imax(0, x), b = imin(w, x + 10 + (int32_t)(ihash(seed + (uint32_t)(x + 7)) % 5u));
            if (b > a) ghl(X0 + a, X0 + b, y + 4 + r * 3, HEXC(C[r]));
        }
    for (x = 6; x < w - 14; x += 26 + (int32_t)(ihash(seed + (uint32_t)x) % 30u))
        wn_drift(X0 + x, X0 + x + 9 + (int32_t)(ihash(seed + (uint32_t)x + 3u) % 14u), y - 1, 1, seed + (uint32_t)x, WNC_SNOW);
}
static void art_mush(int32_t x, int32_t y, int32_t s, int32_t cap, uint32_t t, uint32_t loop)
{
    mush_draw(x - AC_MX, y, s, th->caps[cap], th->stem, 128 + (isin((int32_t)((uint64_t)t * 65536u * 3u / loop) + x * 900) * 90 >> 14));
}
static void art_begin(uint32_t t) { fm1_ms = t; gclear(0); galpha(256); gclip_xall(); }

int main(int argc, char **argv)
{
    int i; int32_t X = -AC_MX;
    if (argc < 2) return 1;
    art_out = argv[1];
    ac_wide(AC_MX); hat_init();
    look_i = 0; wn_classic = 0; th = &LOOKS[0];
    for (i = 0; i < 120; i++) {                  /* the key art: 12 s, 100 ms each (the brim's wave is 4 s) */
        uint32_t t = (uint32_t)i * 100u, L = 12000u; int32_t gy = 100;
        static const struct { int16_t x, s; uint8_t c; } M[7] = {{22, 70, 3}, {50, 80, 2}, {80, 96, 4}, {112, 106, 0}, {146, 122, 1}, {184, 142, 3}, {226, 170, 4}};
        int32_t k, bl = t % 6000u > 5700u ? iabs((int32_t)(t % 6000u) - 5800) * 256 / 200 : 256;
        art_begin(t);
        for (k = 0; k < 26; k++) wn_twinkle(X + (int32_t)(ihash((uint32_t)k + 70u) % 344u), 4 + (int32_t)(ihash((uint32_t)k + 170u) % 80u), t, (uint32_t)k, WNC_ICE);
        art_snow(t, L, 44, 344, 120, 900u);
        galpha(18); gdisc(X + 288, 60, 50, WNC_ICE); galpha(256);
        grect(X + 11, 8, 203, 36, 0);              /* (no flake over the words) */
        art_words("FOLLOW THE", X + 14, 14, WNC_ICE, 1);
        art_words("GLOWING MUSHROOMS", X + 14, 29, th->text, 2); art_cap("GLOWING MUSHROOMS", X + 14, 29, 2);
        art_ground(344, gy, 5u);
        wn_tree(X + 205, gy, 29, t, 3u, 0);
        wn_gift(X + 163, gy, 8, 6, WNC_RED, WNC_GOLD);
        for (k = 0; k < 7; k++) art_mush(M[k].x, gy, M[k].s, M[k].c, t, L);
        hat_draw(X + 284, 82, 256, HEXC(0x0c1216), th->hat_eye, th->hat_pupil, bl, -160, 1, th->hat_rim, 256);
        art_save("keyart", i, 344, 120);
    }
    for (i = 0; i < 120; i++) {                  /* the picture a shared link shows: the title, square */
        uint32_t t = (uint32_t)i * 100u; const char *s = "FM-ARCAVE"; char one[2] = {0, 0}; int32_t w = 0, k, x;
        int32_t bl = t % 6000u > 5700u ? iabs((int32_t)(t % 6000u) - 5800) * 256 / 200 : 256;
        art_begin(t);
        art_snow(t, 12000u, 46, 200, 200, 300u);
        wn_lights(X - 3, 1, X + 70, 2, 18, 6, t, 3u); wn_lights(X + 130, 2, X + 203, 1, 18, 6, t, 1u);
        hat_draw(X + 100, 110, 256, HEXC(0x0c1216), th->hat_eye, th->hat_pupil, bl, 0, 1, th->hat_rim, 256);
        for (k = 0; s[k]; k++) { one[0] = s[k]; w += gtextw(one, 3) + 3; }
        x = X + 100 - (w - 3) / 2;
        art_words(s, x, 152, th->text, 3); for (k = 0; s[k]; k++) { one[0] = s[k]; wnc_letter_cap(x, 152, s[k], 3); x += gtextw(one, 3) + 3; }
        art_save("og", i, 200, 200);
    }
    {                                            /* the trail along the cover's foot */
        int32_t gy = 32;
        art_begin(700);
        art_snow(700, 12000u, 26, 400, 44, 77u);
        art_ground(400, gy, 9u);
        wn_snowman(X + 104, gy, 190, 1, 0);
        wn_tree(X + 236, gy, 27, 700, 5u, 0);
        wn_gift(X + 250, gy, 8, 6, WNC_BLUE, WNC_SNOW); wn_gift(X + 221, gy, 7, 7, WNC_RED, WNC_GOLD);
        wn_cane(X + 316, gy, 14, 1); wn_cane(X + 28, gy, 12, 1);
        art_mush(70, gy, 80, 3, 0, 1); art_mush(150, gy, 100, 2, 0, 1); art_mush(200, gy, 116, 4, 0, 1); art_mush(278, gy, 146, 0, 0, 1); art_mush(357, gy, 210, 4, 0, 1);
        art_save("trail", 0, 400, 44);
    }
    {                                            /* the mark, large */
        art_begin(700);
        art_snow(700, 12000u, 12, 64, 64, 20u);
        ghl(X + 12, X + 52, 46, WNC_SNOW); ghl(X + 12, X + 52, 47, WNC_SHADE);
        ghl(X + 20, X + 30, 50, HEXC(0x3f7fae)); ghl(X + 40, X + 50, 50, HEXC(0x3f7fae)); ghl(X + 22, X + 36, 53, HEXC(0x7a2834));
        art_mush(32, 46, 250, 0, 0, 1);
        wn_drift(X + 14, X + 26, 45, 1, 4u, WNC_SNOW); wn_drift(X + 40, X + 51, 45, 1, 8u, WNC_SNOW);
        art_save("mark", 0, 64, 64);
    }
    for (i = 0; i < 20; i++) {                   /* a string of lights, one sag of it: put side by side it goes on */
        art_begin((uint32_t)i * 140u);
        wn_lights(X, 1, X + 80, 1, 9, 5, (uint32_t)i * 140u, 3u);
        art_save("lights", i, 80, 14);
    }
    return 0;
}
