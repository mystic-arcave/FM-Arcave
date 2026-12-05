/* SPDX-License-Identifier: GPL-3.0-only */
/* The winter skin (docs/WINTER.md): every cosmetic of the profile's catalogue in its holiday variant, drawn in place of
 * its own while WN is true. Included by ac_deco.h (only when AC_WINTER is 1), after the place on Rock (rk_...) and the
 * stone's colours. Each thing keeps its name, its place and its size; only the picture is a wintry one:
 *   stones   MOSSY snow on the moss, TOADSTOOL a red Christmas jumper, MARBLE a snowball, ZEBRA a candy cane, LAVA a
 *            Christmas pudding (icing, holly, the brandy burning in its cracks), ICE a snowflake frozen in it, GOLD a
 *            bauble, GALAXY a Christmas night, DISCO a mirror bauble in the fairy lights' colours;
 *   hats     SPROUT holly with snow, PARTY HAT an elf's hat, FLOWER a poinsettia, MUSHROOM CAP snow and icicles,
 *            HEADPHONES earmuffs, TOP HAT a snowman's, PROPELLER a knitted one, HALO tinsel and lights, WIZARD HAT a
 *            little Santa's hat (as the Hat's own), CROWN snow on its points and an ermine band;
 *   faces    BLUSH cold cheeks, BROWS frosted, GLASSES steamed up, MOUSTACHE Santa's, MONOCLE frosted, EYEPATCH a
 *            snowflake on it, SHADES ski goggles, SUNGLASSES a snowy sunset in them;
 *   sparks   (whatever throws them) dots and stars as snowflakes and stars, rings of frost, notes and hearts iced,
 *            bubbles as baubles, a zap of ice, flames that cool to snowflakes, dust as snow, the rainbow in the fairy
 *            lights' colours;
 *   jumps    a kick of snow off the ground, flakes on a flip's arc, a snow whirl round a twirl, glints at a big air's
 *            top, frost where the ghosts were;
 *   tickets  gift tags: red and green by turns, gold edged, a ribbon, a hole for the string.
 * Only drawing: nothing here is kept, nothing the game reads is changed, no random number of the game's is taken; the
 * alpha is left as found.
 * ac_deco.h includes this twice: first before the stones' patterns (the stones, hats and faces), then after the sparks'
 * kinds are named (the sparks, the jumps, the tickets). */
#ifndef WN_DECO_ROCK
#define WN_DECO_ROCK

/* the stones' colours in winter (body, rim, moss, eye, pupil; 0: the look's own, as PF_BODY) */
static const pf_body_t WN_BODY[10] = {
    {0, 0, 0, 0, 0},
    {0, 0, HEXC(0x3fae5a), 0, 0},                                                     /* MOSSY: the moss under snow */
    {HEXC(0xd02a36), HEXC(0xfff4e8), HEXC(0xfff4e8), HEXC(0xfff4e8), HEXC(0x1a0a08)}, /* TOADSTOOL: a Christmas jumper */
    {HEXC(0xf4f8ff), HEXC(0x8fb4dc), HEXC(0xdceaf8), HEXC(0x26344a), HEXC(0xf4f8ff)}, /* MARBLE: a snowball */
    {HEXC(0xfbf4ee), HEXC(0xe8404c), HEXC(0xe8404c), HEXC(0x101014), HEXC(0xfbf4ee)}, /* ZEBRA: a candy cane */
    {HEXC(0x3a1a0c), HEXC(0x8a4a22), HEXC(0x5a2c12), HEXC(0xffe0a0), HEXC(0x3a1a0c)}, /* LAVA: a Christmas pudding */
    {HEXC(0xbfe8ff), HEXC(0xffffff), HEXC(0xffffff), HEXC(0x14365a), HEXC(0xbfe8ff)}, /* ICE */
    {HEXC(0xf2c230), HEXC(0xfff0a0), HEXC(0xfff0a0), HEXC(0x4a2c00), HEXC(0xf2c230)}, /* GOLD: a bauble */
    {HEXC(0x0c1a48), HEXC(0x6cc8ff), HEXC(0x9fd8ff), HEXC(0xffffff), HEXC(0x0c1a48)}, /* GALAXY: a Christmas night */
    {HEXC(0x2a3040), HEXC(0xdfeaf2), HEXC(0xdfeaf2), HEXC(0xffffff), HEXC(0x000000)}, /* DISCO: a mirror bauble */
};

