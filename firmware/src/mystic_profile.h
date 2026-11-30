/* SPDX-License-Identifier: GPL-3.0-only */
/* The Mystic Arcave profile: one rock for every Mystic Arcave firmware (docs/PROFILE.md is the format; this file is it
 * in code, and every firmware of the family includes this same file).
 *
 * THE PLACE. Three sectors of 4 KiB at 0xDD000 on the FM-1 (PROF_AT, platform.c), which no update, no plain Dinghy
 * firmware and no FM-ARCAVE bank writes. Each sector is erased or holds one RECORD: a 24-byte head, then its body.
 * Two records live there, the profile (MPK_PROFILE) and the songs (MPK_SONGS); the third sector is always free, so a
 * record is written beside its old copy, never over it.
 *
 * THE HEAD (little-endian)
 *     0  4  "MAPR", written last of all              12  2  the writer's version (0.30 = 30)
 *     4  1  the format (1)                           14  2  reserved, 0
 *     5  1  the kind (1 the profile, 2 the songs)    16  4  the generation: one more than the highest in the place
 *     6  1  the slot (0)                             20  4  CRC-32 of bytes 4-19, any head bytes from 24 to the
 *     7  1  the head's length (24)                          head's length, and the body
 *     8  2  the body's length (at most 3,816)        24     the body
 *    10  2  the writer: the firmware's number (MPF_)
 * Bytes 0-7, the CRC's place and what it covers never change in any format. The last 256 bytes of a sector stay
 * erased (the update loader's sweep for its own records looks there).
 *
 * THE PROFILE'S BODY: sections [tag 1][reserved 1][length 2][bytes], in any order. A firmware keeps every section,
 * field (a section longer than it knows), item bit, currency and worn kind it does not know, byte for byte.
 *     0x01-0x5F  shared, once each          0x60-0x7F  a firmware's own: its first 2 bytes are that firmware's
 *     0x80-0xDF  shared, "must understand"             number; once per firmware
 *     0xE0-0xFF  a firmware's own, "must understand"
 * A firmware that meets a "must understand" section it does not know, or a record of a newer format anywhere in the
 * place, writes nothing in the place (mp.locked).
 *
 * THE SONGS' BODY: up to two entries, song 1 first: [song 0 or 1][reserved][length 2][the song, at most 1,904 bytes].
 * A song: a 24-byte head, then each part (a 12-byte head + its settings, then its events of 4 bytes + extras). See
 * docs/PROFILE.md, section 8.
 *
 * WHAT THE FIRMWARE GIVES THIS FILE (before including it):
 *     const uint8_t *prof_at(uint32_t off)     the place, readable (0: none)
 *     int prof_erase(uint32_t off)             erase the sector at off (a multiple of 4 KiB); 0: done
 *     int prof_write(uint32_t off, const void *p, uint32_t n)   write (flash: bits only cleared); 0: done
 *     MP_WRITER, MP_WRITER_VER                 its own firmware number and version
 * Nothing here draws or plays: the game decides what a player sees. */
#pragma once
#include <stdint.h>

#define MP_MAGIC 0x5250414Du                    /* "MAPR" */
#define MP_FORMAT 1u
#define MP_NSEC 3u                              /* the place: three sectors */
#define MP_SECT 0x1000u
#define MP_LEN (MP_NSEC * MP_SECT)
#define MP_HEAD 24u
#define MP_END 0xF00u                           /* a record ends by here: the last 256 bytes of a sector stay erased */
#define MP_BODY_MAX (MP_END - MP_HEAD)          /* 3,816 */
#define MP_SONG_MAX ((MP_BODY_MAX - 8u) / 2u)   /* 1,904: each song's half of the songs' record, whatever the other holds */
#define MP_NSONG 2u

