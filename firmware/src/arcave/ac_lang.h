/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's languages (docs/LANGUAGES.md): English in the firmware (TX_EN), every other language a pack.
 *
 * A pack (tools/gen_lang.py makes them from firmware/lang/<tag>.po): "FMLP", the CRC-32 of the rest, its length, its
 * format (1), the language's number, how many numbered texts, how many keyed ones, the header's length (64), its tag,
 * its own name, the firmware it was made for (FM-ARCAVE: 1); then a 16-bit place per numbered text (0xFFFF: none, the English), the keyed texts' keys (FNV-1a of
 * the English, rising) and their places, and the strings. Read in place, a text at a time: nothing is unpacked.
 *
 * Where the packs are: on the FM-1, one in the language place (24 KiB of flash, the save blobs 0-5: the platform's
 * lang_at / lang_erase / lang_write), sent by a page over the link (ac_remote.h, protocol 4: lp_cmd, lp_chunk, lp_info
 * below). In the browser and on the host all six are built in as well (firmware/gen/arcave_lang.h); the host's tests
 * can leave those out (AC_TEST_FM1LANG) to be an FM-1.
 *
 * The save keeps lang_want, the language's lasting number (0 English, 1 Deutsch, 2 Dansk, 3 Français, 4 Español,
 * 5 Türkçe, 6 Nederlands, then on: never reused). lang is the one shown: lang_want when a pack for it is here, else 0.
 * Everything that draws or tells a machine the language uses lang. */
static uint8_t lang, lang_want;

/* the seven known by number without a pack: their own names and their word for LANGUAGE (the settings' line turns
 * through these, and the languages card shows the names, so that a player who reads none of the others finds theirs) */
#define LG_KNOWN 7u
static const char *const LG_NAME[LG_KNOWN] = {"ENGLISH", "DEUTSCH", "DANSK", "FRANÇAIS", "ESPAÑOL", "TÜRKÇE", "NEDERLANDS"};
static const char *const LG_WORD[LG_KNOWN] = {"LANGUAGE", "SPRACHE", "SPROG", "LANGUE", "IDIOMA", "DİL", "TAAL"};

/* the languages card's way to the packs: a QR code of the site's LANGUAGES page (the font has no small letters, so the
 * address itself cannot be written out) */
#define LG_QR_N 29
static const uint32_t LG_QR[LG_QR_N] = {   /* https://mystic-arcave.github.io/FM-Arcave/languages/: a row a word, bit x the module x (tools/gen_lang.py --qr) */
    0x1FCC887Fu, 0x1044BD41u, 0x175B095Du, 0x1744C85Du, 0x17576B5Du, 0x1049D541u, 0x1FD5557Fu, 0x0016D300u, 0x0DC1FCCBu, 0x127630ADu, 0x0F5967F4u, 0x0C81A10Fu, 0x1AE3B045u, 0x0038D58Eu, 0x1E576C5Bu, 0x0ACB3A8Du, 0x089A045Eu, 0x12E5FD04u, 0x19A0076Du, 0x19CE54A4u, 0x05F1B8FDu, 0x1D1A1100u, 0x0957157Fu, 0x0F113841u, 0x19F7BC5Du, 0x0750375Du, 0x1700485Du, 0x0832AB41u, 0x0AB2977Fu};

#define LP_MAGIC 0x504C4D46u                     /* "FMLP" */
#define LP_FORMAT 1u
#define LP_HDR 64u
#define LP_FIRMWARE 1u                           /* the firmware a pack must be made for (bytes 54-55): FM-ARCAVE, 1 in
                                                  * docs/PROFILE.md's list. Another firmware's texts are numbered by its own
                                                  * list, so its pack left in the place is no pack here */
#define LP_MAX (6u * 0x1000u)                    /* the FM-1's place (the platform's LANG_LEN) */
typedef struct {
    const uint8_t *p;                            /* the pack (0: none) */
    const uint8_t *ids, *keys, *koff, *str;
    uint32_t slen;                               /* the strings' bytes */
    uint16_t nid, nkey;
    uint8_t num;
} lp_t;
static lp_t lp_cur;                              /* the pack shown (p 0: English) */
static uint8_t lp_nobuiltin;                     /* 1: the built-in packs are not offered (an FM-1; tests: AC_TEST_FM1LANG) */
static uint8_t lp_card_on, lp_card_want;         /* the languages card is up (ac_langcard below); a language it lights */
static uint32_t lp_card_t;