/* a snowflake at Rock's point (px, py), its reach rr tenths (0 below a pixel: a dot) */
static void wn_rk_flake(const rk_t *k, int32_t px, int32_t py, int32_t rr, col_t c)
{
    int32_t x, y;
    rk_pt(k, px, py, &x, &y); wn_flake(x, y, rr * k->z / 2560, c);
}
/* a bauble's cap and loop at Rock's top (under any hat) */
static void wn_rk_cap(const rk_t *k)
{
    static const int16_t CAPB[8] = {-14, -72, 14, -72, 11, -86, -11, -86};
    int32_t x, y;
    rk_poly(k, CAPB, 4, HEXC(0xc8d4e0), 0);
    rk_pt(k, 0, -94, &x, &y); gcirc(x, y, rk_len(k, 8), HEXC(0xc8d4e0));
}

/* ---------------------------------------------------------------- the stones' patterns */
static void wn_body(const rk_t *k, int kind, col_t moss, uint32_t tm)
{
    static const int16_t SPOT[4][3] = {{-45, -34, 20}, {10, -54, 18}, {52, -14, 18}, {-66, 2, 12}};
    static const int16_t ZIG[16] = {-74, 30, -56, 20, -38, 30, -20, 20, -2, 30, 16, 20, 34, 30, 52, 20};
    static const int16_t VEIN1[8] = {-70, -20, -20, 10, 10, -5, 60, 30}, VEIN2[6] = {-30, -60, 0, -30, 34, -44};
    static const int16_t STRIPE[4][4] = {{-60, -42, -50, 48}, {-28, -60, -16, 60}, {8, -66, 20, 60}, {44, -58, 54, 44}};
    static const int16_t ICING[24] = {-82, -26, -64, -60, -24, -80, 20, -78, 62, -60, 86, -26, 66, -18, 54, -34, 30, -22, 6, -36,
                                      -24, -24, -52, -36};
    static const int16_t CRACK1[12] = {-70, 10, -40, -2, -25, 22, 5, 6, 20, 35, 55, 15};
    static const int16_t FACET[4][4] = {{-58, -56, -10, 0}, {-10, 0, -38, 58}, {-10, 0, 48, -64}, {-10, 0, 74, 36}};
    static const int8_t STAR[7][2] = {{-55, -30}, {-20, 30}, {5, -45}, {40, 10}, {60, -25}, {-45, 35}, {20, 45}};
    uint32_t a0 = ga;
    int32_t i, x, y;
    switch (kind) {
    case 1:                                      /* MOSSY: the tufts, snow lying on each */
        rk_disc(k, -34, -58, 22, moss); rk_disc(k, 18, -66, 26, moss); rk_disc(k, 62, -34, 17, moss); rk_disc(k, -70, -10, 13, moss);
        rk_disc(k, -36, -68, 14, WNC_SNOW); rk_disc(k, 16, -78, 17, WNC_SNOW); rk_disc(k, 62, -44, 10, WNC_SNOW); rk_disc(k, -72, -18, 7, WNC_SNOW);
        break;
    case 2:                                      /* TOADSTOOL: a jumper, its spots knitted snowflakes, a zigzag band */
        for (i = 0; i < 4; i++) wn_rk_flake(k, SPOT[i][0], SPOT[i][1], SPOT[i][2], WNC_SNOW);
        rk_path(k, ZIG, 8, WNC_SNOW);
        break;
    case 3:                                      /* MARBLE: a snowball, its creases blue, a glint */
        rk_path(k, VEIN1, 4, WNC_SHADE); rk_path(k, VEIN2, 3, HEXC(0xb8d0ec));
        rk_pt(k, -40, -34, &x, &y); wn_twinkle(x, y, tm, 3u, WNC_ICE);
        break;
    case 4:                                      /* ZEBRA: a candy cane's stripes */
        for (i = 0; i < 4; i++) {
            col_t c = i & 1 ? WNC_GREEN : WNC_RED;
            rk_line(k, STRIPE[i][0], STRIPE[i][1], STRIPE[i][2], STRIPE[i][3], c);
            rk_line(k, STRIPE[i][0] + 6, STRIPE[i][1], STRIPE[i][2] + 6, STRIPE[i][3], c);
            if (!(i & 1)) rk_line(k, STRIPE[i][0] + 12, STRIPE[i][1], STRIPE[i][2] + 12, STRIPE[i][3], c);
        }
        break;
    case 5: {                                    /* LAVA: a pudding, the brandy burning in its cracks, icing, holly */
        col_t c = mix565(HEXC(0xff7a20), HEXC(0x9fd0ff), (uint32_t)(ipulse(tm, 1500) >> 3));
        rk_path(k, CRACK1, 6, c);
        rk_poly(k, ICING, 12, WNC_SNOW, 0);
        rk_disc(k, -14, -80, 9, WNC_GREEN); rk_disc(k, 14, -82, 9, WNC_PINE); rk_disc(k, 0, -78, 6, WNC_RED);
        break;
    }
    case 6:                                      /* ICE: a snowflake frozen in it */
        for (i = 0; i < 4; i++) rk_line(k, FACET[i][0], FACET[i][1], FACET[i][2], FACET[i][3], WNC_FROST);
        ga = a0 * 200u >> 8; wn_rk_flake(k, 8, 6, 40, WNC_SNOW); ga = a0;
        rk_disc(k, -40, -30, 7, HEXC(0xffffff));
        break;
    case 7: {                                    /* GOLD: a bauble, two bands, its cap; the glint goes across */
        int32_t t = (int32_t)(tm % 2400u);
        rk_line(k, -80, -50, 80, -50, WNC_RED); rk_line(k, -80, -44, 80, -44, WNC_RED);
        rk_line(k, -80, 36, 80, 36, WNC_RED); rk_line(k, -80, 42, 80, 42, WNC_RED);
        for (i = -2; i <= 2; i++) rk_disc(k, i * 30, -47, 4, WNC_SNOW);
        if (t < 900) { int32_t px = -50 + t * 100 / 900; rk_line(k, px + 12, -42, px - 12, 34, HEXC(0xffffff)); }
        wn_rk_cap(k);
        break;
    }
    case 8:                                      /* GALAXY: a Christmas night: snowflakes glinting, one gold star */
        for (i = 0; i < 7; i++) {
            ga = (a0 * (uint32_t)(60 + ipulse(tm + (uint32_t)i * 700u, 900 + (uint32_t)i * 170u) * 196 / 256)) >> 8;
            if (i == 1) { rk_pt(k, STAR[i][0], STAR[i][1], &x, &y); ga = a0; wn_star(x, y, imax(1, 16 * k->z / 2560), WNC_GOLD); }
            else wn_rk_flake(k, STAR[i][0], STAR[i][1], 14, i % 3 == 0 ? WNC_ICE : WNC_SNOW);
        }
        ga = a0;
        break;
    case 9:                                      /* DISCO: a mirror bauble, its tiles the fairy lights', changing */
        for (i = 0; i < 20; i++) {
            int32_t gx = i % 5 - 2, gy = i / 5 - 2, px = gx * 27 - 4, py = gy * 25 + 8;
            int16_t q[8];
            if (iabs(px) + iabs(py) > 96) continue;
            if (ihash((uint32_t)i * 77u + tm / 240u) % 3u == 0u) continue;
            q[0] = (int16_t)(px - 11); q[1] = (int16_t)(py - 10); q[2] = (int16_t)(px + 11); q[3] = (int16_t)(py - 10);
            q[4] = (int16_t)(px + 11); q[5] = (int16_t)(py + 10); q[6] = (int16_t)(px - 11); q[7] = (int16_t)(py + 10);
            rk_poly(k, q, 4, wn_fairy((int32_t)(ihash((uint32_t)i * 31u + tm / 240u) % 5u)), 0);
        }
        wn_rk_cap(k);
        break;
    }
}