/* the lasting numbers: added at the end, never reused, never renumbered */
enum { MPK_PROFILE = 1, MPK_SONGS = 2 };                                   /* kinds of record */
enum { MPT_WHO = 1, MPT_PREFS, MPT_PURSE, MPT_OWNED, MPT_WORN, MPT_KEYS, MPT_ACCOUNT };   /* sections */
enum { MPC_TICKETS = 1, MPC_CRYSTALS = 2 };                                /* currencies */
enum { MPF_FM_ARCAVE = 1, MPF_GLOW_THREAD = 2, MPF_LONG_ROLL = 3 };       /* firmwares */
enum { MPSH_BODY, MPSH_HAT, MPSH_FACE, MPSH_TRAIL, MPSH_KCOL, MPSH_KFX, MPSH_KSND, MPSH_JUMP };   /* shelves */
enum { MPM_JUKEBOX = 1, MPM_ROOM = 2, MPM_JUKEBOX_ADV = 3 };              /* where a song was made (3: the jukebox's
                                                    ADVANCED recording, reserved 2026-11-29: docs/ADVANCED.md) */
enum { MPL_EVENTS = 0, MPL_BARS = 1 };          /* a part's event layout (part head byte 11). 1: bars and patterns, the
                                                    ADVANCED recording's (reserved; a draft, not frozen: docs/ADVANCED.md,
                                                    "The format"). No firmware reads or writes it yet: kept, stepped over */
#define MPJ_SOUND_KIT 12u                       /* a jukebox part's fifth setting (its SOUND): 12 the KIT (reserved, the
                                                    ADVANCED recording's drum track); 0-11 the SOUNDs FM-ARCAVE plays */
enum { MPR_MELODY, MPR_BASS, MPR_HITS, MPR_CHORDS, MPR_OTHER };            /* a part's role */
enum { MPI_JUKEBOX = 1, MPI_ROOTS = 2, MPI_GEODE = 3, MPI_RACK = 4, MPI_SEAM = 5, MPI_LOADED = 16 };   /* instruments */
enum { MPX_NONE, MPX_ROOMHIT, MPX_LENGTH };                                /* an event's extras */
/* the sizes of the sections as format 1 knows them (a longer one carries fields added later: kept) */
#define MP_WHO_N 28u                            /* id 8, name 16, named 1, made by 2, reserved 1 */
#define MP_PREFS_N 4u                           /* language, text size, reserved 2 */
#define MP_KEYS_N 16u
#define MP_ACCOUNT_N 24u

enum { MPS_EMPTY, MPS_VALID, MPS_NEWER, MPS_DAMAGED };
typedef struct { uint8_t st, kind, slot, hlen; uint16_t blen; uint32_t gen; } mp_sec_t;
static struct {
    mp_sec_t s[MP_NSEC];
    uint8_t none;                               /* no place at all (a board without one) */
    uint8_t locked;                             /* a newer format here (or the caller's: a section it must understand): nothing is written */
    int8_t prof, songs;                         /* the live records' sectors (-1: none) */
    uint32_t gen_max;                           /* the highest generation of any valid record */
    uint8_t lost_prof, lost_songs;              /* a damaged sector may have been newer than what is live (the banner) */
    uint8_t hold;                               /* the firmware's: the profile has a "must understand" section it does not
                                                   know (mp_body_mine): the profile is not written (the songs may be) */
} mp;

static uint32_t mp_le16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t mp_le32(const uint8_t *p) { return mp_le16(p) | mp_le16(p + 2) << 16; }
static void mp_w16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void mp_w32(uint8_t *p, uint32_t v) { mp_w16(p, v); mp_w16(p + 2, v >> 16); }
static void mp_copy(uint8_t *d, const uint8_t *s, uint32_t n)   /* (either way round: d and s may overlap) */
{
    if (d < s) { while (n--) *d++ = *s++; }
    else { d += n; s += n; while (n--) *--d = *--s; }
}
static uint32_t mp_crc(uint32_t c, const uint8_t *p, uint32_t n)   /* CRC-32 (as the saves, the machines and the packs), c: ~0 to start */
{
    uint32_t k;
    while (n--) { c ^= *p++; for (k = 0; k < 8u; k++) c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1; }
    return c;
}

