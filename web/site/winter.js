// SPDX-License-Identifier: GPL-3.0-only
// Snow falling behind the page (docs/WINTER.md, "The site"): the game's own flakes (a dot, a small cross, an
// eight-armed speck), three CSS pixels a dot, twenty pictures a second, none while the page is hidden. Only on pages
// that do nothing else: not on the game's page, nor where an FM-1 is timed or sent something (LINK, INSTALL, SAVES,
// MACHINES). With reduced motion asked for: one still picture.
const DOT = 3, still = matchMedia("(prefers-reduced-motion: reduce)");
const c = document.createElement("canvas"), g = c.getContext("2d");
c.id = "snow"; c.setAttribute("aria-hidden", "true");
document.body.prepend(c);
let W = 0, H = 0, L = 0, R = 0, flakes = [], timer = 0;
const rnd = (a, b) => a + Math.random() * (b - a);
function size() {
  const box = document.querySelector(".wrap").getBoundingClientRect();   // the text's column: only faint dots there
  L = box.left / DOT; R = box.right / DOT;
  const w = Math.ceil(innerWidth / DOT), h = Math.ceil(innerHeight / DOT);
  if (w === W && Math.abs(h - H) < 40) return;       // (a phone's address bar coming and going is no new size)
  W = c.width = w; H = c.height = h;
  flakes = Array.from({ length: Math.min(90, Math.round(W * H / 1500)) }, (_, i) => {
    const r = i % 9 === 0 ? 2 : i % 3 === 0 ? 1 : 0;
    return { x: rnd(0, W), y: rnd(0, H), r, v: 4 + 4 * r + rnd(0, 4), p: rnd(0, 6.3), a: r ? 0.6 : 0.45 };
  });
  draw(0);
}
function draw(t) {
  g.clearRect(0, 0, W, H);
  g.fillStyle = "#bfe8ff";
  for (const f of flakes) {
    const x = Math.round(f.x + Math.sin(t / 1900 + f.p) * (2 + f.r)), y = Math.round(f.y), text = x > L && x < R, r = text ? 0 : f.r;
    g.globalAlpha = text ? 0.3 : f.a;
    if (!r) { g.fillRect(x, y, 1, 1); continue; }
    g.fillRect(x - r, y, 2 * r + 1, 1); g.fillRect(x, y - r, 1, r); g.fillRect(x, y + 1, 1, r);
    if (r === 2) for (const [dx, dy] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) g.fillRect(x + dx, y + dy, 1, 1);
  }
}
function step() {
  for (const f of flakes) { f.y += f.v / 20; if (f.y > H + 3) { f.y = -3; f.x = rnd(0, W); } }
  draw(performance.now());
}
function run() {
  clearInterval(timer); timer = 0;
  if (!still.matches && !document.hidden) timer = setInterval(step, 50);
}
addEventListener("resize", size);
document.addEventListener("visibilitychange", run);
still.addEventListener("change", run);
size(); run();