static uint32_t lp_rd16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t lp_rd32(const uint8_t *p) { return lp_rd16(p) | lp_rd16(p + 2) << 16; }
static uint32_t mm_crc_run(uint32_t c, const uint8_t *p, uint32_t n);   /* (ac_slots.h) */
static void save_now(void);                     /* (arcave.c) */

/* a pack at p, room bytes long at most: 0 it reads (o filled), 2 damaged or cut short, 4 a format this firmware does
 * not read, 5 longer than the place, 6 another firmware's */
static int lp_open(lp_t *o, const uint8_t *p, uint32_t room)
{
    uint32_t n, hdr, nid, nkey, k, ko, so;
    o->p = 0;
    if (!p || lp_rd32(p) != LP_MAGIC) return 2;
    if (lp_rd16(p + 54) != LP_FIRMWARE) return 6;   /* (before the format: bytes 0-63's places never move) */
    if (p[12] != LP_FORMAT) return 4;
    n = lp_rd32(p + 8); hdr = lp_rd16(p + 18); nid = lp_rd16(p + 14); nkey = lp_rd16(p + 16);
    if (n > LP_MAX) return 5;
    if (n > room || hdr < LP_HDR || n < hdr) return 2;
    k = hdr + 2u * nid + ((nid & 1u) ? 2u : 0u);
    ko = k + 4u * nkey;
    so = ko + 2u * nkey + ((nkey & 1u) ? 2u : 0u);
    if (so >= n || p[n - 1u] != 0u || p[13] == 0u) return 2;
    if (~mm_crc_run(0xFFFFFFFFu, p + 8, n - 8u) != lp_rd32(p + 4)) return 2;
    o->p = p; o->ids = p + hdr; o->keys = p + k; o->koff = p + ko; o->str = p + so; o->slen = n - so;
    o->nid = (uint16_t)nid; o->nkey = (uint16_t)nkey; o->num = p[13];
    return 0;
}

/* a numbered text in the language shown: the pack's, else the English. (TR(id) everywhere) */
static __attribute__((noinline)) const char *lp_tr(uint32_t id)
{
    if (lp_cur.p && id < lp_cur.nid) {
        uint32_t off = lp_rd16(lp_cur.ids + 2u * id);
        if (off < lp_cur.slen) return (const char *)lp_cur.str + off;
    }
    return TX_EN[id];
}
#define TR(id) lp_tr((uint32_t)(id))

/* a text found by its English (and, for an instrument's own lesson, its name: salt), else the English itself */
static __attribute__((noinline)) const char *lp_key(const char *salt, const char *en)
{
    uint32_t h = 0x811C9DC5u, lo = 0, hi;
    const uint8_t *s;
    if (!lp_cur.p || !lp_cur.nkey || !en) return en;
    if (salt && *salt) {
        for (s = (const uint8_t *)salt; *s; s++) h = (h ^ *s) * 0x01000193u;
        h = (h ^ 0x1Fu) * 0x01000193u;
    }
    for (s = (const uint8_t *)en; *s; s++) h = (h ^ *s) * 0x01000193u;
    hi = lp_cur.nkey;
    while (lo < hi) {
        uint32_t m = (lo + hi) >> 1, k = lp_rd32(lp_cur.keys + 4u * m);
        if (k == h) {
            uint32_t off = lp_rd16(lp_cur.koff + 2u * m);
            return off < lp_cur.slen ? (const char *)lp_cur.str + off : en;
        }
        if (k < h) lo = m + 1u; else hi = m;
    }
    return en;
}
#define TRE(s) lp_key(0, s)
/* a lesson step's caption (tx: its seven places, mi.h mi_step_t): a loaded instrument's own text in the language
 * shown, else the pack's for its English (owner: the instrument's name, 0 for the lessons all instruments share) */
static const char *lp_step(const char *const *tx, const char *owner)
{
    if (lang && lang < LG_KNOWN && tx[lang]) return tx[lang];
    return lp_key(owner, tx[0]);
}