/* ---------------------------------------------------------------- the place: what each sector holds */
static void mp_scan(void)
{
    uint32_t i, j;
    mp.prof = mp.songs = -1; mp.gen_max = 0; mp.locked = 0; mp.lost_prof = mp.lost_songs = 0;
    mp.none = prof_at(0) == 0;
    for (i = 0; i < MP_NSEC; i++) {
        mp_sec_t *s = &mp.s[i];
        const uint8_t *p = prof_at(i * MP_SECT);
        s->st = MPS_EMPTY; s->kind = s->slot = 0; s->gen = 0; s->hlen = 0; s->blen = 0;
        if (!p || mp_le32(p) != MP_MAGIC) continue;
        s->kind = p[5]; s->slot = p[6]; s->hlen = p[7]; s->blen = (uint16_t)mp_le16(p + 8); s->gen = mp_le32(p + 16);
        if (s->hlen < MP_HEAD || s->hlen > 128u || (s->hlen & 3u)) { s->st = MPS_DAMAGED; continue; }
        if (p[4] > MP_FORMAT && p[4] < 255u) { s->st = MPS_NEWER; mp.locked = 1; continue; }
        if (p[4] < 1u || p[4] > MP_FORMAT || s->hlen + (uint32_t)s->blen > MP_END) { s->st = MPS_DAMAGED; continue; }
        {
            uint32_t c = mp_crc(~0u, p + 4, 16u);
            c = mp_crc(c, p + MP_HEAD, s->hlen - MP_HEAD);
            c = ~mp_crc(c, p + s->hlen, s->blen);
            s->st = c == mp_le32(p + 20) ? MPS_VALID : MPS_DAMAGED;
        }
        if (s->st == MPS_VALID && s->gen > mp.gen_max) mp.gen_max = s->gen;
    }
    for (i = 0; i < MP_NSEC; i++) {              /* live: the newest valid record of its kind and slot (a tie: the lower sector) */
        mp_sec_t *s = &mp.s[i];
        int live = s->st == MPS_VALID;
        for (j = 0; j < MP_NSEC && live; j++)
            if (j != i && mp.s[j].st == MPS_VALID && mp.s[j].kind == s->kind && mp.s[j].slot == s->slot &&
                (mp.s[j].gen > s->gen || (mp.s[j].gen == s->gen && j < i))) live = 0;
        if (live && s->kind == MPK_PROFILE && s->slot == 0) mp.prof = (int8_t)i;
        if (live && s->kind == MPK_SONGS && s->slot == 0) mp.songs = (int8_t)i;
    }
    for (i = 0; i < MP_NSEC; i++) {              /* a damaged sector that may have been newer than what is used: its kind, and a
                                                    generation (read, not trusted) above the live one's and at most one above
                                                    the highest valid one (a cut-off erase of an old copy stays quiet) */
        const mp_sec_t *s = &mp.s[i];
        if (s->st != MPS_DAMAGED || s->gen > mp.gen_max + 1u) continue;
        if (s->kind == MPK_PROFILE && (mp.prof < 0 || s->gen > mp.s[mp.prof].gen)) mp.lost_prof = 1;
        if (s->kind == MPK_SONGS && (mp.songs < 0 || s->gen > mp.s[mp.songs].gen)) mp.lost_songs = 1;
    }
}
/* a sector is live if it is the newest valid record of its own kind and slot, known or not */
static int mp_is_live(uint32_t i)
{
    uint32_t j;
    const mp_sec_t *s = &mp.s[i];
    if (s->st != MPS_VALID) return 0;
    for (j = 0; j < MP_NSEC; j++)
        if (j != i && mp.s[j].st == MPS_VALID && mp.s[j].kind == s->kind && mp.s[j].slot == s->slot &&
            (mp.s[j].gen > s->gen || (mp.s[j].gen == s->gen && j < i))) return 0;
    return 1;
}
static const uint8_t *mp_body(int i) { return i < 0 ? 0 : prof_at((uint32_t)i * MP_SECT) + mp.s[i].hlen; }
static uint32_t mp_blen(int i) { return i < 0 ? 0u : mp.s[i].blen; }

