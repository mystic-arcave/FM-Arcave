/* SPDX-License-Identifier: GPL-3.0-only */
/* THE LAUNCHER (ac_launch.h): its slots in and out of the room's save (here, after room_save_t: ac_hall.h) */

/* ---------------------------------------------------------------- the save */
/* the room into its save: the slots' bytes where the loop was */
static void lch_pack(room_save_t *s)
{
    uint8_t *d = (uint8_t *)&s->loop_n;
    int k;
    for (k = 0; k < LCH_PX; k++) d[k] = lch_px[k];
}
/* out of the save. ver 4: the slots as kept. ver 3 (a room from before THE LAUNCHER): its loop cut into a slab an
   instrument in its slot 1, as long as the loop was (8 bars: the first 4) */
static void lch_unpack(const room_save_t *s)
{
    int k, i;
    lch.keep = 0; lch.over = 0; lch.kd = 0;
    for (i = 0; i < RI_N; i++) { lch.cur[i] = 0; lch.want[i] = LCH_NONE; lch.del[i] = 0; lch.lost[i] = 0; }
    if (s && s->ver == 4u && ((const uint8_t *)&s->loop_n)[0] == LX_VER) {
        const uint8_t *d = (const uint8_t *)&s->loop_n;
        for (k = 0; k < LCH_PX; k++) lch_px[k] = d[k];
        for (k = 0; k < 16; k++) if (lx_type(k) > LT_AMBER || lx_used() > LCH_PX) { lx_reset(); break; }
        for (k = 0; k < 16; k++) if (lx_type(k) == LT_SLAB && (lx_len16(k) < 1 || lx_len16(k) > 64)) { lx_reset(); break; }
    } else if (s && s->ver == 3u) {
        rev_t *old = (rev_t *)(void *)lch_ring;   /* (the ring is empty while the room opens: the old loop is read from it) */
        uint32_t L, nb = s->bars == 1 || s->bars == 2 || s->bars == 8 ? s->bars : 4;
        int n = imin(s->loop_n, RL_N), cut = 0;
        for (k = 0; k < n; k++) old[k] = s->loop[k];
        lx_reset();
        if (nb > 4u) nb = 4u;
        L = nb * TICKS_BAR;
        for (i = 0; i < RI_N; i++) {
            int c = 0, w = 0;
            uint8_t *p;
            for (k = 0; k < n; k++) if ((old[k].ik >> 4) == i && (int)(old[k].ik & 15u) < ri_nsnd(i)) { if (old[k].t < L) c++; else cut++; }
            if (!c || !(p = lx_make(i * 4, LT_SLAB, c, (int)(L / TICKS_STEP)))) continue;
            for (k = 0; k < n; k++) {             /* (in the order of their places in the bar) */
                const rev_t *e = &old[k];
                lph_t h;
                if ((e->ik >> 4) != i || (int)(e->ik & 15u) >= ri_nsnd(i) || e->t >= L) continue;
                h.t = e->t; h.len = (uint16_t)(TK_LEN[RV_LEN(e)] * TICKS_STEP); h.ik = e->ik; h.deg = (uint8_t)RV_DEG(e); h.vel = e->vel; h.sq = (uint8_t)(RV_SIZE(e) << 4 | RV_QUAL(e));
                lx_put(p + w * LX_HIT, &h); w++;
            }
        }
        for (k = 0; k < LCH_RN; k++) lch_ring[k].vel = 0;
#ifdef DINGHY_HOST
        printf("%6u ms  LP an old room: its loop of %d hits (%u bars) cut into slabs in slot 1:%s%s%s%s%s\n", fm1_ms, n, (unsigned)nb,
               lx_type(0) ? " ROOTS" : "", lx_type(4) ? " GEODE" : "", lx_type(8) ? " RACK" : "", lx_type(12) ? " SEAM" : "", cut ? " (some past bar 4 left out)" : "");
#endif
    } else lx_reset();
    { static const uint8_t NB[3] = {1, 2, 4}; lch.n = NB[lch_px[1] % 3u]; }
}
/* THE PATH written out for KEEP AS A SONG: the room s as a room of ver 3 whose loop is the path's stones, bar by bar
   (each slab from where its run of stones began; drops and water are live, so nothing of them); 0: nothing on it */
static int lch_song_out(room_save_t *t, const room_save_t *s)
{
    int l, b, k, n = 0, cut = 0;
    if (!ar.len || !lch_path_any()) return 0;
    *t = *s; t->ver = 3; t->bars = ar.len;
    for (b = 0; b < ar.len; b++) for (l = 0; l < RI_N; l++) {
        int v = ar.st[l][b] & 7, sl = l * 4 + v - 1, r0 = b;
        uint32_t L, o0;
        if (!v || lx_type(sl) != LT_SLAB) continue;
        while (r0 > 0 && (ar.st[l][r0 - 1] & 7) == v) r0--;   /* (its run began there) */
        L = lx_ticks(sl); o0 = (uint32_t)(b - r0) * TICKS_BAR % L;
        for (k = 0; k < lx_n(sl); k++) {
            lph_t h;
            uint32_t o, lc;
            rev_t *e;
            lx_hit(sl, k, &h);
            if (h.t >= L) continue;              /* (a slab's margins are not heard) */
            o = (h.t + L - o0) % L;
            if (o >= TICKS_BAR) continue;
            if (n >= RL_N) { cut++; continue; }
            lc = h.len ? tk_lcode((uint32_t)imax(1, (h.len + TICKS_STEP / 2u) / TICKS_STEP)) : 0u;
            e = &t->loop[n++];
            e->t = (uint16_t)(b * TICKS_BAR + o); e->ik = h.ik; e->deg = (uint8_t)(h.deg | (lc & 4u) << 4); e->vel = h.vel;
            e->sq = (uint8_t)(h.sq | (lc & 1u) << 3 | (lc & 2u) << 6);
        }
    }
    t->loop_n = (uint16_t)n;
#ifdef DINGHY_HOST
    printf("%6u ms  KEEP AS A SONG: the path written out, %u bars, %d hits%s\n", fm1_ms, (unsigned)ar.len, n, cut ? " (some cut)" : "");
#endif
    if (cut) rm_say("THE PATH", "TOO MANY HITS: CUT");
    return n > 0;
}
