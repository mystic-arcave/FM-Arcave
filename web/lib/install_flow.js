// SPDX-License-Identifier: GPL-3.0-only
// The install page's second step (web/install/index.html; docs/MACHINES.md, "The installer"): once FM-ARCAVE runs, the
// machines go into the ledges' slots and the instruments the player chose into the music room's, each sent and checked
// by the FM-1, before the page says DONE. The firmware no longer carries CRYSTAL ROAD, JUICE WORKS and NIGHT BLOOM
// (machines.js: info.builtin), so a ledge whose machine is one of them gets that machine's file; an FM-1 still
// carrying one is only told to show it.
//   isArcave(id)               the identity an FM-1 answers the updater with is one of FM-ARCAVE's (FM-1_272283; up to 0.33 FM-1_96N to FM-1_989)
//   Bar(set, shares)           the one bar: phases with fixed shares, never backwards, 100 only by done()
//   shares({ fw, lang, machines, bt })   the phases of an install (or of the machines alone, fw false)
//   picksFrom(info)            what stands on each ledge and in each place now, as CHOOSE starts from it
//   plan(info, picks, cat, file, fresh)   what is to be done on an FM-1 whose bank is info: picks null is KEEP (and a fresh
//                              FM-1): every ledge without a working machine gets the machine its save puts there (on a
//                              new save CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM), places as they are; fresh (a new install):
//                              NEW_SET in place of those three. Else picks.ledges[i]
//                              a machine's number, picks.places[j] "own" or an instrument's number (null: as it is)
//   machinesIn(o)              the plan carried out on an FM-1, each one checked, a failed one sent again once by
//                              itself and then as often as the player asks (o.failed answers "retry" or "skip")
import { parseFile, fits, ST, OWN, OWN_INST } from "../emu/machines.js";

export const isArcave = (id) => !!id && /^FM-1_(272283|9[6-8]\d)$/.test(id.text || "");
export const carried = (info, k) => k >= 0 && k < 3 && !!(info.builtin & (1 << k));

// ---------------------------------------------------------------- the bar
// shares: [[phase, weight], ...]. to(phase, f) puts the bar at f (0..1) of that phase's share; it never goes back and
// stops short of 100 until done(): DONE is said only once the last machine is checked
export class Bar {
  constructor(set, shares) {
    this.set = set; this.v = 0; this.at = {}; let a = 0;
    for (const [k, w] of shares) { this.at[k] = [a, a + w]; a += w; }
    this.total = a || 1;
  }
  to(k, f = 0) {
    const s = this.at[k]; if (!s) return;
    const v = Math.min(99, (s[0] + (s[1] - s[0]) * Math.max(0, Math.min(1, f))) * 100 / this.total);
    if (v > this.v) { this.v = v; this.set(v); }
  }
  done() { this.v = 100; this.set(100); }
}
// (weights as rough seconds: the firmware about two and a half minutes by USB, the restart, a language pack; the
// machines a share that grows by Bluetooth, where each piece waits on the radio)
export function shares({ fw = true, lang = false, machines = 3, bt = false } = {}) {
  const s = [];
  if (fw) s.push(["loader", 6], ["write", 150], ["restart", 15]);
  if (lang) s.push(["lang", bt ? 40 : 10]);
  s.push(["machines", Math.max(1, machines) * (bt ? 40 : 8)]);
  return s;
}

