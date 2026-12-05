/* SPDX-License-Identifier: GPL-3.0-only */
/* A carol played (docs/WINTER.md, wn_carols.h): mus_juke's own way with a tune, part for part (the pad, the bass, the
 * arpeggio, the drums, the lead, what a machine's player leans on, CRYSTAL ROAD's song and its demo), read from a
 * carol's chords and melody. Whatever the game or a machine reads of the tune is told exactly as mus_juke tells it
 * (mz_at, mz_hit: ac_mz.h); only the notes are the carol's. Included by ac_music.h right before mus_juke, only when
 * AC_WINTER is 1; mus_juke hands a carol's sixteenth here. Runs in the audio interrupt. */

static int32_t car_arp_dd(const song_t *g, const carol_t *cr, uint32_t fs, uint32_t bar)   /* the arpeggio at step fs: a step of the scale */
{
    int32_t ch[3], d;
    char c = g->arp[fs % 16u];
    if (c < '0' || c > '3') return MUS_NONE;
    car_chord(cr, fs, ch);
    d = c == '3' ? ch[0] + 7 : ch[c - '0'];
    if (bar % 16u >= 8u && (fs & 4u)) d += 7;    /* the second half of the phrase climbs */
    return d;
}
static void mus_carol(uint32_t step)
{
    static const uint8_t GL[2][5] = {{0, 1, 2, 4, 5}, {0, 2, 3, 4, 6}};   /* (the glints: the scale's five that never grate) */
    const song_t *g = &SONGS_W[mus_track % JUKE_N];
    const carol_t *cr = &CAROLS[mus_track % JUKE_N];
    uint32_t bar, s, phrase, k, ss = step - mus_step0, len = cr->bars * 16u, fs;
    int32_t ch[3], d, sharp;
    int quiet, solo, insong;
    char c;
    uint32_t nB = 0, nA = 0, nD = 0, nL = 0, nO = 0, nH = 0, nS = 0;
    step = ss;
    fs = (uint32_t)(((int32_t)ss % (int32_t)len + (int32_t)len) % (int32_t)len);   /* (before its bar 0: the form's last bars, leading in) */
    if (mus_demo && mus_chart_n) {               /* the demo: round with the song, the bar between it the form's last */
        uint32_t cs = mus_cs(ss);
        step = cs < mus_chart_n ? cs : 15u * 16u + (cs - mus_chart_n);
        fs = cs < mus_chart_n ? cs % len : len - 16u + (cs - mus_chart_n) % 16u;
    }
    bar = step / 16u; s = step % 16u; phrase = bar % 16u;
    car_chord(cr, fs, ch);
    quiet = phrase >= 12u;
    solo = mus_charted(ss);
    insong = mus_in_song(ss) || mus_duo;
    mz_levels();
    if (!insong && !mus_demo) { nB = mz_lv[MZN_BASS]; nA = mz_lv[MZN_ARP]; nD = mz_lv[MZN_DRUMS]; nL = mz_lv[MZN_LEAD]; nO = mz_lv[MZN_OPEN]; nH = mz_lv[MZN_HUSH]; nS = mz_lv[MZN_SPARK]; }
    if (nH) quiet = 1;
    mz_at((step & 255u) | (uint32_t)quiet << 8 | (uint32_t)(mus_track % JUKE_N) << 9 | ((uint32_t)car_deg(g, ch[0]) & 127u) << 16);
    if (!(s & 3u) && g->pad) {                   /* the pad: at the bar, and wherever the chord moves; as long as the chord stays */
        const char *cs = cr->chord;
        uint32_t fb = fs / 4u;
        if (!(fb & 3u) || cs[fb] != cs[fb - 1u]) {
            uint32_t beat_ms = 60000u / (tr_bpm_q8 >> 8), nb = 1;
            while (((fb + nb) & 3u) && cs[fb + nb] == cs[fb]) nb++;
            for (k = 0; k < 3u; k++) {
                sy_now(car_deg(g, ch[k] + 7), beat_ms * nb + (nb >= 4u ? 600u : 250u), W_SINE, g->pad * 40u, beat_ms * nb / 4u, 40, -4, (int32_t)k * 30 - 30, 0);
                if (nb >= 4u) sy_now(car_deg(g, ch[k] + 7), beat_ms * nb + 600u, W_TRI, g->pad * 16u, beat_ms * nb / 4u, 0, 5, 30 - (int32_t)k * 30, 0);
            }
            mz_hit(MZ_PAD, car_deg(g, ch[0] + 7));
        }
    }
    if (nO && !(s & 3u)) MZ_NOTE(car_deg(g, ch[(s >> 2) % 3u] + 14), 800, W_SINE, 400u + 800u * nO / 255u, 120, 200, 0, (s & 4u) ? 30 : -30, 0);
    c = g->bass[s];
    if (c == 'o') { sy_now(car_deg(g, ch[0]) - 12, 420, W_SINE, 5200, 6, 0, 0, 0, 0); mz_hit(MZ_BASS, car_deg(g, ch[0]) - 12); }
    else if (c == 'q') { sy_now(car_deg(g, ch[2]) - 12, 300, W_SINE, 4200, 6, 0, 0, 0, 0); mz_hit(MZ_BASS, car_deg(g, ch[2]) - 12); }
    if (nB) {
        if (c == 'o' || c == 'q') MZ_NOTE(car_deg(g, ch[c == 'o' ? 0 : 2]), 300, W_TRI, 600u + 1200u * nB / 255u, 4, 60, 0, 0, 0);
        else if ((s & 7u) == 6u || (nB >= MZ_MORE && (s & 7u) == 2u)) {
            int32_t n = car_deg(g, ch[(s & 7u) == 6u ? 1 : 2]) - 12;
            MZ_NOTE(n, 280, W_SINE, 2000u + 2200u * nB / 255u, 6, 0, 0, 0, 0); mz_hit(MZ_BASS, n);
        }
    }
    d = car_arp_dd(g, cr, fs, bar);
    if (d != MUS_NONE) {
        sy_now(car_deg(g, d) + 12, 260, g->arp_wave, (g->arp_wave == W_SQUARE ? 800u : 1500u) * (insong ? 5u : 10u) / 10u, 4, 90u + nO * 100u / 255u, 0, (s & 2u) ? 28 : -28, 0);
        mz_hit(MZ_ARP, car_deg(g, d) + 12);
    }
    if (nA) {
        if (d != MUS_NONE) MZ_NOTE(car_deg(g, d) + 24, 200, W_SINE, 500u + 900u * nA / 255u, 3, 130, 0, (s & 2u) ? -34 : 34, 0);
        else if (nA >= MZ_MORE && (s & 1u) && (d = car_arp_dd(g, cr, fs ? fs - 1u : len - 1u, (step - 1u) / 16u)) != MUS_NONE)
            MZ_NOTE(car_deg(g, d) + 12, 160, g->arp_wave, (g->arp_wave == W_SQUARE ? 400u : 750u), 4, 120, 0, (s & 2u) ? 28 : -28, 0);
    }
    if (!quiet) {
        if (g->kick[s] == 'x') { sy_now(47, 230, W_SINE, 9000, 1, 0, 0, 0, 65010); mz_hit(MZ_KICK, 0); }
        if (g->snare[s] == 'x') { sy_now(100, 150, W_NOISE, 2300, 1, 40, 0, 0, 0); sy_now(57, 90, W_TRI, 2000, 1, 0, 0, 0, 65200); mz_hit(MZ_SNARE, 0); }
        if (g->hat[s] == 'x') { sy_now(0, 45, W_HAT, (s & 3u) ? 700 : 1100, 1, 0, 0, 20, 0); mz_hit(MZ_HAT, 0); }
        if (g->hat[s] == 'j') {                  /* a sleigh bell: the hat's hiss and a small high ring, two pitches by turns */
            sy_now(0, 70, W_HAT, 800, 1, 50, 0, -20, 0);
            sy_now((s & 4u) ? 108 : 103, 100, W_SINE, 560, 1, 90, 9, (s & 4u) ? -26 : 26, 0);
            mz_hit(MZ_HAT, 0);
        }
        if (phrase == 15u && s >= 12u) { sy_now(100, 90, W_NOISE, 1500 + (s - 12u) * 400u, 1, 30, 0, 0, 0); mz_hit(MZ_SNARE, 0); }   /* a fill */
    }
    if (nD && !nH) {
        if (quiet || (g->hat[s] != 'x' && g->hat[s] != 'j')) { MZ_NOTE(0, 35, W_HAT, 400u + 450u * nD / 255u, 1, 0, 0, -20, 0); mz_hit(MZ_HAT, 0); }
        if (nD >= MZ_MORE && s >= 14u) { MZ_NOTE(100, 70, W_NOISE, 700u + (s - 14u) * 400u, 1, 30, 0, 0, 0); mz_hit(MZ_SNARE, 0); }
    }
    d = car_mel(cr, fs, &sharp);                 /* the lead: the carol's own melody, each note until the next (a bar at the most) */
    if (d != MUS_NONE && !insong) {
        int32_t p = mus_ladder(g, d) + 12 + sharp, sh2;
        uint32_t gap = 1, lw = g->lead_wave;
        while (gap < 16u && car_mel(cr, (fs + gap) % len, &sh2) == MUS_NONE) gap++;
        sy_now(p, (uint32_t)imin((int32_t)(gap * 15000u / (tr_bpm_q8 >> 8)) + 140, 900), lw, lw == W_SINE ? 2600u : lw == W_TRI ? 2100u : 1050u, 6, 110u + nO * 90u / 255u, 0, 0, 0);
        sy_now(p + 12, 220, W_SINE, 620, 2, 170, 0, 24, 0);   /* (a bell an octave over it) */
        mz_hit(MZ_LEAD, p);
#if defined(DINGHY_HOST) && defined(AC_TEST_TRACK)
        printf("%6u ms  carol %u: step %u note %d for %u\n", fm1_ms, (unsigned)(mus_track % JUKE_N), (unsigned)fs, (int)p, (unsigned)gap);   /* (tests/winter_songs.sh) */
#endif
        if (nL) {                                /* MZN_LEAD: a second voice a third over it; from MZ_MORE up its octave too */
            MZ_NOTE(mus_ladder(g, d + 2) + 12, 480, lw, (lw == W_SINE ? 2300u : 1000u) * (160u + nL) / 510u, 10, 150, 0, 36, 0);
            if (nL >= MZ_MORE) MZ_NOTE(p + 12, 400, W_SINE, 400u + 600u * nL / 255u, 10, 170, 0, -36, 0);
        }
    }
    if (nS && (s & 1u)) {
        uint32_t h = ihash(step * 37u + 11u);
        if ((h & 255u) < 70u + nS * 3u / 4u) MZ_NOTE(car_deg(g, 14 + GL[g->minor & 1u][(h >> 8) % 5u]) + 12, 170, W_SINE, 700u + 900u * nS / 255u, 2, 180, 0, (h & 0x4000u) ? 44 : -44, 0);
    }
    if (solo && mus_demo) {                      /* the demo: the player's note, played as a perfect player would */
        int32_t p, part;
        if (mus_note_at(mus_track, mus_cs(ss), &p, &part) != MUS_NONE) mus_mel_voice(p, 1, 256, 0);
    }
    if (insong && !solo && !mus_duo && mus_cs(ss) < mus_chart_n) {   /* a note of the melody this mode leaves out: the tune plays it, softly */
        int32_t p, part;
        if (mus_note_at(mus_track, mus_cs(ss), &p, &part) != MUS_NONE) mus_mel_voice(p, 1, 80, 0);
    }
}