/* the sector a new record goes into: an empty one; else a valid one that is not live, the lowest generation first; else
 * a damaged one. -1: none (three live records: a newer firmware's third kind is here) */
static int mp_choose(void)
{
    uint32_t i;
    int best = -1;
    for (i = 0; i < MP_NSEC; i++) if (mp.s[i].st == MPS_EMPTY) return (int)i;
    for (i = 0; i < MP_NSEC; i++)
        if (mp.s[i].st == MPS_VALID && !mp_is_live(i) && (best < 0 || mp.s[i].gen < mp.s[best].gen)) best = (int)i;
    if (best >= 0) return best;
    for (i = 0; i < MP_NSEC; i++) if (mp.s[i].st == MPS_DAMAGED) return (int)i;
    return -1;
}
/* write a record: chosen by the rule above, erased, the body, the head's bytes 4-23, the magic last. 0: written and read
 * back as the live one; -1: nothing written (locked, no room, the flash said no); -2: too long */
static int mp_put(uint32_t kind, const uint8_t *body, uint32_t n)
{
    uint8_t h[MP_HEAD];
    uint32_t c, i;
    int sec;
    if (n > MP_BODY_MAX) return -2;
    mp_scan();
    if (mp.none || mp.locked || (kind == MPK_PROFILE && mp.hold) || (sec = mp_choose()) < 0) return -1;
    for (i = 0; i < MP_HEAD; i++) h[i] = 0;
    mp_w32(h, MP_MAGIC); h[4] = MP_FORMAT; h[5] = (uint8_t)kind; h[6] = 0; h[7] = MP_HEAD;
    mp_w16(h + 8, n); mp_w16(h + 10, MP_WRITER); mp_w16(h + 12, MP_WRITER_VER);
    mp_w32(h + 16, mp.gen_max + 1u);
    c = ~mp_crc(mp_crc(~0u, h + 4, 16u), body, n);
    mp_w32(h + 20, c);
    if (prof_erase((uint32_t)sec * MP_SECT)) return -1;
    if (n && prof_write((uint32_t)sec * MP_SECT + MP_HEAD, body, n)) return -1;
    if (prof_write((uint32_t)sec * MP_SECT + 4u, h + 4, MP_HEAD - 4u)) return -1;
    if (prof_write((uint32_t)sec * MP_SECT, h, 4u)) return -1;
    mp_scan();
    return (kind == MPK_PROFILE ? mp.prof : kind == MPK_SONGS ? mp.songs : sec) == sec ? 0 : -1;
}
/* the rescue (the SAVES page, a place with no valid profile): every sector erased, then the set written as it came, each
 * sector's magic last. set: MP_NSEC sectors of MP_END bytes. 0: done */
static int mp_rescue(const uint8_t *set)
{
    uint32_t i;
    for (i = 0; i < MP_NSEC; i++) if (prof_erase(i * MP_SECT)) return -1;
    for (i = 0; i < MP_NSEC; i++) {
        const uint8_t *p = set + i * MP_END;
        if (mp_le32(p) != MP_MAGIC) continue;
        if (prof_write(i * MP_SECT + 4u, p + 4, MP_END - 4u) || prof_write(i * MP_SECT, p, 4u)) return -1;
    }
    mp_scan();
    return 0;
}