// ---------------------------------------------------------------- what to do
export function picksFrom(info) {
  return {
    ledges: info.slots.map((s) => (s.shows === "loaded" ? s.id : s.own)),
    places: info.places.map((s) => (s.shows === "loaded" ? s.id : "own")),
  };
}
// what a new install brings onto ledges 1-3: SLING BELLS in CRYSTAL ROAD's place since 0.33 (Ben, 2026-12-16), then JUICE
// WORKS and NIGHT BLOOM. Only where the save has the ledge as it came, and the site has the file; an FM-1 that had
// FM-ARCAVE keeps the machines it had
export const NEW_SET = [18, 1, 2];
const nameOf = (cat, k) => (cat.find((m) => m.id === k) || {}).name || OWN[k] || "#" + k;
// jobs: { kind: "ledge" | "place", i, name, act: "load" | "choose" | "loaded" | "own", entry, f (the parsed file), which,
// bytes } in the order they are done: the ledges first (the lock ends as soon as one stands), then the places
export async function plan(info, picks, cat, file, fresh = false) {
  const jobs = [], mc = cat.machines || [], ic = cat.instruments || [];
  for (let i = 0; i < info.nslot; i++) {
    const s = info.slots[i];
    const working = s.shows === "loaded" || carried(info, s.own);
    let want = picks ? picks.ledges[i] : working ? null : s.own;
    if (want === null || want === undefined) continue;
    if (!picks && fresh && s.own === i && mc.some((m) => m.id === NEW_SET[i] && m.fm1)) want = NEW_SET[i];
    const name = nameOf(mc, want);
    if (carried(info, want)) {                         // (an FM-ARCAVE that still carries it: shown, nothing sent)
      if (!(s.shows === "own" && s.own === want)) jobs.push({ kind: "ledge", i, name, act: "choose", which: want, bytes: 0 });
      continue;
    }
    const entry = mc.find((m) => m.id === want && m.fm1);
    if (!entry) { jobs.push({ kind: "ledge", i, name, act: "load", entry: null, bytes: 0 }); continue; }
    const f = await file(entry);
    if (s.shows === "loaded" && s.id === f.id && s.ver >= f.ver) continue;   // (it stands there already)
    if (s.st === ST.OK && s.id === f.id && s.ver >= f.ver && info.runs) jobs.push({ kind: "ledge", i, name, act: "loaded", entry, f, bytes: 0 });
    else jobs.push({ kind: "ledge", i, name, act: "load", entry, f, bytes: f.img.length });
  }
  for (let j = 0; picks && j < info.nplace; j++) {
    const s = info.places[j], want = picks.places[j];
    if (want === null || want === undefined) continue;
    if (want === "own") {
      if (s.shows === "loaded") jobs.push({ kind: "place", i: j, name: OWN_INST[j] || "ITS OWN", act: "own", bytes: 0 });
      continue;
    }
    const entry = ic.find((m) => m.id === want && m.fm1), name = (ic.find((m) => m.id === want) || {}).name || s.name || "#" + want;
    if (!entry) { jobs.push({ kind: "place", i: j, name, act: "load", entry: null, bytes: 0 }); continue; }
    const f = await file(entry);
    if (s.shows === "loaded" && s.id === f.id && s.ver >= f.ver) continue;
    if (s.st === ST.OK && s.id === f.id && s.ver >= f.ver && info.runs) jobs.push({ kind: "place", i: j, name, act: "loaded", entry, f, bytes: 0 });
    else jobs.push({ kind: "place", i: j, name, act: "load", entry, f, bytes: f.img.length });
  }
  return jobs;
}

// the FM-1's own word that a job is done: it stands there, whole, the one sent
export function standing(info, job) {
  if (job.kind === "ledge") {
    const s = info.slots[job.i];
    if (job.act === "choose") return s.shows === "own" && s.own === job.which;
    return s.shows === "loaded" && s.st === ST.OK && s.id === job.f.id && s.ver === job.f.ver;
  }
  const s = info.places[job.i];
  if (job.act === "own") return s.shows === "own";
  return s.shows === "loaded" && s.st === ST.OK && s.id === job.f.id && s.ver === job.f.ver;
}

// the words under the bar for job n: MACHINE 2 OF 3: JUICE WORKS (instruments counted apart)
export function words(jobs, n, bt, again = false) {
  const j = jobs[n], same = jobs.filter((x) => x.kind === j.kind), k = same.indexOf(j) + 1;
  const what = (j.kind === "ledge" ? "MACHINE " : "INSTRUMENT ") + k + " OF " + same.length + ": " + j.name;
  if (j.act !== "load") return what + (j.kind === "ledge" ? " ON LEDGE " : " IN PLACE ") + (j.i + 1) + ".";
  return what + (again ? ", AGAIN" : "") + (bt ? ". BY BLUETOOTH THIS TAKES A MINUTE OR TWO." : ".");
}