/* ---------------------------------------------------------------- where the packs are */
#if !defined MM_XIP && !defined AC_LANG_NONE
#include "arcave_lang.h"                         /* (firmware/gen: the six, built in. Never on the FM-1) */
#else
#define LP_NBUILTIN 0
static const uint8_t *const LP_BUILTIN[1] = {0};
#endif
static lp_t lp_place;                            /* the place's pack, when it holds one that reads */
static int lp_place_scan(void) { const uint8_t *p = lang_at(0); return p ? lp_open(&lp_place, p, LP_MAX) : 2; }
/* the pack for language n here, or 0 (the place's first: a pack sent is newer than one built in) */
static int lp_find(uint32_t n, lp_t *o)
{
    uint32_t i;
    if (lp_place.p && lp_place.num == n) { *o = lp_place; return 1; }
    for (i = 0; !lp_nobuiltin && i < LP_NBUILTIN; i++)
        if (LP_BUILTIN[i] && LP_BUILTIN[i][13] == n && lp_open(o, LP_BUILTIN[i], LP_MAX) == 0) return 1;
    return 0;
}
/* the languages this FM-1 can show, rising by number (English first); their count */
static uint32_t lp_list(uint8_t *out)
{
    uint32_t n = 1, i, j;
    lp_t t;
    out[0] = 0;
    for (i = 1; i < 255u && n < 16u; i++) {
        int have = lp_place.p && lp_place.num == i;
        for (j = 0; !have && !lp_nobuiltin && j < LP_NBUILTIN; j++) have = LP_BUILTIN[j] && LP_BUILTIN[j][13] == i;
        if (have && lp_find(i, &t)) out[n++] = (uint8_t)i;
    }
    return n;
}
/* the language shown follows the one wanted: its pack if here, else English */
static void lp_show(void)
{
    lp_t t;
    if (lang_want && lp_find(lang_want, &t)) { lp_cur = t; lang = lang_want; }
    else { lp_cur.p = 0; lang = 0; }
}
static void set_lang(int l)
{
    lang_want = (uint8_t)(l < 0 ? 0 : l > 254 ? 0 : l);
    lp_show();
#ifdef DINGHY_HOST
    printf("%6u ms  language %d%s\n", fm1_ms, lang_want, lang == lang_want ? "" : " wanted, no pack here: English shown");
#endif
}
/* d: the next (1) or the one before (-1) of those here; the place in the list it lands on (for a sound), or -1 when
 * English is all there is (the languages card opens instead) */
static int lang_step(int d)
{
    uint8_t l[16];
    uint32_t n = lp_list(l), i = 0;
    if (n < 2u) { lp_card_on = 1; lp_card_t = 0; lp_card_want = 0; return -1; }
    while (i < n && l[i] != lang) i++;
    i = i >= n ? 0u : (i + n + (uint32_t)(d > 0 ? 1 : -1)) % n;
    set_lang(l[i]);
    return (int)i;
}
/* at power-on, before the save is read: the place looked at (tests: an FM-1 without the built-in packs, and a pack in
 * its place as if sent before: AC_TEST_FM1LANG, AC_TEST_PACK=number; AC_TEST_PACKFW=n: that pack as made for firmware
 * n, as another Mystic Arcave firmware would leave it) */
static void lang_boot(void)
{
#ifdef AC_TEST_FM1LANG
    lp_nobuiltin = 1;
#endif
#if defined AC_TEST_PACK && LP_NBUILTIN
    {
        uint32_t i, k;
        for (i = 0; i < LP_NBUILTIN; i++)
            if (LP_BUILTIN[i][13] == AC_TEST_PACK) {
                for (k = 0; k < LP_MAX; k += 0x1000u) lang_erase(k);
                lang_write(0, LP_BUILTIN[i], lp_rd32(LP_BUILTIN[i] + 8));
#ifdef AC_TEST_PACKFW
                {
                    static uint8_t h[LP_HDR];
                    const uint8_t *f = lang_at(0);
                    uint32_t c, n = lp_rd32(f + 8);
                    for (k = 0; k < LP_HDR; k++) h[k] = f[k];
                    h[54] = (uint8_t)AC_TEST_PACKFW; h[55] = (uint8_t)(AC_TEST_PACKFW >> 8);
                    c = ~mm_crc_run(mm_crc_run(0xFFFFFFFFu, h + 8, LP_HDR - 8u), f + LP_HDR, n - LP_HDR);
                    h[4] = (uint8_t)c; h[5] = (uint8_t)(c >> 8); h[6] = (uint8_t)(c >> 16); h[7] = (uint8_t)(c >> 24);
                    lang_erase(0);
                    lang_write(0, h, LP_HDR);
                    lang_write(LP_HDR, LP_BUILTIN[i] + LP_HDR, 0x1000u - LP_HDR);
                }
#endif
            }
    }
#endif
    {
        int r = lp_place_scan();
#ifdef DINGHY_HOST
        if (lang_at(0) && lp_rd32(lang_at(0)) == LP_MAGIC)
            printf("%6u ms  language place: %s\n", fm1_ms, r == 0 ? "a pack" : r == 6 ? "another firmware's pack: no pack here" : "a pack that does not read: no pack here");
#else
        (void)r;
#endif
    }
}
/* after the save is read: the language it wants, if its pack is not here, lit on the languages card, once, on the title */
static void lang_boot_card(void)
{
    if (lang_want && lang != lang_want) { lp_card_on = 1; lp_card_t = 0; lp_card_want = lang_want; }
}