/* ---------------------------------------------------------------- the hats (k: already the hat's size and place) */
static void wn_hat(const rk_t *k, int kind, col_t line, uint32_t tm)
{
    static const int16_t PARTY[6] = {-46, -66, 44, -70, 4, -172}, ELFB[8] = {-52, -58, 50, -62, 46, -80, -48, -76};
    static const int16_t CAP[14] = {-74, -60, -64, -100, -36, -128, 0, -138, 36, -128, 64, -100, 74, -62};
    static const int16_t SNOWCAP[16] = {-66, -96, -40, -128, 0, -146, 40, -128, 66, -96, 44, -108, 10, -116, -30, -110};
    static const int16_t BAND[14] = {-88, -6, -86, -58, -56, -98, 0, -112, 56, -98, 86, -58, 88, -6};
    static const int16_t BRIM[8] = {-64, -68, 64, -70, 64, -84, -64, -82}, CROWN_T[8] = {-40, -82, 40, -84, 38, -154, -38, -152};
    static const int16_t TBAND[8] = {-40, -94, 40, -96, 40, -108, -40, -106}, TSNOW[12] = {-40, -150, 38, -152, 32, -164, 8, -170, -14, -166, -34, -162};
    static const int16_t DOME[12] = {-48, -68, -40, -98, -16, -114, 16, -114, 40, -98, 48, -70};
    static const int16_t WIZ[14] = {-58, -64, 56, -70, 30, -84, 20, -132, 42, -176, 6, -146, -24, -86};
    static const int16_t FUR[8] = {-62, -56, 60, -62, 56, -80, -58, -74};
    static const int16_t KING[14] = {-48, -66, 48, -70, 54, -124, 28, -100, 2, -132, -24, -100, -52, -120};
    static const int16_t ERM[8] = {-52, -58, 52, -62, 50, -76, -50, -72};
    static const int8_t ICI[4][2] = {{-58, 14}, {-24, 20}, {16, 16}, {50, 22}};   /* x, length */
    int32_t i, x, y;
    switch (kind) {
    case 1:                                      /* SPROUT: holly, its berries, snow on its leaves */
        rk_line(k, 8, -76, 12, -118, WNC_PINE);
        rk_disc(k, -2, -124, 15, WNC_GREEN); rk_disc(k, 26, -128, 15, WNC_GREEN);
        rk_disc(k, -4, -134, 9, WNC_SNOW); rk_disc(k, 24, -139, 9, WNC_SNOW);
        rk_disc(k, 10, -116, 7, WNC_RED); rk_disc(k, 18, -112, 6, WNC_RED);
        break;
    case 2:                                      /* PARTY HAT: an elf's, a fur band, stripes, a bell on its point */
        rk_poly(k, PARTY, 3, WNC_GREEN, line);
        rk_line(k, -22, -102, 28, -106, WNC_RED); rk_line(k, -8, -136, 16, -138, WNC_RED);
        rk_poly(k, ELFB, 4, WNC_SNOW, 0);
        rk_disc(k, 4, -176, 16, WNC_GOLD); rk_line(k, -2, -180, 10, -180, HEXC(0x8a5a10));
        break;
    case 3:                                      /* FLOWER: a poinsettia */
        rk_line(k, 0, -76, 0, -112, WNC_PINE);
        for (i = 0; i < 10; i++) {               /* five green leaves behind, five red bracts over them */
            int32_t an = i * 13107 + (i >= 5 ? 0 : 6553), r = i >= 5 ? 40 : 34, w = i >= 5 ? 14 : 12;
            int16_t p[8];
            p[0] = 0; p[1] = -132;
            p[2] = (int16_t)((isin(an - 5000) * w) >> 14); p[3] = (int16_t)(-132 - ((icos(an - 5000) * w) >> 14));
            p[4] = (int16_t)((isin(an) * r) >> 14); p[5] = (int16_t)(-132 - ((icos(an) * r) >> 14));
            p[6] = (int16_t)((isin(an + 5000) * w) >> 14); p[7] = (int16_t)(-132 - ((icos(an + 5000) * w) >> 14));
            rk_poly(k, p, 4, i >= 5 ? WNC_RED : WNC_PINE, 0);
        }
        rk_disc(k, 0, -132, 8, WNC_GOLD);
        break;
    case 4:                                      /* MUSHROOM CAP: snow on it, icicles under its rim */
        rk_poly(k, CAP, 7, HEXC(0xd8352a), line);
        rk_disc(k, -44, -96, 12, HEXC(0xfff4e8)); rk_disc(k, 46, -92, 9, HEXC(0xfff4e8));
        rk_poly(k, SNOWCAP, 8, WNC_SNOW, 0);
        for (i = 0; i < 4; i++) rk_line(k, ICI[i][0], -62, ICI[i][0] + 2, -62 + ICI[i][1], WNC_ICE);
        break;
    case 5:                                      /* HEADPHONES: earmuffs, white and fluffy on a red band */
        rk_path(k, BAND, 7, WNC_RED);
        for (i = -1; i <= 1; i += 2) {
            int32_t j;
            for (j = 0; j < 6; j++) rk_disc(k, i * 92 + ((icos(j * 10922) * 26) >> 14), 4 + ((isin(j * 10922) * 26) >> 14), 12, WNC_SNOW);
            rk_disc(k, i * 92, 4, 28, WNC_SNOW); rk_disc(k, i * 92, 4, 12, WNC_SHADE);
        }
        break;
    case 6:                                      /* TOP HAT: a snowman's, snow on it, holly in the band */
        rk_poly(k, BRIM, 4, HEXC(0x14141c), line); rk_poly(k, CROWN_T, 4, HEXC(0x14141c), line);
        rk_poly(k, TBAND, 4, HEXC(0xc03040), 0);
        rk_poly(k, TSNOW, 6, WNC_SNOW, 0); rk_line(k, -64, -84, -42, -84, WNC_SNOW); rk_line(k, 44, -86, 64, -86, WNC_SNOW);
        rk_disc(k, -30, -104, 8, WNC_GREEN); rk_disc(k, -14, -106, 8, WNC_GREEN); rk_disc(k, -22, -100, 6, WNC_RED);
        break;
    case 7: {                                    /* PROPELLER: a knitted one, red with white, its blade turning */
        int32_t w = (icos((int32_t)(tm * 90u)) * 46) >> 14;
        rk_poly(k, DOME, 6, WNC_RED, line);
        rk_line(k, -16, -114, -16, -70, WNC_SNOW); rk_line(k, 16, -114, 16, -70, WNC_SNOW);
        rk_line(k, -50, -70, 50, -72, WNC_SNOW); rk_line(k, -48, -76, 48, -78, WNC_SNOW);
        rk_line(k, 0, -114, 0, -134, HEXC(0xd0d4dc));
        rk_line(k, -w, -136, w, -136, WNC_GREEN);
        rk_disc(k, 0, -136, 7, WNC_GOLD);
        break;
    }
    case 8: {                                    /* HALO: tinsel, level over him however he rolls, a string of lights on it */
        int32_t rx, ry;
        x = k->x; y = k->y - rk_len(k, 128) + (tsin(tm, 30, 0) >> 13);
        rx = rk_len(k, 62); ry = imax(2, rk_len(k, 20));
        garc(x, y, rx, ry, 0, 65536, WNC_GOLD, k->z >= 420);
        for (i = 0; i < 6; i++) {
            int32_t an = i * 10922 + 3000, bx = x + ((rx * icos(an)) >> 14), by = y + ((ry * isin(an)) >> 14);
            col_t c = wn_fairy(i + (int32_t)(tm / 500u));
            if (k->z >= 420) grect(bx - 1, by - 1, 2, 3, c); else gp(bx, by, c);
        }
        break;
    }
    case 9:                                      /* WIZARD HAT: a little of the Hat himself, as he is now: Santa's */
        rk_poly(k, WIZ, 7, WNC_RED, line ? line : HEXC(0xffb0b8));
        rk_poly(k, FUR, 4, WNC_SNOW, 0);
        rk_disc(k, 42, -176, 14, WNC_SNOW);
        break;
    case 10:                                     /* CROWN: an ermine band, holly's jewels, snow on its points */
        rk_poly(k, KING, 7, HEXC(0xf2c230), HEXC(0xfff0a0));
        rk_poly(k, ERM, 4, WNC_SNOW, 0);
        for (i = -1; i <= 1; i++) rk_disc(k, i * 32, -66, 4, WNC_COAL);
        rk_disc(k, 2, -96, 9, WNC_RED); rk_disc(k, -30, -90, 7, WNC_GREEN); rk_disc(k, 32, -92, 7, WNC_GREEN);
        rk_disc(k, 54, -126, 8, WNC_SNOW); rk_disc(k, 2, -134, 9, WNC_SNOW); rk_disc(k, -52, -122, 8, WNC_SNOW);
        break;
    }
}

