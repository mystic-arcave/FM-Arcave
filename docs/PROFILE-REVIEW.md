# Review of PROFILE.md and ACCOUNT.md (prompt R3)

Made 2026-11-26 overnight by a separate Opus reviewer (prompt R3 in `next-round-prompts.md`; Fable usage was low),
reading the two documents and checking claims against the code. No file was changed by the review. Points 1-5 were
sent back to the session that wrote PROFILE.md to fix in the document; points 6-10 can be settled during the build.

**Checked and holding:** an update writes only the app area and the staging area (`FL_OTA_LO/HI` 0xE0000-0xE5000 in
`hal/fm1_flash_map.h`); upstream Dinghy 0.4 (7c31bb2) stops its guard at 0xB7000, and `BANK_HI` 0xE0000 came with
0.29; `ldr_records_drop` reads at `s - 0x100`, so an erased last 256 bytes is safe; slot 6 at 28 KiB ends at 0xDA000;
writing the magic last matches `area_save`. Sizes: 24 + 4x25 + 256x6 = 1,660 B for a full room loop.

## Fix in the format before building

1. **An older firmware can erase a newer one's records** (sections 2-5). A record of an unknown kind is treated as
   damaged and its sector reused. Fix: a record with a good CRC and an unknown kind is live and never written over;
   if any sector holds `MAPR` with a format higher than the firmware knows, it writes nothing anywhere in the place;
   promise that head bytes 0-7 (magic, format, kind, slot, head length) never move.
2. **Going back to 0.29 can erase half the place** (sections 1, 6). 0.29's bank ends at 0xDD000 (`fm_arcave.c:7`)
   and `mb_poll` in `ac_slots.h` erases a whole slot before a load or an empty, so loading the room's fourth place
   under 0.29 erases 0xDA000-0xDCFFF, possibly both the live profile and its previous copy. Fix: the site's MACHINES
   page refuses or warns about the fourth place when the bank info says format 2; keep the profile id and language
   in `prof_save_t.rsv` beside the stamp so the mirror can rebuild the whole rock.
3. **Private sections cannot be shared between firmwares** (record table). Tags 0x60-0x7F, "each tag once": two
   firmwares using 0x60 cannot both be stored. Fix: a private tag may repeat, told apart by firmware number, or one
   0x60 section with an entry per firmware.
4. **The write-place and generation rules are loose, and they are part of the format** (section 5). The order of
   sector choice contradicts itself; it is unclear whether damaged records count for "highest generation"; an
   erase cut off by power leaves an old copy with magic and a bad CRC, which would show "PUT BACK" though nothing was
   lost. Fix: the order is no magic, then valid but not live (lowest generation), then damaged; take generations
   from valid records only; always erase before writing; show the banner only when no valid record of that kind is
   newer than the damaged one.
5. **Putting a rock back fights the generations** (section 9, section 6 SAVES, choice 9). Bytes copied as they are
   carry a lower generation than what is in the place and are ignored or mixed. Fix: a put-back goes through
   `mp_write` with a new generation, or replaces all six sectors as one set (erase all, then write). Settle before
   `saves.js` and `ac_remote.h` are written.

## Settle during the build

6. **The mirror merge drops tickets** (section 6): tickets earned or spent under 0.29 are lost. Keep tickets and
   `won` as they were at the stamp in `rsv` (11 bytes free) and apply the difference.
7. **The head cannot grow as section 3 says**: the CRC covers fixed bytes 4-19. Put the CRC at a fixed place,
   covering bytes 4 to head length - 1 (without the CRC) plus the body.
8. **The profile id has no source of randomness**: no random generator found in `platform.c` or `arcave.c`. Name the
   source (time of the first key press mixed with a chip id or ADC noise). The account server refuses an id already
   bound and never treats an id as proof.
9. **Account takeover** (ACCOUNT.md): changing the email needs only the new address; a sign-in link that works on a
   GET is used up by mail scanners. Fix: a code from the old address too, or a 7-day undo link; the link opens a page
   whose button sends a POST.
10. **Name squatting and a forgeable claimed mark** (ACCOUNT.md): "3 accounts per email" is beaten by `a+1@` and
    Gmail dots, so normalise addresses and cap new claims a day. The ACCOUNT section is plain profile bytes, so a
    claimed name can be written by hand. Either the server signs id + name and the game checks it, or the mark shows
    only on the player's own card (choice 3 already recommends that). Folding 2/Z, 4/A, 7/T, 1/L is a preference.

The reviewer agrees with PROFILE.md's own finding that the language pack's header should carry a firmware number:
free now, before any pack ships, costly after. The stock firmware's use of 0x97000-0xDFFFF is rightly marked unknown.

**Verdict:** with points 1-5 fixed in the document, the format is fine to build.