/* ---------------------------------------------------------------- the profile's body: sections */
/* section tag (for a firmware's own, the one with that firmware's number; fw 0: any): its bytes, *len its length; 0: none */
static int mp_own_tag(uint32_t tag) { return (tag >= 0x60u && tag <= 0x7Fu) || tag >= 0xE0u; }
static const uint8_t *mp_sec(const uint8_t *b, uint32_t n, uint32_t tag, uint32_t fw, uint32_t *len)
{
    uint32_t at = 0;
    while (at + 4u <= n) {
        uint32_t t = b[at], l = mp_le16(b + at + 2);
        if (at + 4u + l > n) break;
        if (t == tag && (!mp_own_tag(tag) || !fw || (l >= 2u && mp_le16(b + at + 4) == fw))) { if (len) *len = l; return b + at + 4; }
        at += 4u + l;
    }
    return 0;
}
/* the body is a whole number of sections: 1; else 0 (damaged inside a good CRC: a writer's bug) */
static int mp_body_ok(const uint8_t *b, uint32_t n)
{
    uint32_t at = 0;
    while (at + 4u <= n) at += 4u + mp_le16(b + at + 2);
    return at == n;
}
/* may this firmware rewrite the body? Not with a "must understand" section it does not know (format 1 knows none of the
 * shared ones; a firmware's own ones only its owner knows) */
static int mp_body_mine(const uint8_t *b, uint32_t n)
{
    uint32_t at = 0;
    while (at + 4u <= n) {
        uint32_t t = b[at], l = mp_le16(b + at + 2);
        if (t >= 0x80u && t <= 0xDFu) return 0;
        if (t >= 0xE0u && (l < 2u || mp_le16(b + at + 4) != MP_WRITER)) return 0;
        at += 4u + l;
    }
    return 1;
}
/* set section tag to want bytes (its first `known` bytes from d; a longer section keeps what is past known as it was):
 * in its place in the order, or at the end. 0: done; -1: no room (max) */