/* ---------------------------------------------------------------- the faces; 0: not one of the winter's (drawn as ever) */
static int wn_face(const rk_t *k, int kind, col_t ink, col_t line)
{
    static const int16_t TACHE[24] = {0, 20, -30, 12, -56, 16, -74, 28, -86, 46, -70, 46, -60, 56, -48, 48, -36, 57, -24, 49,
                                      -12, 55, 0, 46};
    static const int16_t GOG[14] = {-76, -36, 76, -36, 72, 10, 12, 12, 0, 2, -12, 12, -72, 10};
    static const int16_t GOGM[8] = {-72, -30, 72, -30, 72, -20, -72, -20};
    static const int16_t SUN[24] = {-62, -18, -58, -30, -48, -38, -34, -40, -20, -38, -10, -30, -6, -18, -8, -4, -18, 8, -34, 12,
                                    -50, 8, -60, -4};
    static const int16_t SUN_MID[12] = {-7, -14, -8, -4, -11, 0, -57, 0, -60, -4, -61, -14}, SUN_LOW[10] = {-11, 0, -18, 8, -34, 12, -50, 8, -57, 0};
    static const int16_t PEAK[6] = {-52, 0, -36, -12, -22, 0};
    uint32_t a0 = ga;
    int32_t x, y, e, j;
    int16_t p[26];
    switch (kind) {
    case 1:                                      /* BLUSH: cheeks red from the cold, a speck of frost */
        ga = a0 * 190u >> 8; rk_disc(k, -60, 20, 13, WNC_RED); rk_disc(k, 60, 20, 13, WNC_RED); ga = a0;
        rk_disc(k, -64, 16, 3, WNC_SNOW); rk_disc(k, 56, 16, 3, WNC_SNOW);
        return 1;
    case 2:                                      /* BROWS: frost on them */
        rk_line(k, -62, -46, -14, -32, ink); rk_line(k, 62, -46, 14, -32, ink);
        rk_line(k, -62, -53, -14, -39, WNC_SNOW); rk_line(k, 62, -53, 14, -39, WNC_SNOW);
        return 1;
    case 3:                                      /* GLASSES: steamed up, a stripe wiped clear */
        for (e = -1; e <= 1; e += 2) {
            rk_pt(k, e * 34, -10, &x, &y);
            ga = a0 * 110u >> 8; gdisc(x, y, rk_len(k, 28), WNC_SNOW); ga = a0;
            garc(x, y, rk_len(k, 30), rk_len(k, 30), 0, 65536, HEXC(0xffd040), k->z >= 420);
        }
        rk_line(k, -6, -12, 6, -12, HEXC(0xffd040));
        rk_line(k, -50, -22, -30, -30, WNC_SNOW);
        return 1;
    case 4:                                      /* MOUSTACHE: Santa's, white and bushy */
        for (e = -1; e <= 1; e += 2) {
            for (j = 0; j < 12; j++) { p[2 * j] = (int16_t)(TACHE[2 * j] * e); p[2 * j + 1] = (int16_t)(TACHE[2 * j + 1] + 7); }
            rk_poly(k, p, 12, WNC_FROST, 0);    /* (its shade under it, so it reads on a pale stone too) */
            for (j = 0; j < 12; j++) p[2 * j + 1] = TACHE[2 * j + 1];
            rk_poly(k, p, 12, WNC_SNOW, 0);
            rk_disc(k, e * -16, 24, 11, WNC_SNOW); rk_disc(k, e * -40, 22, 12, WNC_SNOW); rk_disc(k, e * -64, 30, 11, WNC_SNOW);
            rk_line(k, e * -34, 16, e * -42, 32, WNC_ICE); rk_line(k, e * -58, 24, e * -70, 38, WNC_ICE);
            rk_line(k, e * -24, 36, e * -30, 48, WNC_FROST); rk_line(k, e * -50, 38, e * -58, 50, WNC_FROST);
        }
        return 1;
    case 5:                                      /* MONOCLE: a frost flake on the glass, a chain of gold and red */
        rk_pt(k, 34, -10, &x, &y);
        ga = a0 * 170u >> 8; wn_flake(x, y, 22 * k->z / 2560, WNC_ICE); ga = a0;
        garc(x, y, rk_len(k, 32), rk_len(k, 32), 0, 65536, HEXC(0xffd040), k->z >= 420);
        rk_line(k, 56, 14, 74, 62, HEXC(0xffd040)); rk_disc(k, 62, 30, 4, WNC_RED); rk_disc(k, 70, 50, 4, WNC_RED);
        return 1;
    case 6:                                      /* EYEPATCH: a snowflake on it */
        rk_line(k, -92, -34, 70, -58, line ? line : HEXC(0x14141c)); rk_disc(k, -34, -10, 30, line ? HEXC(0x243840) : HEXC(0x14141c));
        if (line) { rk_pt(k, -34, -10, &x, &y); garc(x, y, rk_len(k, 30), rk_len(k, 30), 0, 65536, line, 0); }
        wn_rk_flake(k, -34, -10, 20, WNC_SNOW);
        return 1;
    case 7:                                      /* SHADES: ski goggles, one dark lens with the snow's light in it, a red strap */
        rk_line(k, -74, -16, -94, -22, WNC_RED); rk_line(k, 74, -16, 94, -22, WNC_RED);
        rk_poly(k, GOG, 7, HEXC(0x101830), line ? line : WNC_SNOW);
        rk_poly(k, GOGM, 4, HEXC(0x3a5aa0), 0);
        rk_line(k, -54, -24, -40, -8, WNC_ICE); rk_line(k, 18, -24, 32, -8, WNC_ICE);
        return 1;
    case 8:                                      /* SUNGLASSES: a sunset over snow and a peak in each, the frame frosted */
        for (e = 0; e < 2; e++) {
            int32_t dx = e * 68;
            for (j = 0; j < 12; j++) { p[2 * j] = (int16_t)(SUN[2 * j] + dx); p[2 * j + 1] = SUN[2 * j + 1]; }
            rk_poly(k, p, 12, HEXC(0x1c2a6a), 0);
            for (j = 0; j < 6; j++) { p[2 * j] = (int16_t)(SUN_MID[2 * j] + dx); p[2 * j + 1] = SUN_MID[2 * j + 1]; }
            rk_poly(k, p, 6, WNC_PINK, 0);
            for (j = 0; j < 3; j++) { p[2 * j] = (int16_t)(PEAK[2 * j] + dx); p[2 * j + 1] = PEAK[2 * j + 1]; }
            rk_poly(k, p, 3, WNC_SHADE, 0);
            for (j = 0; j < 5; j++) { p[2 * j] = (int16_t)(SUN_LOW[2 * j] + dx); p[2 * j + 1] = SUN_LOW[2 * j + 1]; }
            rk_poly(k, p, 5, WNC_SNOW, 0);
            for (j = 0; j < 12; j++) { p[2 * j] = (int16_t)(SUN[2 * j] + dx); p[2 * j + 1] = SUN[2 * j + 1]; }
            p[24] = p[0]; p[25] = p[1];
            rk_path(k, p, 13, WNC_RED);
            rk_line(k, -50 + dx, -30, -40 + dx, -34, HEXC(0xffffff));
        }
        rk_line(k, -6, -24, 6, -24, WNC_RED);
        rk_line(k, -62, -20, -84, -26, WNC_RED); rk_line(k, 62, -20, 84, -26, WNC_RED);
        return 1;
    }
    return 0;
}

