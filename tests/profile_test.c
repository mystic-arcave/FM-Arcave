/* SPDX-License-Identifier: GPL-3.0-only */
/* The Mystic Arcave profile's format (firmware/src/mystic_profile.h, docs/PROFILE.md) on a place in RAM that behaves
 * as flash does (erased to 0xFF, a write only clears bits), with the power cut at every byte of a write:
 *   cc -O1 -Wall -Ifirmware/src -o build/profile_test tests/profile_test.c && build/profile_test
 * What it shows: records written beside their old copy and the newest valid one live; a write cut off anywhere leaves
 * the old copy live and whole; a damaged copy falls back to the one before (the banner only when it may have been
 * newer); a record of a newer format stops every write, a third kind of record leaves no room and is never erased;
 * sections, fields, items, currencies and worn kinds this firmware does not know kept byte for byte; the songs' two
 * halves; the rescue. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint8_t place[3 * 0x1000];
static long cut_at = -1;                        /* the power goes after this many more bytes are written (-1: never) */
static int cut_erase;                           /* the power goes during the next erase: half the sector left as it was */
static int writes, erases;
static const uint8_t *prof_at(uint32_t off) { return off < sizeof place ? place + off : 0; }
static int prof_erase(uint32_t off)
{
    erases++;
    if (cut_erase) { cut_erase = 0; memset(place + off + 0x10, 0xFF, 0x1000 - 0x10); return -1; }   /* (all but the head's first bytes: its magic still there) */
    memset(place + off, 0xFF, 0x1000);
    return 0;
}
static int prof_write(uint32_t off, const void *p, uint32_t n)
{
    uint32_t i;
    writes++;
    for (i = 0; i < n; i++) {
        if (cut_at == 0) return -1;
        if (cut_at > 0) cut_at--;
        place[off + i] &= ((const uint8_t *)p)[i];
    }
    return 0;
}
#define MP_WRITER 1u
#define MP_WRITER_VER 30u
#include "mystic_profile.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void wipe(void) { memset(place, 0xFF, sizeof place); }
static int same_live(int kind, const uint8_t *body, uint32_t n)
{
    int i;
    mp_scan();
    i = kind == MPK_PROFILE ? mp.prof : mp.songs;
    return i >= 0 && mp_blen(i) == n && !memcmp(mp_body(i), body, n);
}
/* a body as a newer firmware (GLOW THREAD, 2) might write it: what this one knows, and much it does not */
static uint32_t newer_body(uint8_t *b)
{
    static const uint8_t id[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    uint8_t who[MP_WHO_N + 6], x[40];
    uint32_t n = 0, i;
    memset(who, 0, sizeof who);
    for (i = 0; i < 8; i++) who[i] = id[i];
    memcpy(who + 8, "PEBBLE", 6); who[24] = 1; who[25] = 2;
    for (i = 0; i < 6; i++) who[MP_WHO_N + i] = (uint8_t)(0xA0 + i);   /* fields added after format 1's 28 */
    mp_set(b, &n, MP_BODY_MAX, MPT_WHO, who, sizeof who);
    for (i = 0; i < 10; i++) x[i] = (uint8_t)(0x30 + i);
    mp_set(b, &n, MP_BODY_MAX, 0x20, x, 10);                           /* a shared section this firmware does not know */
    x[0] = 2; x[1] = 0; for (i = 2; i < 12; i++) x[i] = (uint8_t)(0x40 + i);
    mp_set(b, &n, MP_BODY_MAX, 0x60, x, 12);                           /* GLOW THREAD's own */
    x[0] = 3; x[1] = 0; for (i = 2; i < 8; i++) x[i] = (uint8_t)(0x50 + i);
    mp_set(b, &n, MP_BODY_MAX, 0x60, x, 8);                            /* THE LONG ROLL's own, the same tag */
    mp_purse_set(b, &n, MP_BODY_MAX, MPC_TICKETS, 120, 400);
    mp_purse_set(b, &n, MP_BODY_MAX, 9, 77, 99);                        /* a currency it does not know */
    {   uint8_t bits[4] = {0x0F, 0x80, 0x01, 0x02};                     /* hats: kinds it does not know (16 and up) */
        mp_own_set(b, &n, MP_BODY_MAX, MPSH_HAT, bits, 4);
        bits[0] = 0x55; mp_own_set(b, &n, MP_BODY_MAX, 12, bits, 1); }  /* a shelf it does not know */
    mp_worn_set(b, &n, MP_BODY_MAX, MPSH_HAT, 25);                     /* a hat it does not know, worn */
    mp_worn_set(b, &n, MP_BODY_MAX, 9, 3);                             /* a shelf of Rock's it does not know */
    return n;
}

int main(void)
{
    uint8_t a[MP_BODY_MAX], b[MP_BODY_MAX], c[MP_BODY_MAX];
    uint32_t na, nb, i, k;
    static const uint8_t id[8] = {9, 8, 7, 6, 5, 4, 3, 2};

    /* 1. the rule: beside the old copy; the newest valid one live; the free sector moves */
    wipe(); mp_scan();
    CHECK(mp.prof < 0 && mp.songs < 0 && !mp.locked, "an erased place holds nothing");
    na = mp_new(a, MP_BODY_MAX, id);
    mp_purse_set(a, &na, MP_BODY_MAX, MPC_TICKETS, 5, 5);
    CHECK(mp_put(MPK_PROFILE, a, na) == 0 && mp.prof == 0 && mp.s[0].gen == 1, "the first profile in sector 0, generation 1");
    mp_purse_set(a, &na, MP_BODY_MAX, MPC_TICKETS, 6, 6);
    CHECK(mp_put(MPK_PROFILE, a, na) == 0 && mp.prof == 1 && mp.s[1].gen == 2, "the next beside it, generation 2");
    nb = 0; { uint8_t g[40]; memset(g, 0x11, sizeof g); int32_t r = mp_song_set(0, 0, 0, g, sizeof g, b); nb = (uint32_t)r; }
    CHECK(mp_put(MPK_SONGS, b, nb) == 0 && mp.songs == 2 && mp.prof == 1, "the songs into the empty sector, the profile still live");
    mp_purse_set(a, &na, MP_BODY_MAX, MPC_TICKETS, 7, 7);
    CHECK(mp_put(MPK_PROFILE, a, na) == 0 && mp.prof == 0 && mp.songs == 2, "the profile into its own old copy's sector (the only one not live)");
    CHECK(mp_choose() == 1, "the free sector is now the profile's previous copy");
    CHECK(same_live(MPK_PROFILE, a, na), "the live profile reads back");

    /* 2. a write cut off by the power at every byte, and an erase cut off: the old copy stays live and whole */
    memcpy(c, a, na);
    for (k = 0; k < MP_HEAD + na + 4; k++) {
        uint8_t keep[sizeof place];
        memcpy(keep, place, sizeof place);
        mp_purse_set(a, &na, MP_BODY_MAX, MPC_TICKETS, 1000 + k, 1000 + k);
        cut_at = (long)k;
        int r = mp_put(MPK_PROFILE, a, na);
        cut_at = -1;
        if (r == 0) { CHECK(k >= MP_HEAD + na, "a write cut at byte %u read as done", k); memcpy(place, keep, sizeof place); continue; }
        CHECK(same_live(MPK_PROFILE, c, na), "cut at byte %u: the old profile is not the live one", k);
        CHECK(!mp.lost_prof, "cut at byte %u: the banner would show though nothing was lost", k);
        CHECK(mp.songs == 2, "cut at byte %u: the songs lost", k);
        memcpy(place, keep, sizeof place);
    }
    memcpy(a, c, na);
    cut_erase = 1;
    CHECK(mp_put(MPK_PROFILE, a, na) == -1, "an erase cut off is a failed write");
    CHECK(same_live(MPK_PROFILE, c, na) && mp.songs == 2, "an erase cut off: the live profile and songs as they were");
    CHECK(mp.s[1].st == MPS_DAMAGED && !mp.lost_prof, "the half-erased old copy reads damaged, and quietly (an older generation)");
    CHECK(mp_choose() == 1, "the damaged sector is the one written next");
    CHECK(mp_put(MPK_PROFILE, a, na) == 0 && mp.prof == 1, "and the next write goes there");

    /* 3. a damaged copy: the one before is used; the banner only when the damaged one may have been newer */
    wipe(); na = mp_new(a, MP_BODY_MAX, id);
    mp_purse_set(a, &na, MP_BODY_MAX, MPC_TICKETS, 1, 1); mp_put(MPK_PROFILE, a, na); memcpy(c, a, na);
    mp_purse_set(a, &na, MP_BODY_MAX, MPC_TICKETS, 2, 2); mp_put(MPK_PROFILE, a, na);
    place[0x1000 + MP_HEAD + 3] ^= 0x10;          /* a bit of the newer copy's body gone wrong */
    mp_scan();
    CHECK(mp.prof == 0 && same_live(MPK_PROFILE, c, na), "the damaged newer copy: the one before it is live");
    CHECK(mp.lost_prof, "and the banner is due (the damaged one was newer)");
    CHECK(mp.s[1].st == MPS_DAMAGED, "the damaged sector is kept as it is (for a backup to read)");

    /* 4. a record of a newer format: nothing written anywhere in the place, its bytes untouched */
    wipe(); na = mp_new(a, MP_BODY_MAX, id); mp_put(MPK_PROFILE, a, na);
    place[0x2000] = 'M'; place[0x2001] = 'A'; place[0x2002] = 'P'; place[0x2003] = 'R';
    place[0x2004] = 2; place[0x2005] = 7; place[0x2006] = 0; place[0x2007] = 32;   /* format 2, a kind of its own, a longer head */
    for (i = 8; i < 300; i++) place[0x2000 + i] = (uint8_t)i;
    {   uint8_t keep[sizeof place]; memcpy(keep, place, sizeof place);
        mp_scan();
        CHECK(mp.locked && mp.s[2].st == MPS_NEWER, "a newer format is seen as one");
        CHECK(mp_put(MPK_PROFILE, a, na) == -1 && mp_put(MPK_SONGS, a, 0) == -1, "nothing is written while it is there");
        CHECK(!memcmp(keep, place, sizeof place), "and nothing in the place changed"); }

    /* 5. a third kind of record (a later format grew the place) is live: no room, nothing erased */
    wipe(); na = mp_new(a, MP_BODY_MAX, id); mp_put(MPK_PROFILE, a, na); mp_put(MPK_SONGS, b, nb);
    {   uint8_t h[MP_HEAD] = {0}, body[16]; uint32_t cc;
        memset(body, 0x77, sizeof body);
        mp_w32(h, MP_MAGIC); h[4] = 1; h[5] = 9; h[7] = MP_HEAD; mp_w16(h + 8, sizeof body); mp_w16(h + 10, 2); mp_w32(h + 16, 50);
        cc = ~mp_crc(mp_crc(~0u, h + 4, 16), body, sizeof body); mp_w32(h + 20, cc);
        k = (uint32_t)mp_choose();
        memset(place + k * 0x1000, 0xFF, 0x1000);
        memcpy(place + k * 0x1000, h, MP_HEAD); memcpy(place + k * 0x1000 + MP_HEAD, body, sizeof body);
        uint8_t keep[sizeof place]; memcpy(keep, place, sizeof place);
        mp_scan();
        CHECK(mp_is_live(k), "a valid record of an unknown kind is live");
        CHECK(mp_choose() < 0, "three live records: no sector to write");
        CHECK(mp_put(MPK_PROFILE, a, na) == -1 && !memcmp(keep, place, sizeof place), "so nothing is written, nothing erased"); }

    /* 6. a newer firmware's profile read and rewritten here: what this firmware does not know is kept, byte for byte */
    nb = newer_body(b); memcpy(c, b, nb);
    CHECK(mp_body_ok(b, nb) && mp_body_mine(b, nb), "the newer firmware's body is whole, and nothing in it must be understood");
    {   uint8_t who[MP_WHO_N], bits[2], keys[MP_KEYS_N]; uint32_t l = 0, p, w;
        const uint8_t *s = mp_sec(b, nb, MPT_WHO, 0, &l);
        memcpy(who, s, MP_WHO_N); memcpy(who + 8, "MOSS\0\0", 6);       /* renamed */
        CHECK(mp_set(b, &nb, MP_BODY_MAX, MPT_WHO, who, MP_WHO_N) == 0, "WHO set");
        mp_purse(b, nb, MPC_TICKETS, &p, &w);
        CHECK(p == 120 && w == 400, "the tickets read");
        mp_purse_set(b, &nb, MP_BODY_MAX, MPC_TICKETS, p - 20, w);       /* a hat bought */
        mp_purse_set(b, &nb, MP_BODY_MAX, MPC_CRYSTALS, 4, 4);           /* a currency of its own added */
        bits[0] = 0x40; bits[1] = 0;                                     /* hat kind 6 */
        mp_own_set(b, &nb, MP_BODY_MAX, MPSH_HAT, bits, 2);
        mp_own_set(b, &nb, MP_BODY_MAX, MPSH_FACE, bits, 2);             /* a shelf not there before */
        memset(keys, 2, sizeof keys);
        mp_set(b, &nb, MP_BODY_MAX, MPT_KEYS, keys, MP_KEYS_N);
        mp_worn_set(b, &nb, MP_BODY_MAX, MPSH_BODY, 3);
        CHECK(mp_put(MPK_PROFILE, b, nb) != -2, "rewritten");
        /* now, what the newer firmware wrote and this one does not know: */
        s = mp_sec(b, nb, MPT_WHO, 0, &l);
        CHECK(l == MP_WHO_N + 6 && !memcmp(s + MP_WHO_N, c + 4 + MP_WHO_N, 6), "WHO's later fields kept");
        CHECK(!memcmp(s + 8, "MOSS", 4), "the new name");
        { uint32_t l2 = 0; const uint8_t *x = mp_sec(b, nb, 0x20, 0, &l2), *y = mp_sec(c, sizeof c, 0x20, 0, 0);
          CHECK(x && l2 == 10 && !memcmp(x, y, 10), "a shared section it does not know: kept"); }
        { uint32_t l2 = 0; const uint8_t *x = mp_sec(b, nb, 0x60, 2, &l2);
          CHECK(x && l2 == 12 && x[2] == 0x42 && x[11] == 0x4B, "GLOW THREAD's own section: kept");
          x = mp_sec(b, nb, 0x60, 3, &l2);
          CHECK(x && l2 == 8 && x[2] == 0x52, "THE LONG ROLL's own section, the same tag: kept"); }
        mp_purse(b, nb, 9, &p, &w); CHECK(p == 77 && w == 99, "a currency it does not know: kept");
        mp_purse(b, nb, MPC_TICKETS, &p, &w); CHECK(p == 100 && w == 400, "the tickets spent");
        { uint8_t h[4]; mp_owned(b, nb, MPSH_HAT, h, 4);
          CHECK(h[0] == 0x4F && h[1] == 0x80 && h[2] == 0x01 && h[3] == 0x02, "the hats: the bought one added, the unknown ones kept (%02x %02x %02x %02x)", h[0], h[1], h[2], h[3]);
          mp_owned(b, nb, 12, h, 1); CHECK(h[0] == 0x55, "a shelf it does not know: kept"); }
        CHECK(mp_worn(b, nb, MPSH_HAT) == 25 && mp_worn(b, nb, 9) == 3 && mp_worn(b, nb, MPSH_BODY) == 3, "worn: unknown kinds and shelves kept, the new one set");
        CHECK(mp_body_ok(b, nb), "the rewritten body is whole");
    }
    {   uint8_t x[4] = {0, 0, 1, 2}; uint32_t n2 = nb; memcpy(a, b, nb);
        mp_set(a, &n2, MP_BODY_MAX, 0x85, x, 4);
        CHECK(!mp_body_mine(a, n2), "a shared 'must understand' section: not this firmware's to write");
        n2 = nb; memcpy(a, b, nb); x[0] = 2; x[1] = 0;
        mp_set(a, &n2, MP_BODY_MAX, 0xE1, x, 4);
        CHECK(!mp_body_mine(a, n2), "another firmware's own 'must understand' section: not this one's to write");
        n2 = nb; memcpy(a, b, nb); x[0] = 1;
        mp_set(a, &n2, MP_BODY_MAX, 0xE1, x, 4);
        CHECK(mp_body_mine(a, n2), "its own 'must understand' section: its to write"); }

    /* 7. the songs: two halves, one replaced, the other kept as it was */
    {   uint8_t g1[MP_SONG_MAX], g2[300], out[MP_BODY_MAX], out2[MP_BODY_MAX]; uint32_t l = 0;
        int32_t n1, n2;
        memset(g1, 0x31, sizeof g1); memset(g2, 0x32, sizeof g2);
        n1 = mp_song_set(0, 0, 1, g2, sizeof g2, out);
        n2 = mp_song_set(out, (uint32_t)n1, 0, g1, sizeof g1, out2);
        CHECK(n2 == (int32_t)(8 + sizeof g1 + sizeof g2) && out2[0] == 0 && out2[4 + sizeof g1] == 1, "song 1 put before song 2");
        CHECK(mp_song(out2, (uint32_t)n2, 1, &l) && l == sizeof g2 && !memcmp(mp_song(out2, (uint32_t)n2, 1, 0), g2, l), "song 2 kept byte for byte");
        CHECK((uint32_t)n2 <= MP_BODY_MAX, "two full-size songs fit the record");
        CHECK(mp_song_set(out2, (uint32_t)n2, 0, g1, MP_SONG_MAX + 1, out) == -1, "a song over its half is refused");
        n1 = mp_song_set(out2, (uint32_t)n2, 0, 0, 0, out);
        CHECK(n1 == (int32_t)(4 + sizeof g2) && !mp_song(out, (uint32_t)n1, 0, 0), "song 1 emptied, song 2 still there");
        { uint8_t s[60] = {24, 1}; s[24] = 12; s[28] = 6; s[30] = 4;     /* a song of one part, six events */
          CHECK(mp_song_ok(s, 24 + 12 + 24), "a whole song reads as whole");
          CHECK(!mp_song_ok(s, 24 + 12 + 23), "a song cut short does not"); } }

    /* 8. the rescue: every sector erased, the set written as it came */
    {   uint8_t set[3 * MP_END];
        wipe(); na = mp_new(a, MP_BODY_MAX, id); mp_put(MPK_PROFILE, a, na); mp_put(MPK_SONGS, b, 0);
        for (i = 0; i < 3; i++) memcpy(set + i * MP_END, place + i * 0x1000, MP_END);
        memset(place, 0x5A, sizeof place);         /* everything gone wrong */
        CHECK(mp_rescue(set) == 0 && same_live(MPK_PROFILE, a, na), "the rescue puts the set back, and its profile is live"); }

    printf("profile format: %s (%d failed)\n", fails ? "FAILED" : "all passed", fails);
    return fails != 0;
}