static int mp_set(uint8_t *b, uint32_t *n, uint32_t max, uint32_t tag, const uint8_t *d, uint32_t known)
{
    uint32_t at = 0, l = 0, i;
    while (at + 4u <= *n) {
        uint32_t t = b[at];
        l = mp_le16(b + at + 2);
        if (t == tag && (!mp_own_tag(tag) || (l >= 2u && mp_le16(b + at + 4) == mp_le16(d)))) break;
        at += 4u + l;
    }
    if (at + 4u > *n) {                          /* a new section, at the end */
        if (*n + 4u + known > max) return -1;
        b[*n] = (uint8_t)tag; b[*n + 1u] = 0; mp_w16(b + *n + 2u, known);
        for (i = 0; i < known; i++) b[*n + 4u + i] = d[i];
        *n += 4u + known;
        return 0;
    }
    if (l < known) {                             /* shorter than this firmware knows: grown */
        if (*n + known - l > max) return -1;
        mp_copy(b + at + 4u + known, b + at + 4u + l, *n - (at + 4u + l));
        *n += known - l; mp_w16(b + at + 2u, known);
    }
    for (i = 0; i < known; i++) b[at + 4u + i] = d[i];
    return 0;
}
/* PURSE: a currency's entry (in the pocket, won since the start); 0 if there is none */
static int mp_purse(const uint8_t *b, uint32_t n, uint32_t cur, uint32_t *pocket, uint32_t *won)
{
    uint32_t l = 0, i;
    const uint8_t *s = mp_sec(b, n, MPT_PURSE, 0, &l);
    for (i = 0; s && i + 12u <= l; i += 12u)
        if (mp_le16(s + i) == cur) { if (pocket) *pocket = mp_le32(s + i + 4); if (won) *won = mp_le32(s + i + 8); return 1; }
    if (pocket) *pocket = 0;
    if (won) *won = 0;
    return 0;
}
static int mp_purse_set(uint8_t *b, uint32_t *n, uint32_t max, uint32_t cur, uint32_t pocket, uint32_t won)
{
    uint8_t e[12] = {0};
    uint32_t l = 0, i;
    uint8_t *s = (uint8_t *)mp_sec(b, *n, MPT_PURSE, 0, &l);
    mp_w16(e, cur); mp_w32(e + 4, pocket); mp_w32(e + 8, won);
    for (i = 0; s && i + 12u <= l; i += 12u)
        if (mp_le16(s + i) == cur) { mp_w32(s + i + 4, pocket); mp_w32(s + i + 8, won); return 0; }
    if (!s) return mp_set(b, n, max, MPT_PURSE, e, 12u);
    {                                            /* a new entry at the purse's end */
        uint32_t at = (uint32_t)(s - b) + l;
        if (*n + 12u > max) return -1;
        mp_copy(b + at + 12u, b + at, *n - at);
        for (i = 0; i < 12u; i++) b[at + i] = e[i];
        *n += 12u; mp_w16(s - 2, l + 12u);
    }
    return 0;
}
/* OWNED: shelf's bits (bit k: kind k owned), as many bytes as nb asks (missing ones 0) */
static void mp_owned(const uint8_t *b, uint32_t n, uint32_t shelf, uint8_t *bits, uint32_t nb)
{
    uint32_t l = 0, i, k;
    const uint8_t *s = mp_sec(b, n, MPT_OWNED, 0, &l);
    for (k = 0; k < nb; k++) bits[k] = 0;
    for (i = 0; s && i + 2u <= l; i += 2u + s[i + 1])
        if (s[i] == shelf) for (k = 0; k < nb && k < s[i + 1] && i + 2u + k < l; k++) bits[k] = s[i + 2 + k];
}
/* OWNED: bits set (never cleared) on shelf; the entry grown if it has fewer bytes */
static int mp_own_set(uint8_t *b, uint32_t *n, uint32_t max, uint32_t shelf, const uint8_t *bits, uint32_t nb)
{
    uint32_t l = 0, i, k;
    uint8_t *s = (uint8_t *)mp_sec(b, *n, MPT_OWNED, 0, &l);
    if (!s) {
        uint8_t e[2] = {(uint8_t)shelf, 0};
        if (mp_set(b, n, max, MPT_OWNED, e, 0u) < 0) return -1;
        s = (uint8_t *)mp_sec(b, *n, MPT_OWNED, 0, &l);
    }
    for (i = 0; i + 2u <= l; i += 2u + s[i + 1]) if (s[i] == shelf) break;
    if (i + 2u > l) {                            /* a new entry at the section's end */
        uint32_t at = (uint32_t)(s - b) + l;
        if (*n + 2u + nb > max) return -1;
        mp_copy(b + at + 2u + nb, b + at, *n - at);
        b[at] = (uint8_t)shelf; b[at + 1] = (uint8_t)nb;
        for (k = 0; k < nb; k++) b[at + 2 + k] = bits[k];
        *n += 2u + nb; mp_w16(s - 2, l + 2u + nb);
        return 0;
    }
    if (s[i + 1] < nb) {                         /* more kinds than the entry has bytes for: grown */
        uint32_t at = (uint32_t)(s - b) + i + 2u + s[i + 1], more = nb - s[i + 1];
        if (*n + more > max) return -1;
        mp_copy(b + at + more, b + at, *n - at);
        for (k = 0; k < more; k++) b[at + k] = 0;
        *n += more; mp_w16(s - 2, l + more); s[i + 1] = (uint8_t)nb;
    }
    for (k = 0; k < nb; k++) s[i + 2 + k] |= bits[k];
    return 0;
}
/* WORN: the kind worn on shelf; -1: none stored */
static int32_t mp_worn(const uint8_t *b, uint32_t n, uint32_t shelf)
{
    uint32_t l = 0, i;
    const uint8_t *s = mp_sec(b, n, MPT_WORN, 0, &l);
    for (i = 0; s && i + 2u <= l; i += 2u) if (s[i] == shelf) return s[i + 1];
    return -1;
}
static int mp_worn_set(uint8_t *b, uint32_t *n, uint32_t max, uint32_t shelf, uint32_t kind)
{
    uint32_t l = 0, i;
    uint8_t *s = (uint8_t *)mp_sec(b, *n, MPT_WORN, 0, &l), e[2] = {(uint8_t)shelf, (uint8_t)kind};
    if (!s) return mp_set(b, n, max, MPT_WORN, e, 2u);
    for (i = 0; i + 2u <= l; i += 2u) if (s[i] == shelf) { s[i + 1] = (uint8_t)kind; return 0; }
    {
        uint32_t at = (uint32_t)(s - b) + l;
        if (*n + 2u > max) return -1;
        mp_copy(b + at + 2u, b + at, *n - at);
        b[at] = e[0]; b[at + 1] = e[1];
        *n += 2u; mp_w16(s - 2, l + 2u);
    }
    return 0;
}
/* a new profile: WHO with its id, nothing else yet. id: 8 bytes, made once */
static uint32_t mp_new(uint8_t *b, uint32_t max, const uint8_t id[8])
{
    uint8_t w[MP_WHO_N] = {0};
    uint32_t n = 0, i;
    for (i = 0; i < 8u; i++) w[i] = id[i];
    mp_w16(w + 25, MP_WRITER);
    mp_set(b, &n, max, MPT_WHO, w, MP_WHO_N);
    return n;
}