#else
/* ---------------------------------------------------------------- the sparks: one drawn, at (x, y), q how far through its
 * time (0..256), age its ms, a0 the alpha it was drawn under; 0: not one of the winter's */
static int wn_pfx(int kind, int32_t x, int32_t y, int32_t q, uint32_t seed, col_t col, int32_t age, uint32_t a0)
{
    int32_t j, r;
    switch (kind) {
    case PX_DOT: wn_flake(x, y, q < 128 ? 1 : 0, col); if (q < 128) gp(x, y, WNC_SNOW); return 1;
    case PX_RING:                                /* a ring of frost: eight glints going out, turning */
        r = 4 + q * 18 / 256;
        ga = (a0 * (uint32_t)(256 - q)) >> 9; gcirc(x, y, r, col);
        ga = (a0 * (uint32_t)(256 - q)) >> 8;
        for (j = 0; j < 8; j++) {
            int32_t an = j * 8192 + q * 40, px = x + ((r * icos(an)) >> 14), py = y + ((r * isin(an)) >> 14);
            if (j & 1) wn_flake(px, py, 1, col); else gp(px, py, WNC_SNOW);
        }
        return 1;
    case PX_NOTE: gtext(x - 2, y - 5, "\xE2\x99\xAA", WNC_SNOW, 1 + (seed & 1)); gtext(x - 3, y - 4, "\xE2\x99\xAA", col, 1 + (seed & 1)); return 1;
    case PX_STAR:
        if (seed & 1) { wn_flake(x, y, 2, WNC_SNOW); gp(x, y, col); }
        else { wn_star(x, y, 3, col); gp(x, y, WNC_GOLD); }
        return 1;
    case PX_BUB: {                               /* a bauble floating up: its glass, a shine, its cap and loop */
        int32_t bx = x + (tsin((uint32_t)age, 60, (int32_t)seed * 256) >> 12);
        r = 2 + (int32_t)(seed & 1u) + q / 128;
        gcirc(bx, y, r, col); gp(bx - 1, y - 1, WNC_SNOW);
        grect(bx - 1, y - r - 1, 3, 1, WNC_GOLD); gp(bx, y - r - 2, WNC_GOLD);
        return 1;
    }
    case PX_HEART: gtext(x - 2, y - 4, "\xE2\x99\xA5", WNC_SNOW, 1 + (seed & 1)); gtext(x - 3, y - 3, "\xE2\x99\xA5", col, 1 + (seed & 1)); return 1;
    case PX_ZAP: {                               /* a crack of ice, a flake where it ends */
        int32_t px = x, py = y, dx = (seed & 1) ? 5 : -5;
        for (j = 0; j < 4; j++) { int32_t nx = px + dx + (int32_t)(ihash(seed + (uint32_t)j) % 5u) - 2, ny = py - 6; gline2(px, py, nx, ny, j & 1 ? WNC_ICE : col); px = nx; py = ny; dx = -dx; }
        wn_flake(px, py, 2, WNC_SNOW);
        return 1;
    }
    case PX_FLAME:                               /* a flame, cooling into a snowflake */
        if (q < 110) { gdisc(x, y, 2, q < 70 ? HEXC(0xffe060) : HEXC(0xff8a20)); if (q < 60) gp(x, y - 1, WNC_SNOW); }
        else wn_flake(x, y, q < 190 ? 1 : 0, q < 170 ? WNC_ICE : WNC_SNOW);
        return 1;
    case PX_DUST: ga = (a0 * (uint32_t)((256 - q) * 230 / 256)) >> 8; gdisc(x, y, 1 + q / 90, WNC_SNOW); return 1;
    case PX_BOW:                                 /* the rainbow in the fairy lights' colours, a glint going down it */
        ga = (a0 * (uint32_t)(256 - q)) >> 8;
        for (j = 0; j < 6; j++) grect(x - 2, y - 6 + j * 2, 4, 2, j < 5 ? wn_fairy(j) : WNC_SNOW);
        gp(x + 2, y - 6 + (int32_t)((uint32_t)(age / 60 + (int32_t)seed) % 12u), WNC_SNOW);
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- the jumps: over Rock at (x, y), zoom z, in the air */
static void wn_jump(int32_t x, int32_t y, int32_t z, int style, int32_t t, int32_t spin, int32_t grow, const int32_t *hx, const int32_t *hy, int hn)
{
    uint32_t a0 = ga;
    int32_t i, r = 14 * z / 256;
    switch (style) {
    case 0:                                      /* HOP: a kick of snow off the ground */
        if (t >= 240) break;
        ga = a0 * (uint32_t)(240 - t) / 240u;
        for (i = 0; i < 4; i++) wn_flake(x + (i * 2 - 3) * (3 + t / 24) * z / 256, y + (8 - t / 30) * z / 256 + (i & 1), i & 1, WNC_SNOW);
        break;
    case 1: case 2:                              /* FLIP, BACKFLIP: flakes along the turn's arc, fading behind it */
        for (i = 1; i <= 3; i++) {
            int32_t an = spin - (style == 1 ? 1 : -1) * i * 5200 - 16384;
            ga = a0 * (uint32_t)(220 - i * 55) >> 8;
            wn_flake(x + ((r * icos(an)) >> 14), y + ((r * isin(an)) >> 14), i == 1, WNC_ICE);
        }
        break;
    case 3:                                      /* TWIRL: a snow whirl round him */
        for (i = 0; i < 6; i++) {
            int32_t an = spin / 2 + i * 10922;
            ga = a0 * (uint32_t)(isin(an) > 0 ? 230 : 110) >> 8;
            wn_flake(x + ((r * icos(an)) >> 14), y + 5 * z / 256 + ((4 * z / 256 * isin(an)) >> 14), i & 1, WNC_SNOW);
        }
        break;
    case 4:                                      /* BIG AIR: glints either side at the top */
        if (grow < 50) break;
        ga = a0 * (uint32_t)grow / 110u;
        wn_star(x - r - 4, y - r / 2, 2, WNC_GOLD); wn_star(x + r + 4, y - r / 2, 2, WNC_GOLD);
        break;
    case 5:                                      /* GHOST: frost where each of him was */
        for (i = 0; i < hn && i < 3; i++) { ga = a0 * (uint32_t)(150 - i * 40) >> 8; wn_flake(hx[i], hy[i] - 9 * z / 256, 1, WNC_ICE); }
        break;
    }
    ga = a0;
}

/* ---------------------------------------------------------------- a ticket as a gift tag: n its number on the strip
 * (red and green by turns); the tag's end cut at the left with a hole for its string, a gold edge, a white ribbon round
 * it, the machine's mark as its seal */
static void wn_tix(int32_t x, int32_t y, int32_t w, int32_t h, col_t mark, int32_t n)
{
    col_t paper = n & 1 ? WNC_PINE : WNC_RED;
    int32_t c = imin(3, h / 3), r;
    for (r = 0; r < h; r++) {
        int32_t in = imax(0, imax(c - r, c - (h - 1 - r)));
        ghl(x + in, x + w, y + r, r == 0 || r == h - 1 ? WNC_GOLD : paper);
    }
    if (w >= 20) {
        grect(x + w * 5 / 8, y + 1, 2, h - 2, WNC_SNOW);
        gdisc(x + w * 5 / 8 + 1, y + h / 2, imax(1, h / 4) + 1, WNC_SNOW); gdisc(x + w * 5 / 8 + 1, y + h / 2, imax(1, h / 4), mark);
        gp(x + c + 1, y + h / 2, WNC_GOLD); gp(x + c + 2, y + h / 2, WNC_GOLD);
    } else {
        grect(x + w / 2, y + 1, 1, h - 2, WNC_SNOW);
        if (h >= 5) { grect(x + w / 2 - 2, y + h / 2 - 2, 4, 4, WNC_SNOW); grect(x + w / 2 - 1, y + h / 2 - 1, 2, 2, mark); }
    }
}
#endif