// o: { open: async () => an opened bank (Fm1Bank), picks, cat, file: async (entry) => parsed file, fm1 (true: an FM-1,
//      whose files must hold code), fresh (a new install; not said: the FM-1 shows FINISHING THE INSTALL), bt, bar (Bar), say(text), failed: async ({ job, why, n, of }) => "retry" | "skip" }
// -> { jobs, skipped: [names] }. The bank is let go at the end (the FM-1 starts again, its machines in)
export async function machinesIn(o) {
  let bank = await o.open();
  const jobs = await plan(bank.info, o.picks, o.cat, o.file, o.fresh === undefined ? bank.info.locked : o.fresh);
  const total = jobs.reduce((a, j) => a + j.bytes + 512, 0);
  let done = 0;
  const skipped = [];
  for (let n = 0; n < jobs.length; n++) {
    const job = jobs[n];
    for (let tries = 0; ; tries++) {
      o.say(words(jobs, n, o.bt, tries > 0));
      let r, why = "";
      if (job.act === "load" && !job.entry) { r = -1; why = "this site has no FM-1 file for " + job.name; }
      else {
        if (job.act === "load") { const no = fits(job.f, bank.info, o.fm1); if (no) { r = -1; why = no; } }
        if (!why) {
          try {
            const p = (sent) => o.bar.to("machines", (done + sent) / total);
            if (job.kind === "ledge") r = job.act === "load" ? await bank.load(job.i, job.f, p) : await bank.choose(job.i, job.act === "choose" ? job.which : 3);
            else r = job.act === "load" ? await bank.loadPlace(job.i, job.f, p) : await bank.choosePlace(job.i, job.act !== "own");
            if (!r && !standing(bank.info, job)) r = -2;
          } catch (e) {
            r = -3; why = e.message === "lost" || e.message === "timeout" ? "the link broke (" + e.message + ")" : String(e.message || e);
            try { bank.close(); } catch (_) { /* gone */ }
            bank = null;
          }
        }
      }
      if (r === 0) break;
      if (!why) why = r === -2 ? "the FM-1 does not show it after the check" : r === 2 ? "it came through damaged" : r === 3 ? "the FM-1's flash would not take it" : r === 4 ? "this FM-ARCAVE cannot run it" : "the FM-1 could not do it just now";
      const ans = tries === 0 && r !== -1 ? "retry" : await o.failed({ job, why, n, of: jobs.length });
      if (!bank) bank = await o.open();               // (the link again, for the next try or the next one)
      if (ans === "skip") { skipped.push(job.name); break; }
    }
    done += job.bytes + 512;
    o.bar.to("machines", done / total);
  }
  bank.close();
  return { jobs, skipped };
}

// ---------------------------------------------------------------- the whole install, on one bar
// o: { updater (fm1ota.js Updater), img, product, ota (the FM-1 waits in update mode: resume), version,
//      lang: null | async (onFrac) => "" sent | why not, machines: machinesIn's options but bar and say, bar, say(text, cls),
//      log }
// The firmware (the loader, the write, the restart), the language pack, then every machine sent and checked; DONE last.
// -> { skipped, langWhy }. Throws what the updater throws (nothing after it is tried)
export const UNPLUG = "DO NOT UNPLUG UNTIL THIS PAGE SAYS DONE.";
export async function install(o) {
  const bar = o.bar, say = o.say, n1 = 40, n2 = Math.ceil(o.img.length / 512) + 8;
  const step = (k, a) => {
    o.log?.(k + " " + (a ?? ""));
    if (k === "start") say("TALKING TO THE FM-1 (" + a + "). " + UNPLUG);
    if (k === "verify") { say("SENDING THE UPDATE LOADER. " + UNPLUG); bar.to("loader", a / n1); }
    if (k === "loader") { say("THE FM-1 RESTARTS INTO ITS UPDATE MODE. " + UNPLUG); bar.to("loader", 1); }
    if (k === "write") { const f = Math.min(1, a / n2); say("WRITING FM-ARCAVE: " + Math.floor(f * 100) + "%. " + UNPLUG); bar.to("write", f); }
    if (k === "reboot") { bar.to("write", 1); say("WRITTEN. THE FM-1 RESTARTS; ITS MACHINES COME NEXT. " + UNPLUG); }
    if (k === "done") bar.to("restart", 0.5);
  };
  if (o.ota) {
    if (!(await o.updater.resume(o.img, step, o.product))) throw new Error("The FM-1 stopped answering. Plug it in again and press INSTALL.");
  } else await o.updater.install(o.img, o.product, step);
  bar.to("restart", 1);
  let langWhy = "";
  if (o.lang) {
    say("SENDING THE LANGUAGE. " + UNPLUG);
    langWhy = await o.lang((f) => bar.to("lang", f));
    bar.to("lang", 1);
  }
  const r = await machinesIn({ ...o.machines, bar, say: (t) => say(t + " " + UNPLUG) });
  bar.done();
  return { skipped: r.skipped, jobs: r.jobs, langWhy };
}

// the files of a catalogue: fetched once each, parsed (machines.js)
export function fileCache(base, get = fetch) {
  const m = new Map();
  return async (entry) => {
    if (!m.has(entry.file)) m.set(entry.file, parseFile(await (await get(base + entry.file)).arrayBuffer()));
    return m.get(entry.file);
  };
}