/* ---------------------------------------------------------------- the songs */
/* song s (0 or 1) in the songs' body: its bytes, *len; 0: empty */
static const uint8_t *mp_song(const uint8_t *b, uint32_t n, uint32_t s, uint32_t *len)
{
    uint32_t at = 0;
    while (b && at + 4u <= n) {
        uint32_t l = mp_le16(b + at + 2);
        if (at + 4u + l > n) break;
        if (b[at] == s && l) { if (len) *len = l; return b + at + 4; }
        at += 4u + l;
    }
    return 0;
}
/* the songs' body with song s made d (n bytes; 0: empty), every other entry copied as it was: into out (MP_BODY_MAX).
 * Its length; -1 too long for a song's half (MP_SONG_MAX), or no room */
static int32_t mp_song_set(const uint8_t *b, uint32_t bn, uint32_t s, const uint8_t *d, uint32_t n, uint8_t *out)
{
    uint32_t at = 0, o = 0, i, done = 0;
    if (n > MP_SONG_MAX) return -1;
    while (b && at + 4u <= bn) {
        uint32_t e = b[at], l = mp_le16(b + at + 2);
        if (at + 4u + l > bn) break;
        if (e > s && !done && n) {               /* (in order: song 1, then song 2) */
            out[o] = (uint8_t)s; out[o + 1] = 0; mp_w16(out + o + 2, n);
            for (i = 0; i < n; i++) out[o + 4 + i] = d[i];
            o += 4u + n; done = 1;
        }
        if (e != s) {
            if (o + 4u + l > MP_BODY_MAX) return -1;
            for (i = 0; i < 4u + l; i++) out[o + i] = b[at + i];
            o += 4u + l;
        }
        at += 4u + l;
    }
    if (!done && n) {
        if (o + 4u + n > MP_BODY_MAX) return -1;
        out[o] = (uint8_t)s; out[o + 1] = 0; mp_w16(out + o + 2, n);
        for (i = 0; i < n; i++) out[o + 4 + i] = d[i];
        o += 4u + n;
    }
    return (int32_t)o;
}
/* a song's bytes are whole: its head, then each part's head and events within it. 1: yes */
static int mp_song_ok(const uint8_t *g, uint32_t n)
{
    uint32_t at, k, np;
    if (n < 24u || g[0] < 24u || g[0] > n || !g[1] || g[1] > 8u) return 0;
    np = g[1]; at = g[0];
    for (k = 0; k < np; k++) {
        uint32_t hl, ne, eb;
        if (at + 12u > n) return 0;
        hl = g[at]; ne = mp_le16(g + at + 4); eb = g[at + 6];
        if (hl < 12u || eb < 4u || at + hl + ne * eb > n) return 0;
        at += hl + ne * eb;
    }
    return at == n;
}
