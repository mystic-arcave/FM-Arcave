// FM-ARCAVE's site in the game's seven languages (Ben, 2026-12-13: "the github page have a drop down to change to the
// other language"). Every page loads this one script; it puts a LANGUAGE menu at the end of the page's top bar and
// keeps the choice (this browser, localStorage), so every page opens in it.
//
// How a page is translated: each "text piece" of the page (an element of TEXT that has text of its own, the outermost
// one where they nest) is looked up by its English HTML, whitespace collapsed, in i18n/<tag>.json; found, its HTML is
// that language's. Anything not in the file stays English, so a page grows into a language piece by piece and a new
// English sentence never breaks a page. The English is kept to switch back without a reload. Texts a page's own script
// writes later (an install's progress, for one) stay English.
//
// For translators: open a page with ?i18n=keys and the browser's console lists every piece the page has and which the
// chosen language lacks.

const LANGS = [
  ["en", "ENGLISH"], ["de", "DEUTSCH"], ["da", "DANSK"], ["fr", "FRANÇAIS"],
  ["es", "ESPAÑOL"], ["tr", "TÜRKÇE"], ["nl", "NEDERLANDS"],
];
const KEY = "fm-arcave-site-lang";
const TEXT = "h1,h2,h3,h4,p,li,dt,dd,td,th,a,button,label,summary,figcaption,caption,legend,option,span,b,strong,em,small,div";
const NOT = "script,style,svg,select,code,pre,kbd,textarea,[data-no-i18n]";
const base = new URL(".", import.meta.url);
const english = new Map();                          // element -> its English HTML
let englishTitle = null;
const cache = {};

const squash = (s) => s.replace(/\s+/g, " ").trim();
/** a piece's key: its HTML with the text of any element with an id and no elements inside left out (a number the
 * page's own script writes there, such as the version, is not part of the sentence) */
function keyOf(html) {
  const t = document.createElement("template");
  t.innerHTML = html;
  for (const e of t.content.querySelectorAll("[id]")) if (!e.children.length) e.textContent = "";
  return squash(t.innerHTML);
}
/** HTML put in a piece, the page's own values (those ids' texts) kept */
function put(el, html) {
  const keep = [...el.querySelectorAll("[id]")].filter((e) => !e.children.length).map((e) => [e.id, e.textContent]);
  el.innerHTML = html;
  for (const [id, v] of keep) { const e = el.querySelector("#" + CSS.escape(id)); if (e && !e.children.length) e.textContent = v; }
}
const ownText = (el) => [...el.childNodes].some((n) => n.nodeType === 3 && n.nodeValue.trim());

/** the page's text pieces, outermost first (a piece's insides go with it) */
function pieces(root = document.body) {
  const out = [];
  for (const el of root.querySelectorAll(TEXT)) {
    if (el.closest(NOT) || el.closest(".fm-lang")) continue;
    if (!english.has(el) && !ownText(el)) continue;
    if (out.some((p) => p.contains(el))) continue;
    out.push(el);
  }
  return out;
}

async function dict(tag) {
  if (tag === "en") return {};
  if (!cache[tag]) cache[tag] = fetch(new URL(`i18n/${tag}.json`, base)).then((r) => (r.ok ? r.json() : {})).catch(() => ({}));
  return cache[tag];
}

function chosen() {
  const saved = localStorage.getItem(KEY);
  if (saved && LANGS.some(([t]) => t === saved)) return saved;
  for (const l of navigator.languages || [navigator.language || "en"]) {
    const t = String(l).slice(0, 2).toLowerCase();
    if (LANGS.some(([x]) => x === t)) return t;
  }
  return "en";
}

export async function setLanguage(tag, keep = true) {
  if (keep) localStorage.setItem(KEY, tag);
  const d = await dict(tag);
  if (englishTitle === null) englishTitle = document.title;
  document.title = d[squash(englishTitle)] || englishTitle;
  for (const el of pieces()) {
    if (!english.has(el)) english.set(el, el.innerHTML);
    const en = english.get(el);
    const t = d[keyOf(en)];
    const want = t === undefined ? en : t;
    if (keyOf(el.innerHTML) !== keyOf(want)) put(el, want);   // (untouched when it already reads so: listeners inside stay)
  }
  document.documentElement.lang = tag;
  const sel = document.querySelector(".fm-lang select");
  if (sel) sel.value = tag;
  document.dispatchEvent(new CustomEvent("fm-lang", { detail: tag }));
  if (new URLSearchParams(location.search).get("i18n") === "keys") {
    const all = pieces().map((el) => keyOf(english.get(el) ?? el.innerHTML));
    console.log("i18n keys", JSON.stringify({ page: location.pathname, keys: all, missing: all.filter((k) => !(k in d)) }));
  }
}

function menu() {
  const top = document.querySelector("header.top") || document.querySelector("header");
  if (!top || top.querySelector(".fm-lang")) return;
  const st = document.createElement("style");
  st.textContent = `.fm-lang{display:inline-flex;align-items:center;gap:6px}
.fm-lang svg{width:14px;height:14px;flex:none;color:var(--mute,#8a8f98)}
.fm-lang select{font:400 15px/1 var(--pix,inherit);letter-spacing:.08em;color:var(--mute,#8a8f98);background:transparent;border:1px solid var(--line,#2a2d33);
border-radius:6px;padding:5px 8px;cursor:pointer}
.fm-lang select:hover,.fm-lang select:focus-visible{color:var(--opal,#7fe7d3);border-color:currentColor}
.fm-lang option{color:#e8e8e8;background:#101114}`;
  document.head.appendChild(st);
  const box = document.createElement("label");
  box.className = "fm-lang";
  box.innerHTML = `<svg viewBox="0 0 16 16" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="1.3"><circle cx="8" cy="8" r="6.5"/><ellipse cx="8" cy="8" rx="2.8" ry="6.5"/><path d="M1.5 8h13M2.6 4.5h10.8M2.6 11.5h10.8"/></svg>`;
  const sel = document.createElement("select");
  sel.setAttribute("aria-label", "Language");
  for (const [t, n] of LANGS) { const o = document.createElement("option"); o.value = t; o.textContent = n; o.lang = t; sel.appendChild(o); }
  sel.addEventListener("change", () => setLanguage(sel.value));
  box.appendChild(sel);
  (top.querySelector("nav") || top).appendChild(box);
}

function start() { menu(); setLanguage(chosen(), false); }
if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", start); else start();
