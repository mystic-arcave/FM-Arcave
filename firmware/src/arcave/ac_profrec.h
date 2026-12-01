/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's side of the Mystic Arcave profile: the rock kept in a place of its own (../mystic_profile.h, docs/PROFILE.md)
 * that installing another Mystic Arcave firmware leaves alone, with two songs.
 *
 * WHAT IS WHERE. The game goes on using `pf` (ac_prof.h) as ever. Here:
 *   pr_boot   at every start, after the save is read: the profile from the place; the first time, the move from the
 *             save (prof_save_t, the jukebox's song, the room's loop); the mirror compared (below)
 *   pr_save   at every save of the game: the profile written if it changed, then the mirror and its stamp into the save
 *   pr_wipe   ERASE EVERYTHING: a new rock, the songs gone
 *   the songs a jukebox take or the room's loop made a song; KEEP AS A SONG (ks_); MY SONG 1 and 2 in the jukebox (ps_)
 *   the link  the records sent to a page, a profile or a song put back from one (pr_rec, pr_piece: ac_remote.h)
 * THE MIRROR. prof_save_t stays in the game's save, a copy of the rock as the last save left it. Its 19 reserved bytes
 * carry a stamp: the profile's generation then (16 bits), a check of the mirrored fields (16 bits), the tickets and
 * won then (24 bits each) and the profile's id. An older FM-ARCAVE (0.29) keeps those bytes but not the check, so a
 * mirror that no longer matches its check was played on by one: newer than the profile if the profile is still the
 * generation stamped (its fields go in), else both changed (things owned joined, the tickets' two changes added).
 *
 * BEN'S CHOICES (docs/PROFILE.md, "Choices for Ben"), unanswered on 2026-11-26 and built as recommended; each is one
 * line here: */
#define PR_LANG_WITH_ROCK 1                      /* 2: the language goes with the rock (the profile's wins over the save's) */
#define PR_TSIZE_WITH_ROCK 1                     /* 3: the text size too */
#define PR_CRYSTALS 1                            /* 4: CRYSTAL ROAD's crystals counted into the purse as a currency */
#define PR_MOVE_SONGS 1                          /* 5: at the move, the jukebox's song is song 1 and the room's loop song 2 */
#define PR_SHOW_OTHER 1                          /* 7: the profile card says how many things only other games know */
#define PR_GUEST 1                               /* 8: a rock saved by a newer game: played as a guest, nothing kept (0: ... ) */
/* (11: the songs' names are their roles, Ben 2026-11-26: song 1 YOUR SONG, song 2 the MUSIC ROOM LOOP; texts) */
/* (6, item names translated: ac_prof.h pf_item_name; 9, a game backup leaves the rock: pr_keep below and the SAVES page;
 *  10, a song too long is refused: pr_piece; 12, where songs are kept and played: ks_ and ps_ below; 13, 14: as written) */

static uint32_t pr_ver(void);
#define MP_WRITER 1u                             /* (MPF_FM_ARCAVE) */
#define MP_WRITER_VER pr_ver()
#include "../mystic_profile.h"
_Static_assert(MP_WRITER == MPF_FM_ARCAVE && MP_NSONG == 2u, "mystic_profile.h: this firmware's number, two songs");
_Static_assert(PC_N == 8 && PC_ROCK_N == 4 && sizeof pf.own == 16u && sizeof pf.zone == 16u && sizeof pf.rsv == 19u,
               "the profile's sections as prof_save_t has them");

static uint32_t pr_ver(void)                     /* APP_VER "0.30" -> 30 */
{
    const char *v = APP_VER;
    uint32_t a = 0, b = 0;
    while (*v >= '0' && *v <= '9') a = a * 10u + (uint32_t)(*v++ - '0');
    if (*v == '.') { v++; while (*v >= '0' && *v <= '9') b = b * 10u + (uint32_t)(*v++ - '0'); }
    return a * 100u + b;
}

static uint8_t pr_body[MP_BODY_MAX];             /* the profile as read: rewritten in place, what this game does not know kept */
static uint8_t pr_out[MP_BODY_MAX];              /* a songs' record being made */
static uint8_t pr_song[MP_SONG_MAX];             /* a song being made */
static uint32_t pr_n;                            /* pr_body's length (0: none yet, made at the next save) */
static struct {
    uint8_t guest;                               /* a newer format in the place: a guest rock, nothing of the profile written */
    uint8_t move;                                /* the songs to move at the next save */
    uint8_t wipe;                                /* the songs to empty at the next save (ERASE EVERYTHING) */
    uint8_t other;                               /* things only other games know (the card) */
    uint8_t eq_in[PC_ROCK_N], eq_raw[PC_ROCK_N]; /* worn, as read and as checked: a kind this game does not know stays */
    uint8_t zone_in[16], zone_raw[16];           /*   stored until the player puts on something else */
    uint8_t id[8];                               /* the rock's id, for a profile made at the next save (0: a new one) */
    uint32_t crc;                                /* the body as last read or written (the same again: nothing written) */
    uint32_t stir;                               /* randomness gathered for a new rock's id */
    prof_save_t keep;                            /* (a guest) the mirror as read: saved back as it was */
} pr;

static void pr_juke_boot(void);                  /* (YOUR SONG into the take, at the start: below) */
static const uint8_t *pr_song_get(uint32_t s, uint32_t *n);
static int pr_song_put(uint32_t s, const uint8_t *d, uint32_t n);
static void pr_stir(uint32_t v) { pr.stir = (pr.stir ^ v) * 2654435761u + 0x9E3779B9u; }
static void pr_new_id(uint8_t id[8])             /* as bt.c's Bluetooth address: the moment, the battery, the clock */
{
    uint32_t i, h = pr.stir ^ fm1_ms * 40503u ^ (uint32_t)batt_raw << 7 ^ ac_rng_s * 2246822519u;
#if !defined DINGHY_HOST && !defined __EMSCRIPTEN__
    h ^= fm1_ticks() * 2654435761u;
#endif
    for (i = 0; i < 8u; i++) { h ^= h << 13; h ^= h >> 17; h ^= h << 5; h += fm1_ms + i; id[i] = (uint8_t)(h >> 11); }
    id[0] |= 1u;                                 /* (never all zero) */
}
/* the mirror: its stamp and the check of what it mirrors (the low 16 bits of a CRC-32) */
static uint32_t pr_mcheck(const prof_save_t *m)
{
    uint8_t f = m->flags & PF_NAMED;
    uint32_t c = mp_crc(~0u, (const uint8_t *)m->name, sizeof m->name);
    c = mp_crc(c, &f, 1u);
    c = mp_crc(c, (const uint8_t *)&m->tickets, 4u); c = mp_crc(c, (const uint8_t *)&m->won, 4u);
    c = mp_crc(c, m->own, sizeof m->own); c = mp_crc(c, m->eq, sizeof m->eq); c = mp_crc(c, &m->zone[0][0], sizeof m->zone);
    return ~c & 0xFFFFu;
}
static int pr_stamped(const prof_save_t *m) { uint32_t i; for (i = 0; i < 18u; i++) if (m->rsv[i]) return 1; return 0; }
static uint32_t pr_r24(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16; }
static void pr_stamp(prof_save_t *m, uint32_t gen, int good)
{
    uint32_t i, c = pr_mcheck(m) ^ (good ? 0u : 0xFFFFu);   /* (not good: the profile was not written, so the mirror is
                                                               the newer and its check says so) */
    uint32_t t = m->tickets > 0xFFFFFFu ? 0xFFFFFFu : m->tickets, w = m->won > 0xFFFFFFu ? 0xFFFFFFu : m->won;
    m->rsv[0] = (uint8_t)gen; m->rsv[1] = (uint8_t)(gen >> 8); m->rsv[2] = (uint8_t)c; m->rsv[3] = (uint8_t)(c >> 8);
    for (i = 0; i < 3u; i++) { m->rsv[4 + i] = (uint8_t)(t >> 8 * i); m->rsv[7 + i] = (uint8_t)(w >> 8 * i); }
    for (i = 0; i < 8u; i++) m->rsv[10 + i] = pr.id[i];
    m->rsv[18] = 0;
}
static uint32_t pr_live_gen(void) { return mp.prof >= 0 ? mp.s[mp.prof].gen : 0u; }
static uint32_t pr_other_n(void) { return PR_SHOW_OTHER ? pr.other : 0u; }
/* the profile's ACCOUNT section (written by the site's ACCOUNT page after a claim: the claimed name 16, the account's
 * number 4, its state 1 (1 claimed), 3 reserved): claimed, and still under that name. Shown on the player's own card
 * only (docs/ACCOUNT.md, choice 3): the section is plain bytes anyone could write, so it proves nothing to anyone else;
 * the game never asks the server and nothing in it depends on an account */
static int pr_claimed(void)
{
    uint32_t l = 0, i;
    const uint8_t *s = pr_n ? mp_sec(pr_body, pr_n, MPT_ACCOUNT, 0, &l) : 0;
    if (!s || l < 21u || s[20] != 1u) return 0;
    for (i = 0; i < 16u; i++) if ((uint8_t)pf.name[i] != s[i]) return 0;
    return pf_named();
}

/* ---------------------------------------------------------------- the rock: pf <-> the profile's sections */
static uint32_t pr_crystals_won(void)            /* CRYSTAL ROAD's crystals, all won so far */
{
    uint32_t k, n = 0;
    for (k = 0; k < JUKE_N; k++) n += (gh_gem[k] & 3u) + (gh_gem[k] >> 2 & 3u) + (gh_gem[k] >> 4 & 3u);
    return n;
}
static void pr_from_body(void)                   /* the rock's fields of pf from the body */
{
    uint32_t l = 0, i, p, w;
    const uint8_t *s = mp_sec(pr_body, pr_n, MPT_WHO, 0, &l);
    if (s && l >= 24u) {
        for (i = 0; i < 8u; i++) pr.id[i] = s[i];
        for (i = 0; i < sizeof pf.name; i++) pf.name[i] = (char)s[8 + i];
        pf.flags = (uint8_t)((pf.flags & ~PF_NAMED) | (l > 24u && s[24] ? PF_NAMED : 0));
    }
    mp_purse(pr_body, pr_n, MPC_TICKETS, &p, &w); pf.tickets = p; pf.won = w;
    for (i = 0; i < PC_N; i++) mp_owned(pr_body, pr_n, i, pf.own + 2u * i, 2u);
    for (i = 0; i < PC_ROCK_N; i++) { int32_t k = mp_worn(pr_body, pr_n, i); pr.eq_raw[i] = (uint8_t)(k < 0 ? 0 : k); pf.eq[i] = pr.eq_raw[i]; }
    s = mp_sec(pr_body, pr_n, MPT_KEYS, 0, &l);
    for (i = 0; i < 16u; i++) { pr.zone_raw[i] = s && l > i ? s[i] : 0u; (&pf.zone[0][0])[i] = pr.zone_raw[i]; }
    pf_check();                                  /* (worn: nothing this game does not own or know) */
    for (i = 0; i < PC_ROCK_N; i++) pr.eq_in[i] = pf.eq[i];
    for (i = 0; i < 16u; i++) pr.zone_in[i] = (&pf.zone[0][0])[i];
}
/* how many things in the profile only other games know: sections, currencies, shelves, items, all counted once */
static uint32_t pr_count_other(void)
{
    uint32_t at = 0, n = 0, i, k;
    while (at + 4u <= pr_n) {
        uint32_t t = pr_body[at], l = mp_le16(pr_body + at + 2);
        const uint8_t *s = pr_body + at + 4;
        if (t == MPT_PURSE) { for (i = 0; i + 12u <= l; i += 12u) n += mp_le16(s + i) > MPC_CRYSTALS; }
        else if (t == MPT_OWNED) {
            for (i = 0; i + 2u <= l; i += 2u + s[i + 1])
                for (k = 0; k < 8u * s[i + 1] && i + 2u + k / 8u < l; k++)
                    n += (s[i + 2 + k / 8u] >> (k & 7u) & 1u) && (s[i] >= PC_N || k >= (uint32_t)pf_cat_n(s[i]));
        } else if (t > MPT_ACCOUNT && !(t >= 0x60u && t <= 0x7Fu && l >= 2u && mp_le16(s) == MP_WRITER)) n++;
        at += 4u + l;
    }
    return n;
}
/* pf (and the language, the text size, the crystals) into the body: known sections rewritten, everything else kept */
static void pr_to_body(void)
{
    uint8_t who[MP_WHO_N], pr4[MP_PREFS_N], keys[16];
    uint32_t l = 0, i, p, w;
    const uint8_t *s = mp_sec(pr_body, pr_n, MPT_WHO, 0, &l);
    for (i = 0; i < MP_WHO_N; i++) who[i] = s && i < l ? s[i] : 0u;
    for (i = 0; i < 8u; i++) who[i] = pr.id[i];
    for (i = 0; i < 16u; i++) who[8 + i] = (uint8_t)pf.name[i];
    who[24] = (pf.flags & PF_NAMED) ? 1u : 0u;
    if (!s) mp_w16(who + 25, MP_WRITER);         /* (made by: whoever made it, kept) */
    mp_set(pr_body, &pr_n, MP_BODY_MAX, MPT_WHO, who, MP_WHO_N);
    s = mp_sec(pr_body, pr_n, MPT_PREFS, 0, &l);
    for (i = 0; i < MP_PREFS_N; i++) pr4[i] = s && i < l ? s[i] : 0u;
    if (!s) pr4[1] = 255u;
    if (PR_LANG_WITH_ROCK) pr4[0] = lang_want;
    if (PR_TSIZE_WITH_ROCK) pr4[1] = tsize;
    mp_set(pr_body, &pr_n, MP_BODY_MAX, MPT_PREFS, pr4, MP_PREFS_N);
    mp_purse_set(pr_body, &pr_n, MP_BODY_MAX, MPC_TICKETS, pf.tickets, pf.won);
    if (PR_CRYSTALS) {                           /* crystals won since they were last counted in: how many were is FM-ARCAVE's own
                                                    note in the profile (section 0x60, this firmware's), so it is written
                                                    with the purse in one record and a write cut off never counts them twice */
        uint8_t own[4] = {(uint8_t)MP_WRITER, (uint8_t)(MP_WRITER >> 8), 0, 0};
        uint32_t now = pr_crystals_won(), had = 0;
        s = mp_sec(pr_body, pr_n, 0x60, MP_WRITER, &l);
        if (s && l >= 4u) had = mp_le16(s + 2);
        mp_purse(pr_body, pr_n, MPC_CRYSTALS, &p, &w);
        if (now > had || !mp_purse(pr_body, pr_n, MPC_CRYSTALS, 0, 0)) {
            uint32_t add = now > had ? now - had : 0u;
            mp_purse_set(pr_body, &pr_n, MP_BODY_MAX, MPC_CRYSTALS, p + add, w + add);
        }
        mp_w16(own + 2, now > had ? now : had);
        mp_set(pr_body, &pr_n, MP_BODY_MAX, 0x60, own, 4u);
    }
    for (i = 0; i < PC_N; i++) mp_own_set(pr_body, &pr_n, MP_BODY_MAX, i, pf.own + 2u * i, 2u);
    for (i = 0; i < PC_ROCK_N; i++) mp_worn_set(pr_body, &pr_n, MP_BODY_MAX, i, pf.eq[i] == pr.eq_in[i] ? pr.eq_raw[i] : pf.eq[i]);
    for (i = 0; i < 16u; i++) { uint8_t z = (&pf.zone[0][0])[i]; keys[i] = z == pr.zone_in[i] ? pr.zone_raw[i] : z; }
    mp_set(pr_body, &pr_n, MP_BODY_MAX, MPT_KEYS, keys, 16u);
}
static void pr_load_live(void)                   /* the live profile into pr_body */
{
    uint32_t i;
    const uint8_t *b = mp_body(mp.prof);
    pr_n = mp_blen(mp.prof);
    for (i = 0; i < pr_n; i++) pr_body[i] = b[i];
    mp.hold = !mp_body_ok(pr_body, pr_n) || !mp_body_mine(pr_body, pr_n);   /* (something it must understand, and does not: read, not written) */
    pr.crc = mp_crc(~0u, pr_body, pr_n);
}
/* the fields of a mirror the rock has */
static void pr_rock_take(const prof_save_t *m)
{
    uint32_t i;
    for (i = 0; i < sizeof pf.name; i++) pf.name[i] = m->name[i];
    pf.flags = (uint8_t)((pf.flags & ~PF_NAMED) | (m->flags & PF_NAMED));
    pf.tickets = m->tickets; pf.won = m->won;
    for (i = 0; i < sizeof pf.own; i++) pf.own[i] = m->own[i];
    for (i = 0; i < PC_ROCK_N; i++) pf.eq[i] = m->eq[i];
    for (i = 0; i < 16u; i++) (&pf.zone[0][0])[i] = (&m->zone[0][0])[i];
    pf_check();
}
static void pr_rock_clear(void)                  /* a guest: plain, no name, no tickets */
{
    uint32_t i;
    for (i = 0; i < sizeof pf.name; i++) pf.name[i] = 0;
    pf.flags &= (uint8_t)~PF_NAMED; pf.tickets = pf.won = 0;
    for (i = 0; i < sizeof pf.own; i++) pf.own[i] = 0;
    for (i = 0; i < PC_ROCK_N; i++) pf.eq[i] = 0;
    for (i = 0; i < 16u; i++) (&pf.zone[0][0])[i] = 0;
}

/* ---------------------------------------------------------------- at the start, at a save */
static int pr_boot(void)                         /* the banner to show (a text), or -1 */
{
    const prof_save_t *m = &svr.prof;            /* the mirror as the save had it */
    int stamped = pr_stamped(m), said = -1;
    uint32_t i;
    pr.guest = 0; pr.move = 0; pr.wipe = 0; pr.other = 0; pr_n = 0; pr.crc = 0;
    for (i = 0; i < 8u; i++) pr.id[i] = stamped ? m->rsv[10 + i] : 0u;
    for (i = 0; i < PC_ROCK_N; i++) pr.eq_in[i] = pr.eq_raw[i] = pf.eq[i];
    for (i = 0; i < 16u; i++) pr.zone_in[i] = pr.zone_raw[i] = (&pf.zone[0][0])[i];
    mp.hold = 0;
    mp_scan();
    if (mp.none) return -1;                      /* (no place on this board: the save alone, as before) */
    if (mp.locked && PR_GUEST) {                 /* a newer game's rock: a guest meanwhile; the mirror kept as it was */
        pr.guest = 1; pr.keep = *m; pr_rock_clear();
#ifdef DINGHY_HOST
        printf("%6u ms  profile: a newer format in the place: a guest rock, nothing written\n", fm1_ms);
#endif
        return T_PR_NEWER;
    }
    if (mp.prof >= 0) {
        uint32_t gen = pr_live_gen();
        int newer = 0, both = 0;
        pr_load_live();
        if (stamped && pr_mcheck(m) != ((uint32_t)m->rsv[2] | (uint32_t)m->rsv[3] << 8)) {
            const uint8_t *s = mp_sec(pr_body, pr_n, MPT_WHO, 0, 0);
            int same = 1;
            for (i = 0; s && i < 8u; i++) if (s[i] != m->rsv[10 + i]) same = 0;
            if (s && same) { if (((uint32_t)m->rsv[0] | (uint32_t)m->rsv[1] << 8) == (gen & 0xFFFFu)) newer = 1; else both = 1; }
        }
        if (newer) {                             /* an older FM-ARCAVE played on since: its fields into the profile */
            prof_save_t had = pf;
            pr_from_body(); pr_rock_take(&had);
        } else if (both) {                       /* both changed since: owned joined, the tickets' two changes added */
            uint32_t t0 = pr_r24(m->rsv + 4), w0 = pr_r24(m->rsv + 7), tm = m->tickets, wm = m->won;
            uint8_t own[16];
            for (i = 0; i < 16u; i++) own[i] = m->own[i];
            pr_from_body();
            for (i = 0; i < 16u; i++) pf.own[i] |= own[i];
            pf.tickets = (uint32_t)imax((int32_t)(pf.tickets + tm) - (int32_t)t0, 0);
            pf.won = (uint32_t)imax((int32_t)(pf.won + wm) - (int32_t)w0, 0);
            pf_check();
        } else pr_from_body();
        {   /* the language and the text size are the rock's */
            uint32_t l = 0;
            const uint8_t *s = mp_sec(pr_body, pr_n, MPT_PREFS, 0, &l);
            if (PR_LANG_WITH_ROCK && s && l >= 1u && s[0] != lang_want && !newer) set_lang(s[0]);
            if (PR_TSIZE_WITH_ROCK && s && l >= 2u && s[1] <= 2u && !newer) tsize = s[1];
        }
        pr.other = (uint8_t)imin((int32_t)pr_count_other(), 255);
        if (newer || both) pf_dirty = 1;
#ifdef DINGHY_HOST
        printf("%6u ms  profile: read (generation %u, %u B, %s)%s%s\n", fm1_ms, gen, pr_n, pf_named() ? pf.name : "not named",
               newer ? ": the save was played on by an older FM-ARCAVE, its rock taken" : both ? ": both changed, joined" : "",
               mp.hold ? " (not this game's to write)" : "");
#endif
        if (mp.lost_prof) said = T_PR_PUTBACK;
    } else {                                     /* none in the place: made from the save at the next save (the first
                                                    move at once; a stamped one, from a place lost or a page's game
                                                    started without the FM-1's records, at the next save there is) */
        if (!stamped) pf_dirty = 1;
        if (stamped) said = T_PR_FROMSAVE;       /* (it once held one: lost, and put back from here) */
#ifdef DINGHY_HOST
        printf("%6u ms  profile: none in the place: %s\n", fm1_ms, stamped ? "put back from the save's mirror" : "moved from the save at the next save");
#endif
    }
    if (!stamped && PR_MOVE_SONGS) { pr.move = 1; pf_dirty = 1; }   /* (the move, until the game's save is stamped: the songs
                                                    into the slots that are empty, at a save soon) */
    pr_juke_boot();                              /* (YOUR SONG kept with the rock is the jukebox's take) */
    return said;
}

static int32_t pr_song_take(uint8_t *g, uint32_t max);
static int32_t pr_song_loop(uint8_t *g, uint32_t max, const room_save_t *s);
static void ps_stop(void);
static void pr_song_name(uint8_t *g, uint32_t slot)   /* (the head's name stays empty: a song is known by its slot's role) */
{
    uint32_t i;
    (void)slot;
    for (i = 0; i < 12u; i++) g[2 + i] = 0;
}
/* (save_now) the profile written if it changed, the songs moved or emptied; the mirror and its stamp into the save */
static void pr_save(void)
{
    int good = 0;
    uint32_t i, c;
    if (pr.guest) {                              /* the mirror as it was read; this game's own fields as they are now */
        prof_save_t k = pr.keep;
        k.flags = (uint8_t)((k.flags & PF_NAMED) | (pf.flags & ~PF_NAMED));
        k.mach_done = pf.mach_done; k.once = pf.once; k.bought = pf.bought;
        svr.prof = k;
        return;
    }
    svr.prof = pf;
    if (mp.none) return;
    if (!mp.hold) {
        if (!pr_n) {                             /* the first profile: made from the save */
            for (i = 0; i < 8u && !pr.id[i]; i++) { }
            if (i == 8u) pr_new_id(pr.id);
            pr_n = mp_new(pr_body, MP_BODY_MAX, pr.id);
            for (i = 0; i < PC_ROCK_N; i++) pr.eq_in[i] = pr.eq_raw[i] = pf.eq[i];
            for (i = 0; i < 16u; i++) pr.zone_in[i] = pr.zone_raw[i] = (&pf.zone[0][0])[i];
        }
        pr_to_body();
        c = mp_crc(~0u, pr_body, pr_n);
        mp_scan();
        if (c == pr.crc && mp.prof >= 0) good = 1;
        else {
            good = mp_put(MPK_PROFILE, pr_body, pr_n) == 0;
            if (good) pr.crc = c;
#ifdef DINGHY_HOST
            printf("%6u ms  profile: %s (generation %u, %u B)\n", fm1_ms, good ? "written" : "NOT written", pr_live_gen(), pr_n);
#endif
        }
        if (pr.wipe) {                           /* ERASE EVERYTHING: the songs emptied */
            ps_stop();
            if (mp_put(MPK_SONGS, pr_out, 0u) == 0) pr.wipe = 0;
        }
        if (pr.move) {                           /* the move: the jukebox's song and the room's loop into their slots, only
                                                    where a slot is empty (a song kept meanwhile, or another firmware's, stays) */
            int32_t n;
            int ok = 1;
            mp_scan();
            if (mp.songs < 0) { ps_stop(); ok = mp_put(MPK_SONGS, pr_out, 0u) == 0; }   /* (a record, empty, first) */
            if (ok && take_n && !pr_song_get(0, 0) && (n = pr_song_take(pr_song, MP_SONG_MAX)) > 0) { pr_song_name(pr_song, 0); ok = pr_song_put(0, pr_song, (uint32_t)n) == 0; }
            if (ok && !pr_song_get(1, 0) && (n = pr_song_loop(pr_song, MP_SONG_MAX, &svr.room)) > 0) { pr_song_name(pr_song, 1); ok = pr_song_put(1, pr_song, (uint32_t)n) == 0; }
            if (ok) pr.move = 0;
#ifdef DINGHY_HOST
            printf("%6u ms  profile: the songs %s\n", fm1_ms, ok ? "moved" : "NOT moved");
#endif
        }
    }
    if ((mp.prof >= 0 || !good) && !pr.move) pr_stamp(&svr.prof, pr_live_gen(), good && !mp.hold);   /* (a move not finished:
                                                    no stamp yet, so the next start moves on) */
    for (i = 0; i < sizeof pf.rsv; i++) pf.rsv[i] = svr.prof.rsv[i];
}
static void pr_wipe(void)                        /* ERASE EVERYTHING: a new rock (a new id), the songs gone */
{
    uint32_t i;
    pr_n = 0; pr.crc = 0; mp.hold = 0; pr.other = 0; pr.move = 0; pr.wipe = 1;
    for (i = 0; i < 8u; i++) pr.id[i] = 0;
}
/* (fmr_game_keep) a save from a page: PLAY WITH MY FM-1's play, or a game backup put back from the SAVES page. Its
 * language and text size go into the profile either way (the FM-1 starts again from the save it is given). Its mirror,
 * the rock as played there, goes in too if it is this rock (the id in its stamp) and was played at least as long as
 * this FM-1's own save (play_s): a page's play goes on from this FM-1's; a game backup put back is older, or another
 * rock's, and leaves the rock as it is (choice 9). A mirror an older FM-ARCAVE played on is stamped afresh, or the next
 * start would take its tickets in again; one with a good check is kept as it came */
static void pr_keep(prof_save_t *m, uint32_t lang_, uint32_t tsize1, uint32_t play_s_)
{
    uint32_t i, take = 0;
    prof_save_t had = pf;
    mp_scan();
    if (pr.guest || mp.none || mp.locked || mp.prof < 0) return;
    pr_load_live();
    if (mp.hold) return;
    if (pr_stamped(m) && play_s_ >= sv.play_s) {
        const uint8_t *s = mp_sec(pr_body, pr_n, MPT_WHO, 0, 0);
        for (take = s != 0, i = 0; s && i < 8u; i++) if (s[i] != m->rsv[10 + i]) take = 0;
    }
    pr_from_body();
    if (take) pr_rock_take(m);
    {
        uint8_t keep_lang = lang_want, keep_ts = tsize;
        lang_want = (uint8_t)lang_; if (tsize1 >= 1u && tsize1 <= 3u) tsize = (uint8_t)(tsize1 - 1u);
        pr_to_body();
        lang_want = keep_lang; tsize = keep_ts;
    }
    if (mp_crc(~0u, pr_body, pr_n) != pr.crc && mp_put(MPK_PROFILE, pr_body, pr_n) == 0) {
        pr.crc = mp_crc(~0u, pr_body, pr_n);
        if (take && pr_mcheck(m) != ((uint32_t)m->rsv[2] | (uint32_t)m->rsv[3] << 8)) pr_stamp(m, pr_live_gen(), 1);
    }
#ifdef DINGHY_HOST
    printf("%6u ms  profile: a page's save kept: %s (generation %u)\n", fm1_ms, take ? "its rock taken in" : "its language only, the rock as it was", pr_live_gen());
#endif
    pf = had;
}

/* ---------------------------------------------------------------- the songs */
static void pr_put_part(uint8_t *g, uint32_t at, uint32_t role, uint32_t inst, uint32_t nev, uint32_t eb, uint32_t xk,
                        uint32_t lvl, uint32_t pan, uint32_t nset)
{
    g[at] = (uint8_t)(12u + nset); g[at + 1] = (uint8_t)role; mp_w16(g + at + 2, inst); mp_w16(g + at + 4, nev);
    g[at + 6] = (uint8_t)eb; g[at + 7] = (uint8_t)xk; g[at + 8] = (uint8_t)imin((int32_t)lvl, 15); g[at + 9] = (uint8_t)imin((int32_t)pan, 15);
    g[at + 10] = (uint8_t)nset; g[at + 11] = 0;
}
static void pr_put_head(uint8_t *g, uint32_t parts, uint32_t bpm, uint32_t len, uint32_t key, uint32_t scale, uint32_t made)
{
    uint32_t i;
    for (i = 0; i < 24u; i++) g[i] = 0;
    g[0] = 24; g[1] = (uint8_t)parts; mp_w16(g + 14, bpm * 10u); mp_w16(g + 16, len); g[18] = 4;
    g[19] = (uint8_t)key; g[20] = (uint8_t)scale; g[21] = (uint8_t)made; g[22] = 1;
}
/* the jukebox's take as a song: a part in the jukebox's voice for each SOUND its notes are in (one, as before, for a
   take all in one), each with the effects as its settings and, for a SOUND other than GLASS, the SOUND a fifth. A take
   with held notes gives each event a length (MPX_LENGTH, ticks; 0: a note that rings out by itself); one without is as
   before */
/* how many settings a part of SOUND sn has: 4 (GLASS), 5 (another SOUND, the fifth), 6 (an EFFECT, the sixth), 7 (its level
   below full, the seventh: absent, 8), 11 (2026-12-01: the SOUND's four QUALITIES moved from as it always was, 8th-11th) */
static uint32_t pr_take_nset(uint32_t sn)
{
    if (tk_q_moved(sn)) return 11u;
    return take_efx ? (take_fx[TAKE_EL] < TAKE_FX_MAX ? 7u : 6u) : sn ? 5u : 4u;
}
static int32_t pr_song_take(uint8_t *g, uint32_t max)
{
    uint32_t at = 24u, k, s, held = 0, eb, sn, parts = 0, need = 24u;
    for (k = 0; k < take_n; k++) if (tk_len(take_ev[k])) held = 1;
    eb = held ? 6u : 4u;
    for (sn = 0; sn < TAKE_SND_N; sn++) {        /* (how much room: each part's head, and its notes) */
        uint32_t n = 0;
        for (k = 0; k < take_n; k++) if (tk_es_snd(take_es[k]) == sn) n++;
        if (n) { parts++; need += 12u + pr_take_nset(sn) + eb * n; }
    }
    if (!take_n || need > max) return 0;
    pr_put_head(g, parts, take_bpm, 32u * TICKS_STEP, 0, 0, MPM_JUKEBOX);
    for (sn = 0; sn < TAKE_SND_N; sn++) {
        uint32_t n = 0, nset = pr_take_nset(sn);
        for (k = 0; k < take_n; k++) if (tk_es_snd(take_es[k]) == sn) n++;
        if (!n) continue;
        pr_put_part(g, at, MPR_MELODY, MPI_JUKEBOX, n, eb, held ? MPX_LENGTH : MPX_NONE, 12, 8, nset);
        for (k = 0; k < 3u; k++) g[at + 12 + k] = take_fx[k];
        g[at + 15] = 0;                          /* (the fourth, the chorus that was: 0 since F8 stage 0) */
        if (nset >= 5u) g[at + 16] = (uint8_t)sn;
        if (nset >= 6u) g[at + 17] = take_efx;
        if (nset >= 7u) g[at + 18] = take_fx[TAKE_EL];
        if (nset >= 11u) for (k = 0; k < 4u; k++) g[at + 19 + k] = take_q[sn][k];   /* (8th-11th: its SOUND QUALITIES) */
        at += 12u + nset;
        for (s = 0; s < 32u; s++)                /* (in time order) */
            for (k = 0; k < take_n; k++) {
                if (tk_step(take_ev[k]) != s || tk_es_snd(take_es[k]) != sn) continue;
                mp_w16(g + at, s * TICKS_STEP);
                g[at + 2] = (uint8_t)iclamp(key_note((int32_t)tk_key(take_ev[k])) + 12 + 12 * tk_oct(take_ev[k]), 0, 127);
                g[at + 3] = TK_VEL[tk_es_vol(take_es[k])];   /* (its VOLUME; 100, full, as every note before 2026-12-01) */
                if (held) mp_w16(g + at + 4, tk_len(take_ev[k]) * TICKS_STEP);
                at += eb;
            }
    }
    return (int32_t)at;
}
/* the room's loop as a song (from the room as the save has it: s; room_pack first when in the room): a part for each place
 * that has hits, its hits with the room's own extras so that this game plays them back as they were */
/* (O25) what the room plays, as a room save: the loop as it is, or with THE STEPPING STONES on, the path written out
   bar by bar (its length in bars; hits past RL_N are cut, and said) */
static room_save_t ar_tmp;
static const room_save_t *ar_song_src(void)
{
    uint32_t s, l, k, n = 0, cut = 0;
    if (!ar.on || !ar.len || rm.loop_off || !room_sv) return room_sv;
    ar_tmp = *room_sv;
    for (s = 0; s < ar.len; s++) for (l = 0; l < RI_N; l++) {
        uint32_t v = ar.st[l][s];
        if (!v) continue;
        for (k = 0; k < room_sv->loop_n && k < RL_N; k++) {
            const rev_t *e = &room_sv->loop[k];
            if ((uint32_t)(e->ik >> 4) != l || e->t / TICKS_BAR + 1u != v) continue;
            if (n >= RL_N) { cut++; continue; }
            ar_tmp.loop[n] = *e; ar_tmp.loop[n].t = (uint16_t)(s * TICKS_BAR + e->t % TICKS_BAR); n++;
        }
    }
    ar_tmp.loop_n = (uint16_t)n; ar_tmp.bars = ar.len;
#ifdef DINGHY_HOST
    printf("%6u ms  KEEP AS A SONG: the stones written out, %u bars, %u hits%s\n", fm1_ms, (unsigned)ar.len, (unsigned)n, cut ? " (some cut)" : "");
#endif
    if (cut) rm_say("THE STONES", "TOO MANY HITS: CUT");
    return &ar_tmp;
}
static int32_t pr_song_loop(uint8_t *g, uint32_t max, const room_save_t *s)
{
    static const uint8_t ROLE[RI_N] = {MPR_HITS, MPR_MELODY, MPR_BASS, MPR_MELODY};   /* ROOTS the drums, GEODE, the RACK's acid
                                                                                       bass, the SEAM's lead */
    uint8_t idx[RL_N];
    uint32_t i, j, k, np = 0, at = 24u, n = 0, need = 24u, held[RI_N];
    if (!s || (s->ver != ROOM_VER && s->ver != 2u && s->ver != 1u) || !s->loop_n || s->loop_n > RL_N) return 0;   /* (a loop from before O28 still moves: its hits are kept as they were, heard in the new voices) */
    for (i = 0; i < RI_N; i++) held[i] = 0;
    for (k = 0; k < s->loop_n; k++) if ((s->loop[k].ik >> 4) < RI_N && RV_LEN(&s->loop[k])) held[s->loop[k].ik >> 4] = 1;
    for (i = 0; i < RI_N; i++) {
        uint32_t c = 0;
        for (k = 0; k < s->loop_n; k++) c += (s->loop[k].ik >> 4) == i;
        if (c) { np++; need += 26u + c * (held[i] ? 8u : 6u); }
    }
    if (need > max) return -1;
    pr_put_head(g, np, s->bpm, (uint32_t)(s->bars >= 1 && s->bars <= 16 ? s->bars : 4) * TICKS_BAR,   /* (16: THE STEPPING STONES' longest path) */ s->root % 12u, s->scale % RSC_N, MPM_ROOM);
    for (i = 0; i < RI_N; i++) {
        const uint8_t *st = s->strip[i];         /* lvl, pan, echo, rev, drv, tone, mute, solo */
        const rinst_t *r = &s->inst[i];
        uint32_t act = is_.act[i], inst = (act & IK_LOADED) ? (act & 0x7FFFu) : MPI_ROOTS + i;
        for (n = 0, k = 0; k < s->loop_n; k++) if ((s->loop[k].ik >> 4) == i) idx[n++] = (uint8_t)k;
        if (!n) continue;
        for (k = 1; k < n; k++) for (j = k; j > 0 && s->loop[idx[j - 1]].t > s->loop[idx[j]].t; j--) { uint8_t x = idx[j]; idx[j] = idx[j - 1]; idx[j - 1] = x; }
        pr_put_part(g, at, (act & IK_LOADED) ? MPR_OTHER : ROLE[i], inst, n, held[i] ? 8u : 6u, MPX_ROOMHIT, st[0], st[1], 14);   /* (8: a held sound's length after) */
        for (k = 0; k < 4u; k++) { g[at + 12 + k] = r->k[k]; g[at + 16 + k] = r->env[k]; }
        g[at + 20] = (uint8_t)(r->oct + 2); g[at + 21] = st[2]; g[at + 22] = st[3]; g[at + 23] = st[4]; g[at + 24] = st[5];
        g[at + 25] = (uint8_t)i;                 /* (the place it stood in: a missing loaded instrument is played by that place's own) */
        at += 26u;
        for (k = 0; k < n; k++) {
            const rev_t *e = &s->loop[idx[k]];
            const uint8_t *sc = RSC[s->scale % RSC_N];
            uint32_t deg = (uint32_t)iclamp((int32_t)RV_DEG(e), 0, 40), note = i == RI_ROOTS && !(act & IK_LOADED) ? 128u + (e->ik & 15u)
                : (uint32_t)iclamp(36 + (int32_t)(s->root % 12u) + 12 * r->oct + 12 * (int32_t)(deg / sc[0]) + sc[1 + deg % sc[0]], 0, 127);
            mp_w16(g + at, e->t); g[at + 2] = (uint8_t)note; g[at + 3] = (uint8_t)iclamp((e->vel + 1) / 2, 1, 127);
            mp_w16(g + at + 4, (uint32_t)(e->ik & 15u) | deg << 4 | RV_SIZE(e) << 10 | RV_QUAL(e) << 13);
            if (held[i]) { mp_w16(g + at + 6, (uint32_t)TK_LEN[RV_LEN(e)] * TICKS_STEP); at += 2u; }   /* (ticks held; 0: a hit) */
            at += 6u;
        }
    }
    return (int32_t)at;
}
/* song s (0, 1) as the place has it: its bytes, *n; 0 none. pr_song_state: 0 empty, 1 a song, 2 the songs' record damaged */
static const uint8_t *pr_song_get(uint32_t s, uint32_t *n)
{
    uint32_t l = 0;
    const uint8_t *g;
    if (mp.songs < 0) return 0;
    g = mp_song(mp_body(mp.songs), mp_blen(mp.songs), s, &l);
    if (!g || !mp_song_ok(g, l)) return 0;
    if (n) *n = l;
    return g;
}
static int pr_song_state(uint32_t s) { return pr_song_get(s, 0) ? 1 : mp.songs < 0 && mp.lost_songs ? 2 : 0; }
/* song s made d (n bytes; n 0: emptied), the other kept: 0 done; -1 not written; -2 too long for its half */
static int pr_song_put(uint32_t s, const uint8_t *d, uint32_t n)
{
    int32_t o;
    if (n > MP_SONG_MAX) return -2;
    if (n && !mp_song_ok(d, n)) return -1;
    mp_scan();
    if (pr.guest || mp.none || mp.locked) return -1;
    ps_stop();
    o = mp_song_set(mp.songs >= 0 ? mp_body(mp.songs) : 0, mp_blen(mp.songs), s, d, n, pr_out);
    if (o < 0) return -2;
    return mp_put(MPK_SONGS, pr_out, (uint32_t)o) == 0 ? 0 : -1;
}

/* ---------------------------------------------------------------- MY SONG 1 and 2, played by the jukebox (choice 12) */
static const uint8_t *volatile ps_g;             /* the song playing, its bytes in the place (0: none) */
static volatile uint8_t pz_on;                   /* its room parts are played by the room's own instruments (pz_frame) */
static void pz_setup(const uint8_t *g);
static volatile uint32_t ps_t0, ps_len;
static uint8_t ps_which;                         /* 1 + the song playing */
static int av_play_song(const uint8_t *g, uint32_t n);   /* (ac_adv.h) */
static void av_tick(uint32_t tick);
static uint8_t ps_adv;                           /* the song playing is an ADVANCED one: av plays it */
static void ps_stop(void) { ps_g = 0; ps_which = 0; pz_on = 0; if (ps_adv) { ps_adv = 0; av_halt(); } }
static int ps_start(uint32_t s)
{
    uint32_t n = 0, len, at, k;
    const uint8_t *g = pr_song_get(s, &n);
    if (!g) return 0;
    if (g[21] == MPM_JUKEBOX_ADV && av_play_song(g, n)) { ps_adv = 1; ps_which = (uint8_t)(s + 1u); ps_g = 0; return 1; }   /* (layout 1) */
    len = mp_le16(g + 16);
    if (!len) {                                  /* (no length: until its last note, to the next beat) */
        for (at = g[0], k = 0; k < g[1]; k++) {
            uint32_t ne = mp_le16(g + at + 4), eb = g[at + 6];
            if (ne) len = (uint32_t)imax((int32_t)len, (int32_t)mp_le16(g + at + g[at] + (ne - 1u) * eb) + 1);
            at += g[at] + ne * eb;
        }
        len = (len + TICKS_BEAT - 1u) / TICKS_BEAT * TICKS_BEAT;
    }
    ps_len = len ? len : TICKS_BAR; ps_t0 = tr_tick + 1u; ps_which = (uint8_t)(s + 1u);
    tr_bpm_q8 = (uint32_t)iclamp((int32_t)mp_le16(g + 14), 300, 3000) * 256u / 10u;
    pz_setup(g);
    ps_g = g;
    return 1;
}
static const char *ps_name(uint32_t s) { return TR(s ? T_SONG_ROOM : T_SONG_JUKE); }   /* a song by its slot's role */
static int ps_newer(uint32_t s)                  /* (F8 stage 0) song s has parts, none in a layout this firmware plays (every one's
                                                    byte 11 neither 0 nor, from stage 1, the ADVANCED recording's 1): played, it is silence */
{
    uint32_t n = 0, at, k;
    const uint8_t *g = pr_song_get(s, &n);
    if (!g || !g[1]) return 0;
    for (at = g[0], k = 0; k < g[1] && at + 12u <= n; k++) {
        if (g[at + 11] == MPL_EVENTS || (g[at + 11] == MPL_BARS && g[21] == MPM_JUKEBOX_ADV)) return 0;
        at += g[at] + mp_le16(g + at + 4) * g[at + 6];
    }
    return 1;
}
static void ps_voice(uint32_t role, uint32_t inst, uint32_t note, uint32_t vel, uint32_t lvl, uint32_t snd)   /* (the interrupt; snd: the
                                                    jukebox's SOUND, the part's fifth setting) */
{
    uint32_t v = vel * (lvl + 1u) / 16u;         /* 0..127 */
    if (note >= 128u) {                          /* an unpitched sound: the jukebox's own little kit */
        switch ((note - 128u) % 4u) {
        case 0: sy_now(36, 220, W_SINE, 40u * v, 1, 0, 0, 0, 0); break;
        case 1: sy_now(60, 160, W_NOISE, 18u * v, 1, 20, 0, 0, 0); break;
        case 2: sy_now(0, 40, W_HAT, 8u * v, 1, 0, 0, 0, 0); break;
        default: sy_now(84, 60, W_SQUARE, 8u * v, 1, 10, 0, 0, 0); break;
        }
        return;
    }
    if (inst == MPI_JUKEBOX) { take_voice_s((int32_t)note, 1, 0, snd); return; }
    switch (role) {
    case MPR_BASS: sy_now((int32_t)note, 320, W_SAW, 22u * v, 2, 30, 0, 0, 0); break;
    case MPR_CHORDS: sy_now((int32_t)note, 600, W_SINE, 14u * v, 20, 120, 0, 0, 0); break;
    case MPR_HITS: sy_now((int32_t)note, 120, W_TRI, 24u * v, 1, 20, 0, 0, 0); break;
    default: mus_mel_voice((int32_t)note, 1, v * 2u, 0); break;
    }
}
static void mus_song_tick(uint32_t tick)         /* every tick, MUS_SONG: the notes of the song at this tick */
{
    const uint8_t *g = ps_g;
    uint32_t pos, at, k, e;
    if (av_on || av_prev) { av_tick(tick); return; }   /* (the ADVANCED recording's song: the dish's, or YOUR SONG at the jukebox) */
    if (!g || ps_len == 0u) return;
    pos = (tick - ps_t0) % ps_len;
    for (at = g[0], k = 0; k < g[1]; k++) {
        uint32_t hl = g[at], ne = mp_le16(g + at + 4), eb = g[at + 6];
        const uint8_t *ev = g + at + hl;
        if (!g[at + 11] && !(pz_on && g[at + 7] == MPX_ROOMHIT)) for (e = 0; e < ne; e++, ev += eb) {
            uint32_t t = mp_le16(ev);
            if (t > pos) break;
            if (t == pos) ps_voice(g[at + 1], mp_le16(g + at + 2), ev[2], ev[3], g[at + 8], g[at + 10] >= 5u ? g[at + 16] : 0u);
        }
        at += hl + ne * eb;
    }
}

/* ---------------------------------------------------------------- the MUSIC ROOM LOOP through the room's instruments
 * Out of the room (the jukebox plays it in the cave) the room's instruments are not running (rm.on 0) and nothing of
 * theirs is saved; the room is read out of the save again when Rock walks in (room_unpack). So its state here is the
 * song's own: the scale, the root, and for each part the place's laws, the hit's shape, the octave, level, pan and
 * effects as the song was kept, and each hit given to rm_voice as the room's loop gives it. Which instrument:
 *   one of the firmware's own (ROOTS, GEODE, RACK, SEAM): that one, even if a loaded instrument stands in its place now
 *   a loaded one (THE SPRING, 16 and up): that one, in whichever place it is loaded now; if it is in none (emptied,
 *   or the song came from another FM-1), the firmware's own instrument of the place it stood in plays its hits, with
 *   that instrument's first sound (a loaded instrument's sounds are its own: they mean nothing to another) */
static uint8_t pz_place[8], pz_own[8];           /* each part's place (255: not a room part); 1: the firmware's own instrument */
static uint32_t pz_done;                         /* the clock (ticks Q8) up to which hits are given out */
static uint32_t pz_hits, pz_stand;               /* (tests) hits given out; parts of a missing instrument */
static void pz_setup(const uint8_t *g)
{
    uint32_t at = g[0], k, i, any = 0;
    pz_on = 0; pz_done = 0;
    for (k = 0; k < g[1] && k < 8u; k++) { pz_place[k] = 255; if (g[at + 7] == MPX_ROOMHIT && g[at + 6] >= 6u && !g[at + 11]) any = 1; at += g[at] + mp_le16(g + at + 4) * g[at + 6]; }
    if (!any) return;
    rm.scale = (uint8_t)(g[20] < RSC_N ? g[20] : 0u); rm.root = (uint8_t)(g[19] % 12u); rm.tut = 0;
    mx.dive_on = 0; mx.stir_on = 0;
    for (i = 0; i < RI_N; i++) { rmx[i].mute = 0; rmx[i].solo = 0; }
    for (at = g[0], k = 0; k < g[1] && k < 8u; k++) {
        uint32_t ins = mp_le16(g + at + 2), ns = g[at + 10], p, q;
        const uint8_t *st = g + at + 12;
        if (g[at + 7] == MPX_ROOMHIT && g[at + 6] >= 6u && !g[at + 11]) {
            p = ns >= 14u ? st[13] % RI_N : ins >= MPI_ROOTS && ins <= MPI_SEAM ? ins - MPI_ROOTS : (uint32_t)RI_GEODE;
            pz_own[k] = 1;
            if (ins >= MPI_LOADED) {
                for (q = 0; q < RI_N; q++) if (place_loaded((int)q) && mi_on((int)q) && mb.id[MM_NSLOT + q] == ins) break;
                if (q < RI_N) { p = q; pz_own[k] = 0; } else pz_stand++;
            }
            if (ns >= 13u) {
                for (i = 0; i < 4u; i++) { ri[p].k[i] = st[i]; ri[p].env[i] = (uint8_t)imin(st[4 + i], 8); }
                ri[p].oct = (int8_t)iclamp((int32_t)st[8] - 2, -2, 2);
                rmx[p].echo = st[9]; rmx[p].rev = st[10]; rmx[p].drv = st[11]; rmx[p].tone = st[12];
            }
            rmx[p].lvl = g[at + 8]; rmx[p].pan = g[at + 9];
            pz_place[k] = (uint8_t)p; pz_on = 1;
        }
        at += g[at] + mp_le16(g + at + 4) * g[at + 6];
    }
}
static void pz_frame(void)                       /* every frame while the song plays: its room hits of the next 60 ms */
{
    const uint8_t *g = ps_g;
    uint32_t now, s10, end, a, b, at, k, e, len = ps_len;
    if (!pz_on || !g || !len) return;
    now = tr_now_q8(); s10 = tr_bpm_q8 * 96u / 6000u;   /* (ticks Q8 in 10 ms, as rm_frame) */
    if (!s10) return;
    end = now + s10 * 6u;
    if (!pz_done) pz_done = (ps_t0 - 1u) << 8;     /* (the first frame: from just before the song's tick 0) */
    if ((int32_t)(end - pz_done) > (int32_t)(TICKS_BAR << 9) || (int32_t)(end - pz_done) < 0) pz_done = now;
    a = (pz_done >> 8) + len - ps_t0; b = (end >> 8) + len - ps_t0;   /* (song ticks, a loop on: hits in (a, b] go out now) */
    if (b == a) return;
    for (at = g[0], k = 0; k < g[1] && k < 8u; k++) {
        uint32_t ne = mp_le16(g + at + 4), eb = g[at + 6];
        const uint8_t *ev = g + at + g[at];
        if (pz_place[k] != 255) for (e = 0; e < ne; e++, ev += eb) {
            uint32_t t = mp_le16(ev), x = mp_le16(ev + 4), T = a - a % len + t;
            int p = pz_place[k], kind = (int)(x & 15u);
            if (T <= a) T += len;
            if (T > b) continue;
            {
                int32_t d = (int32_t)(((T - len + ps_t0) << 8) - now) * 10 / (int32_t)s10;
                uint8_t keep = mi_up;
                if (pz_own[k]) { mi_up &= (uint8_t)~(1u << p); if (mp_le16(g + at + 2) >= MPI_LOADED) kind = RD_OWN[p]->ksnd[1 % RD_OWN[p]->nkind]; }
                rm_play_ev(p, kind, (int32_t)(x >> 4 & 63u), imin(ev[3] * 2, 255), (int32_t)(x >> 10 & 7u), (int32_t)(x >> 13 & 7u),
                           eb >= 8u ? imin(mp_le16(ev + 6), TICKS_BAR * 4u) : 0u, (uint32_t)imax(d, 0), s10);   /* (8 bytes: a held sound's ticks after) */
                mi_up = keep; pz_hits++;
            }
        }
        at += g[at] + ne * eb;
    }
    pz_done = end;
}

/* ---------------------------------------------------------------- KEEP AS A SONG (the dish's song, the pool's loop) */
static struct { uint8_t on, src, sel; } ks;        /* (on: asking before replacing the song there) */
static int ks_up(void) { return ks.on; }
/* KEEP AS A SONG: the jukebox's song is song 1, YOUR SONG; the room's loop song 2, the MUSIC ROOM LOOP (Ben,
 * 2026-11-26). Kept at once into an empty slot (or a damaged one); asked first before replacing one */
__attribute__((noinline)) static void ks_keep(int quiet)
{
    int32_t n;
    int r;
    if (ks.src == KS_LOOP) { room_pack(); n = pr_song_loop(pr_song, MP_SONG_MAX, ar_song_src()); }   /* (O25: the stones, if they play) */
    else n = pr_song_take(pr_song, MP_SONG_MAX);
    if (n > 0) pr_song_name(pr_song, ks.sel);
    r = n > 0 ? pr_song_put(ks.sel, pr_song, (uint32_t)n) : -1;
    if (quiet) ;
    else if (r == 0) { banner_show(TR(T_KS_KEPT), ps_name(ks.sel), 0); snd_chime(0); }
    else { banner_show("", TR(mp.locked ? T_PR_NEWER : T_KS_FAIL), 0); sfx(43, 0, 160, W_SQUARE, 900, 1, 90); }
#ifdef DINGHY_HOST
    printf("%6u ms  KEEP AS A SONG: %s as %s: %s (%d B)\n", fm1_ms, ks.src == KS_LOOP ? "the room's loop" : "the jukebox's song",
           ks.sel ? "MUSIC ROOM LOOP" : "YOUR SONG", r == 0 ? "kept" : "NOT kept", (int)n);
#endif
}
static void ks_open(int src)
{
    mp_scan();
    ks.src = (uint8_t)src; ks.sel = src == KS_LOOP ? 1u : 0u;
    if (pr_song_state(ks.sel) == 1) { ks.on = 1; snd_ui(79); }   /* (one there: asked first) */
    else { ks.on = 0; ks_keep(0); }
}
static int ks_tick(void)                         /* while it asks, every button and knob is its own: 1 (2: answered yes) */
{
    if (!ks.on) return 0;
    if (BDOWN(BTN_HOME) || BDOWN(BTN_REC)) { snd_ui(67); ks.on = 0; return 1; }
    if (BDOWN(BTN_PLAY) || BDOWN(BTN_SAVE)) { ks.on = 0; ks_keep(0); return 2; }   /* (2: kept, the dish leaves) */
    led_play_breathe = 1;
    return 1;
}
__attribute__((noinline)) static void ks_draw(void)   /* the question, over whatever is under it */
{
    int32_t x = 12, y = 62, w = 216, h = 100, ry, a = ts(2, 3);
    TCH_COVER();
    grect(x, y, w, h, th->panel); gbox(x, y, w, h, th->pad);
    gfit(120, y + 8, w - 16, TR(T_KS_TITLE), th->mute, ts(1, 2));
    gfit(120, y + 30, w - 16, ps_name(ks.sel), th->text, a);
    gblock(x + 8, y + 36 + 6 * a, w - 16, TR(T_KS_REPLACE), th->caps[0], 1, 1);
    ry = y + h - 4 - gblock_h(w - 16, TR(T_KS_YESNO), 1);
    gblock(x + 8, ry, w - 16, TR(T_KS_YESNO), th->mute, 1, 1);
    TCH_AT(x, ry - 2, w / 2, y + h - ry + 2, TCH_BTN, BTN_PLAY);   /* (touch: the foot's two halves, PLAY: yes and HOME: no) */
    TCH_AT(x + w / 2, ry - 2, w / 2, y + h - ry + 2, TCH_BTN, BTN_HOME);
}
/* ---------------------------------------------------------------- YOUR SONG and the jukebox's take: one song
 * (F3c, Ben 2026-11-26: "Drop YOUR SONG from the jukebox list"). The dish's take is what the jukebox plays over its own
 * tune; YOUR SONG is that take kept with the rock. Kept at the dish (PLAY: KEEP) they become the same song (asked
 * first when that replaces another YOUR SONG); at a start, a YOUR SONG the take is not (put back, or from another
 * firmware) becomes the take, if it has the take's shape. One it cannot be (another firmware's: notes off the take's 32
 * steps, more than one part) is played as it is (MUS_SONG) in the take's place in the list */
static int pr_note_key(int32_t note, uint8_t *key, int32_t *oct)   /* a note -> the lowest key (and octave) that plays it */
{
    static const int8_t OCT[5] = {0, 1, -1, 2, -2};
    int32_t i, k;
    for (i = 0; i < 5; i++) for (k = 0; k < AC_NKEY; k++)
        if (key_note(k) + 12 + 12 * OCT[i] == note) { *key = (uint8_t)k; *oct = OCT[i]; return 1; }
    return 0;
}
/* song g as the take: 1 if it has the take's shape (and, apply, the take is it now). Each part is the jukebox's voice in
   a SOUND (its fifth setting; none: GLASS), its notes in that SOUND; the effects are the first part's. A song of one part
   with four settings is a take from before SOUNDs, all GLASS */
static int pr_take_from(const uint8_t *g, int apply)
{
    uint32_t at = g[0], ne, eb, e, k, p, n = 0;
    const uint8_t *ev;
    uint8_t ks_[TAKE_MAX][2], kss[TAKE_MAX], qq[TAKE_SND_N][4];
    if (!g[1] || g[1] > TAKE_SND_N) return 0;
    for (p = 0; p < TAKE_SND_N * 4u; p++) qq[p / 4u][p % 4u] = (uint8_t)tk_qdef(p / 4u, p % 4u);
    for (p = 0; p < g[1]; p++) {
        uint32_t sn = g[at + 10] >= 5u && g[at + 16] < TAKE_SND_N ? g[at + 16] : 0u;
        if (g[at + 10] >= 11u) for (k = 0; k < 4u; k++) qq[sn][k] = (uint8_t)imin(g[at + 19 + k], 8);   /* (its SOUND QUALITIES) */
        if (g[at + 11] || mp_le16(g + at + 2) != MPI_JUKEBOX) return 0;
        ne = mp_le16(g + at + 4); eb = g[at + 6];
        if (!ne || n + ne > TAKE_MAX || eb < 4u) return 0;
        for (ev = g + at + g[at], e = 0; e < ne; e++, ev += eb, n++) {
            uint32_t t = mp_le16(ev);
            int32_t oct;
            if (t % TICKS_STEP || t >= 32u * TICKS_STEP || !pr_note_key(ev[2], &ks_[n][1], &oct)) return 0;
            ks_[n][0] = tk_pack(t / TICKS_STEP, oct); kss[n] = tk_es(sn, tk_vel_vol(ev[3]));   /* (its velocity: its VOLUME) */
            if (g[at + 7] == MPX_LENGTH && eb >= 6u) {   /* a length: held that long (to the nearest the take keeps); 0: rings out */
                uint32_t l = mp_le16(ev + 4);
                ks_[n][1] = (uint8_t)(ks_[n][1] | tk_lcode(l ? imax(1, (int32_t)(l + TICKS_STEP / 2u) / (int32_t)TICKS_STEP) : 0) << 5);
            }
        }
        at += g[at] + ne * eb;
    }
    if (!apply) return 1;
    for (e = 0; e < n; e++) { take_ev[e][0] = ks_[e][0]; take_ev[e][1] = ks_[e][1]; take_es[e] = kss[e]; }
    take_n = (uint8_t)n;
    take_bpm = (uint8_t)iclamp((int32_t)mp_le16(g + 14) / 10, 56, 164);
    at = g[0];
    if (g[at + 10] >= 4u) for (k = 0; k < 3u; k++) take_fx[k] = (uint8_t)imin(g[at + 12 + k], TAKE_FX_MAX);
    take_snd = (uint8_t)tk_es_snd(kss[n - 1u]);   /* (the keys: in the last part's SOUND) */
    take_efx = (uint8_t)(g[at + 10] >= 6u && g[at + 17] < EF_N ? g[at + 17] : 0u);
    take_fx[TAKE_EL] = (uint8_t)(take_efx && g[at + 10] >= 7u ? imin(g[at + 18], TAKE_FX_MAX) : TAKE_FX_MAX);   /* (the seventh:
                                                    the EFFECT's level; absent, 8) */
    if (g[at + 10] >= 4u && g[at + 15]) take_old_chorus(g[at + 15]);   /* (a song kept before it, with the chorus up) */
    for (k = 0; k < TAKE_SND_N * 4u; k++) take_q[k / 4u][k % 4u] = qq[k / 4u][k % 4u];
    return 1;
}
/* is the take YOUR SONG (the same notes, tempo and effects; the name aside)? */
static int pr_take_is(const uint8_t *g, uint32_t n)
{
    int32_t m = pr_song_take(pr_song, MP_SONG_MAX);
    uint32_t i;
    if (m <= 0 || (uint32_t)m != n) return 0;
    for (i = 0; i < n; i++) if ((i < 2u || i >= 14u) && pr_song[i] != g[i]) return 0;
    return 1;
}
static int pr_juke_there(void) { return take_n || pr_song_get(0, 0); }   /* YOUR SONG is in the jukebox's list */
static int pr_juke_alien(void) { const uint8_t *g = pr_song_get(0, 0); return g && !pr_take_from(g, 0); }   /* (played as it is) */
static void pr_juke_boot(void)                   /* (pr_boot) YOUR SONG kept with the rock is the take */
{
    uint32_t n = 0;
    const uint8_t *g = pr_song_get(0, &n);
    if (g && !pr_take_is(g, n) && pr_take_from(g, 1)) {
#ifdef DINGHY_HOST
        uint32_t k;
        printf("%6u ms  profile: YOUR SONG is the jukebox's take again (%u notes)", fm1_ms, (unsigned)take_n);
        for (k = 0; k < take_n; k++) if (tk_len(take_ev[k])) break;
        if (k < take_n) { printf(", held"); for (k = 0; k < take_n; k++) printf(" %u", (unsigned)tk_len(take_ev[k])); }
        for (k = 0; k < take_n; k++) if (tk_es_snd(take_es[k])) break;
        if (k < take_n) { printf(", sounds"); for (k = 0; k < take_n; k++) printf(" %s", TK_SND_NAME[tk_es_snd(take_es[k])]); }
        if (take_efx) printf(", effect %s", TK_EFX_NAME[take_efx % EF_N]);
        if (take_efx && take_fx[TAKE_EL] < TAKE_FX_MAX) printf(", level %u", (unsigned)take_fx[TAKE_EL]);
        for (k = 0; k < take_n; k++) if (tk_es_vol(take_es[k]) != TK_VOL_MAX) break;
        if (k < take_n) { printf(", volumes"); for (k = 0; k < take_n; k++) printf(" %u", (unsigned)tk_es_vol(take_es[k])); }
        for (k = 0; k < TAKE_SND_N; k++) if (tk_q_moved(k)) printf(", qualities %s %u %u %u %u", TK_SND_NAME[k], (unsigned)take_q[k][0], (unsigned)take_q[k][1], (unsigned)take_q[k][2], (unsigned)take_q[k][3]);
        printf("\n");
#endif
    }
}
/* (the dish, PLAY: KEEP) a YOUR SONG there that is not this take: asked first (ks_tick answers 2 on yes). 1: asking */
static int pr_keep_asks(void)
{
    uint32_t n = 0;
    const uint8_t *g;
    mp_scan();
    g = pr_song_get(0, &n);
    if (pr.guest || mp.none || mp.locked || !g || pr_take_is(g, n)) return 0;
    ks.src = KS_TAKE; ks.sel = 0; ks.on = 1; snd_ui(79);
#ifdef DINGHY_HOST
    printf("%6u ms  keep: asked before replacing YOUR SONG (made in %u)\n", fm1_ms, (unsigned)g[21]);
#endif
    return 1;
}
/* (arcave.c, the song kept at the dish) the take is YOUR SONG from now: written if it is not already (asked first
 * by pr_keep_asks when it replaced one) */
static void pr_juke_keep(void)
{
    uint32_t n = 0;
    const uint8_t *g;
    mp_scan();
    g = pr_song_get(0, &n);
    if (pr.guest || mp.none || mp.locked || !take_n || (g && pr_take_is(g, n))) return;
    ks.src = KS_TAKE; ks.sel = 0; ks_keep(1);
}

/* ---------------------------------------------------------------- the link (ac_remote.h, protocol 5) */
/* what=0 the live profile's record, 1 the songs', 2..4 a sector of the place as it is (its first 0xF00 bytes, for a
 * damaged place): *p its bytes, the length (0: none) */
static uint32_t pr_rec(uint32_t what, const uint8_t **p)
{
    int i;
    mp_scan();
    if (mp.none) { *p = 0; return 0; }
    if (what >= 2u) { *p = prof_at((what - 2u) % MP_NSEC * MP_SECT); return *p ? MP_END : 0u; }
    i = what ? mp.songs : mp.prof;
    *p = i >= 0 ? prof_at((uint32_t)i * MP_SECT) : 0;
    return i >= 0 ? mp.s[i].hlen + (uint32_t)mp.s[i].blen : 0u;
}
/* a piece from the page: 65 the profile's body (the rock put back), 66 / 67 song 1 / 2 (n 0: emptied). 1 kept; 2 too
 * long; 3 damaged; 4 not this game's to write (a newer format here, or a section it must understand) */
static int pr_piece(uint32_t kind, const uint8_t *p, uint32_t n)
{
    int r;
    mp_scan();
    if (mp.none) return 3;
    if (kind == 65u) {
        if (!mp_body_ok(p, n)) return 3;
        if (!mp_body_mine(p, n) || mp.locked || pr.guest) return 4;
        if (n > MP_BODY_MAX) return 2;
        r = mp_put(MPK_PROFILE, p, n);
        if (r == 0) { uint32_t i; for (i = 0; i < n; i++) pr_body[i] = p[i]; pr_n = n; pr.crc = mp_crc(~0u, pr_body, pr_n); mp.hold = 0; }
#ifdef DINGHY_HOST
        printf("%6u ms  profile: put back from the page (%u B): %s\n", fm1_ms, n, r == 0 ? "kept" : "NOT kept");
#endif
        return r == 0 ? 1 : 3;
    }
    if (kind == 66u || kind == 67u) {
        if (mp.locked || pr.guest) return 4;
        r = pr_song_put(kind - 66u, p, n);
#ifdef DINGHY_HOST
        printf("%6u ms  profile: song %u from the page (%u B): %s\n", fm1_ms, kind - 65u, n, r == 0 ? "kept" : r == -2 ? "too long" : "NOT kept");
#endif
        return r == 0 ? 1 : r == -2 ? 2 : 3;
    }
    return 3;
}