/* ---------------------------------------------------------------- a pack sent over the link (ac_remote.h) */
static struct { uint8_t open, ask, erase, head[LP_HDR]; uint32_t off; } lpw;
/* a command (CC 61 112-115): -1 answered later (lp_poll), else the answer now */
static int lp_cmd(uint32_t v)
{
    int r;
    if (!lang_at(0)) return 1;
    if (v == 112u || v == 115u) {                /* empty the place (112: for a pack to come) */
        lp_place.p = 0; lpw.open = v == 112u; lpw.ask = 1; lpw.erase = 0; lpw.off = 0;
        lp_show();
        return -1;
    }
    if (v == 113u) {                             /* that was all: the header, if the whole reads */
        if (!lpw.open || lpw.ask || lpw.off < LP_HDR) return 1;
        lpw.open = 0;
        {
            static uint8_t img_head[LP_HDR];     /* (checked against the flash with the header as it will be) */
            uint32_t n = lp_rd32(lpw.head + 8), i;
            const uint8_t *f = lang_at(0);
            if (lp_rd32(lpw.head) == LP_MAGIC && lp_rd16(lpw.head + 54) != LP_FIRMWARE) return 6;
            if (lpw.head[12] != LP_FORMAT && lp_rd32(lpw.head) == LP_MAGIC) return 4;
            if (n > LP_MAX) return 5;
            if (n != lpw.off || lp_rd32(lpw.head) != LP_MAGIC) return 2;
            for (i = 0; i < LP_HDR; i++) img_head[i] = lpw.head[i];
            if (~mm_crc_run(mm_crc_run(0xFFFFFFFFu, img_head + 8, LP_HDR - 8u), f + LP_HDR, n - LP_HDR) != lp_rd32(img_head + 4)) return 2;
            if (lang_write(8, img_head + 8, LP_HDR - 8u) || lang_write(0, img_head, 8)) return 2;   /* (its first word last) */
        }
        r = lp_place_scan();
        if (r) return r;
        set_lang(lp_place.num);                  /* (a pack sent is the language wanted) */
        save_now();
        return 0;
    }
    return 1;
}
/* a piece of the pack (in order): 1 kept, 3 not. Its first 64 bytes wait in RAM until all of it is in */
static int lp_chunk(const uint8_t *p, uint32_t n)
{
    uint32_t i = 0;
    if (!lpw.open || lpw.ask || !n || lpw.off + n > LP_MAX) return 3;
    while (lpw.off < LP_HDR && i < n) lpw.head[lpw.off++] = p[i++];
    if (i < n) { if (lang_write(lpw.off, p + i, n - i)) return 3; lpw.off += n - i; }
    return 1;
}
/* every pass while the place is being emptied: a sector at a time (50 ms each on the FM-1), then the answer */
static void lp_poll(void)
{
    if (!lpw.ask) return;
    if (lpw.erase < LP_MAX / 0x1000u) {
        if (lang_erase(lpw.erase * 0x1000u)) { lpw.ask = 0; lpw.open = 0; midi_send(0xBFu, 62u, 3u); return; }
        lpw.erase++;
        return;
    }
    lpw.ask = 0;
    midi_send(0xBFu, 62u, 0u);
}
/* what the place holds, for the page: its header as it is (zeros: none that reads, another firmware's included), then
 * the firmware's numbered texts (2 bytes), the language wanted, the one shown, the place's size / 1024, this format,
 * this firmware's number */
static uint8_t lp_infob[LP_HDR + 8u];
static uint32_t lp_info(void)
{
    uint32_t i;
    for (i = 0; i < sizeof lp_infob; i++) lp_infob[i] = 0;
    if (lp_place.p) for (i = 0; i < LP_HDR; i++) lp_infob[i] = lp_place.p[i];
    lp_infob[LP_HDR] = (uint8_t)T_N; lp_infob[LP_HDR + 1u] = (uint8_t)(T_N >> 8);
    lp_infob[LP_HDR + 2u] = lang_want; lp_infob[LP_HDR + 3u] = lang;
    lp_infob[LP_HDR + 4u] = (uint8_t)(LP_MAX / 1024u); lp_infob[LP_HDR + 5u] = LP_FORMAT;
    lp_infob[LP_HDR + 6u] = (uint8_t)LP_FIRMWARE;
    return sizeof lp_infob;
}
