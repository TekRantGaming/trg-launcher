// Shared pieces for the TRG Launcher 3 concept mockups.
// The key art is painted here (a stand-in for the game's SteamGridDB hero image),
// so the concepts carry no third-party artwork.

function rng(seed) { return () => (seed = (seed * 16807) % 2147483647) / 2147483647; }

// opts: planetX/planetY/planetR (0..1 of width/height), dark (0..1 overlay), vignette side
function paintArt(opts = {}) {
  const o = Object.assign({ planetX: .72, planetY: .62, planetR: .36, dark: .25, side: 'left', blur: 0 }, opts);
  const cv = document.getElementById('art');
  cv.width = 1920; cv.height = 1080;
  const c = cv.getContext('2d');
  const W = 1920, H = 1080, r = rng(7);
  cv.style.filter = '';
  if (o.neutral) { paintNeutral(c, W, H, r, o); return; }

  let g = c.createLinearGradient(0, 0, 0, H);
  g.addColorStop(0, '#040812'); g.addColorStop(.55, '#07142a'); g.addColorStop(1, '#030509');
  c.fillStyle = g; c.fillRect(0, 0, W, H);

  // nebula
  const neb = [[.25, .2, 700, 'rgba(40,120,170,.30)'], [.55, .12, 600, 'rgba(110,60,170,.26)'], [.9, .3, 500, 'rgba(30,170,120,.18)'], [.15, .75, 600, 'rgba(20,80,140,.22)']];
  for (const [x, y, rad, col] of neb) {
    const ng = c.createRadialGradient(x * W, y * H, 0, x * W, y * H, rad);
    ng.addColorStop(0, col); ng.addColorStop(1, 'rgba(0,0,0,0)');
    c.fillStyle = ng; c.fillRect(0, 0, W, H);
  }
  // stars
  for (let i = 0; i < 900; i++) {
    const x = r() * W, y = r() * H, s = r() < .97 ? r() * 1.3 + .3 : r() * 2.2 + 1.2;
    c.fillStyle = `rgba(${200 + r() * 55 | 0},${210 + r() * 45 | 0},255,${.35 + r() * .65})`;
    c.beginPath(); c.arc(x, y, s, 0, 7); c.fill();
  }
  // far moon
  const mx = W * (o.planetX - .38), my = H * (o.planetY - .42), mr = 46;
  let mg = c.createRadialGradient(mx - 15, my - 15, 4, mx, my, mr);
  mg.addColorStop(0, '#c9d3e6'); mg.addColorStop(1, '#3a4660');
  c.fillStyle = mg; c.beginPath(); c.arc(mx, my, mr, 0, 7); c.fill();

  // planet with atmosphere
  const px = W * o.planetX, py = H * o.planetY, pr = H * o.planetR * 2;
  let ag = c.createRadialGradient(px, py, pr * .92, px, py, pr * 1.18);
  ag.addColorStop(0, 'rgba(80,230,160,.55)'); ag.addColorStop(1, 'rgba(80,230,160,0)');
  c.fillStyle = ag; c.beginPath(); c.arc(px, py, pr * 1.2, 0, 7); c.fill();
  let pg = c.createRadialGradient(px - pr * .45, py - pr * .5, pr * .1, px, py, pr);
  pg.addColorStop(0, '#5fd9a0'); pg.addColorStop(.35, '#1f7f68'); pg.addColorStop(.75, '#0b2e3a'); pg.addColorStop(1, '#040c14');
  c.fillStyle = pg; c.beginPath(); c.arc(px, py, pr, 0, 7); c.fill();
  c.save(); c.beginPath(); c.arc(px, py, pr, 0, 7); c.clip();
  for (let i = 0; i < 26; i++) {           // cloud bands
    c.strokeStyle = `rgba(210,255,235,${.04 + r() * .08})`; c.lineWidth = 6 + r() * 26;
    c.beginPath(); const yy = py - pr + r() * pr * 2;
    c.ellipse(px, yy, pr * 1.3, 30 + r() * 50, -.18, 0, 7); c.stroke();
  }
  c.restore();
  // ring
  c.save(); c.translate(px, py); c.rotate(-.28);
  for (let i = 0; i < 5; i++) {
    c.strokeStyle = `rgba(190,240,220,${.10 + i * .03})`; c.lineWidth = 8 - i;
    c.beginPath(); c.ellipse(0, 0, pr * (1.55 + i * .06), pr * (.26 + i * .012), 0, Math.PI * 1.02, Math.PI * 1.98); c.stroke();
  }
  c.restore();
  // outpost station
  const sx = W * (o.sx ?? o.planetX - .2), sy = H * (o.sy ?? o.planetY - .3);
  c.save(); c.translate(sx, sy); c.rotate(.2);
  c.fillStyle = '#0d1a24'; c.strokeStyle = 'rgba(120,255,190,.6)'; c.lineWidth = 2;
  c.fillRect(-90, -6, 180, 12); c.strokeRect(-90, -6, 180, 12);
  c.fillRect(-26, -26, 52, 52); c.strokeRect(-26, -26, 52, 52);
  c.fillRect(-140, -30, 40, 60); c.fillRect(100, -30, 40, 60);
  c.strokeRect(-140, -30, 40, 60); c.strokeRect(100, -30, 40, 60);
  for (const [lx, ly] of [[-120, -20], [120, 20], [0, 0], [-60, 0], [60, 0]]) {
    c.fillStyle = 'rgba(120,255,190,.95)'; c.beginPath(); c.arc(lx, ly, 3, 0, 7); c.fill();
  }
  c.restore();

  // readability overlays
  if (o.side === 'left') {
    g = c.createLinearGradient(0, 0, W * .65, 0);
    g.addColorStop(0, 'rgba(2,4,10,.92)'); g.addColorStop(.55, 'rgba(2,4,10,.55)'); g.addColorStop(1, 'rgba(2,4,10,0)');
    c.fillStyle = g; c.fillRect(0, 0, W, H);
  }
  g = c.createLinearGradient(0, H * .45, 0, H);
  g.addColorStop(0, 'rgba(2,4,10,0)'); g.addColorStop(1, 'rgba(2,4,10,.92)');
  c.fillStyle = g; c.fillRect(0, 0, W, H);
  if (o.dark) { c.fillStyle = `rgba(2,4,10,${o.dark})`; c.fillRect(0, 0, W, H); }
  if (o.blur) cv.style.filter = `blur(${o.blur}px)`;
}

// Before the game is installed nothing from the game is shown (playbook, player services):
// only the launcher's own colours and shapes.
function paintNeutral(c, W, H, r, o) {
  let g = c.createLinearGradient(0, 0, W, H);
  g.addColorStop(0, '#0a0f17'); g.addColorStop(1, '#05070b');
  c.fillStyle = g; c.fillRect(0, 0, W, H);
  const glow = c.createRadialGradient(W * (o.gx ?? .8), H * (o.gy ?? .3), 0, W * (o.gx ?? .8), H * (o.gy ?? .3), 900);
  glow.addColorStop(0, 'rgba(63,209,122,.16)'); glow.addColorStop(1, 'rgba(63,209,122,0)');
  c.fillStyle = glow; c.fillRect(0, 0, W, H);
  c.strokeStyle = 'rgba(255,255,255,.035)'; c.lineWidth = 1;
  for (let x = -H; x < W; x += 46) { c.beginPath(); c.moveTo(x, H); c.lineTo(x + H, 0); c.stroke(); }
  c.lineWidth = 2;
  for (let i = 0; i < 7; i++) {
    c.strokeStyle = `rgba(63,209,122,${.05 + i * .012})`;
    c.beginPath(); c.arc(W * (o.gx ?? .8), H * (o.gy ?? .3), 160 + i * 110, 0, 7); c.stroke();
  }
}

const PROJECTS = [
  ['King Kong Recompiled', '#1d3b2a', '#7fbf6a', '#08140e', 'Xbox 360'],
  ['Point Blank Recompiled', '#1a7f3a', '#f2d23a', '#0d3a1b', 'Xbox 360'],
  ['Simpsons Wrestling Recompiled', '#b0221b', '#ffd400', '#3a0806', 'PlayStation'],
  ['Earthworm Jim HD Recompiled', '#8aa21a', '#f6f06a', '#2a3a06', 'Xbox 360'],
  ['The Whopping Recompilation Collection', '#6b2d0b', '#f6b324', '#1e0a02', '3 games'],
  ['Super Mario Sunshine PC Port', '#c4262e', '#46b8ff', '#3a0a10', 'GameCube'],
  ['Dig Dug Native', '#d0372a', '#fbe34b', '#3c0d07', 'Arcade'],
  ["South Park: Tenorman's Revenge", '#4b3a2a', '#e98e3a', '#150f08', 'Xbox 360'],
  ["South Park: Let's Go Tower Defense", '#405a76', '#d7e7f7', '#0e1722', 'Xbox 360'],
];
function tileHTML(p, style = '', cls = '') {
  return `<div class="tile ${cls}" style="--c1:${p[1]};--c2:${p[2]};--c3:${p[3]};${style}"><div class="s">${p[4]}</div><div class="t">${p[0]}</div></div>`;
}

const ICON = {
  discord: `<svg viewBox="0 0 24 24" class="ico"><path fill="currentColor" d="M20 5.3A16.6 16.6 0 0 0 15.9 4l-.5 1a15.3 15.3 0 0 0-6.8 0L8.1 4A16.6 16.6 0 0 0 4 5.3C1.4 9.2.7 13 1 16.7A16.7 16.7 0 0 0 6.1 19l1.1-1.7c-.6-.2-1.2-.5-1.7-.9l.4-.3a11.9 11.9 0 0 0 12.2 0l.4.3c-.5.4-1.1.7-1.7.9l1.1 1.7a16.6 16.6 0 0 0 5.1-2.3c.4-4.3-.7-8-3-11.4ZM8.7 14.5c-1 0-1.8-.9-1.8-2s.8-2 1.8-2 1.8.9 1.8 2-.8 2-1.8 2Zm6.6 0c-1 0-1.8-.9-1.8-2s.8-2 1.8-2 1.8.9 1.8 2-.8 2-1.8 2Z"/></svg>`,
  steam: `<svg viewBox="0 0 24 24" class="ico"><path fill="currentColor" d="M12 1a11 11 0 0 0-11 10.1l5.9 2.4a3.1 3.1 0 0 1 2-.6l2.6-3.8v-.1a4.2 4.2 0 1 1 4.2 4.2h-.1l-3.8 2.7a3.1 3.1 0 0 1-6.2.4L1.4 14.8A11 11 0 1 0 12 1Zm-4.1 16.7-1.3-.6a2.3 2.3 0 1 0 1.3-3.1l1.4.6a1.7 1.7 0 0 1-1.4 3.1Zm10-8.3a2.8 2.8 0 1 0-2.8 2.8 2.8 2.8 0 0 0 2.8-2.8Zm-4.9 0a2.1 2.1 0 1 1 2.1 2.1 2.1 2.1 0 0 1-2.1-2.1Z"/></svg>`,
  gear: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="1.8" d="M12 15.5a3.5 3.5 0 1 0 0-7 3.5 3.5 0 0 0 0 7Zm8-3.5-.1 1.3 2 1.6-2 3.4-2.4-.8a8 8 0 0 1-2.2 1.3L15 21h-4l-.4-2.5a8 8 0 0 1-2.2-1.3l-2.4.8-2-3.4 2-1.6a8 8 0 0 1 0-2.6l-2-1.6 2-3.4 2.4.8a8 8 0 0 1 2.2-1.3L11 3h4l.4 2.5a8 8 0 0 1 2.2 1.3l2.4-.8 2 3.4-2 1.6c.1.4.1.9.1 1.3Z"/></svg>`,
  trophy: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="1.8" d="M7 4h10v5a5 5 0 0 1-10 0V4Zm0 2H3v1a4 4 0 0 0 4 4m10-5h4v1a4 4 0 0 1-4 4m-5 3v4m-4 3h8"/></svg>`,
  save: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="1.8" d="M5 3h11l3 3v15H5V3Zm3 0v5h7V3M8 21v-7h8v7"/></svg>`,
  update: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="1.8" d="M20 12a8 8 0 1 1-2.3-5.7M20 4v5h-5"/></svg>`,
  grid: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="1.8" d="M4 4h7v7H4zM13 4h7v7h-7zM4 13h7v7H4zM13 13h7v7h-7z"/></svg>`,
  power: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="1.8" d="M12 3v8M6.3 6.3a8 8 0 1 0 11.4 0"/></svg>`,
  home: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="1.8" d="M3 11 12 4l9 7v9h-6v-6H9v6H3z"/></svg>`,
  disc: `<svg viewBox="0 0 24 24" class="ico"><circle cx="12" cy="12" r="9" fill="none" stroke="currentColor" stroke-width="1.8"/><circle cx="12" cy="12" r="2.5" fill="none" stroke="currentColor" stroke-width="1.8"/></svg>`,
  play: `<svg viewBox="0 0 24 24" class="ico"><path fill="currentColor" d="M7 4.5v15l12.5-7.5z"/></svg>`,
  check: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="2.6" d="m5 12.5 4.5 4.5L19 7.5"/></svg>`,
  chip: `<svg viewBox="0 0 24 24" class="ico"><path fill="none" stroke="currentColor" stroke-width="1.8" d="M7 7h10v10H7zM9 3v4m6-4v4M9 17v4m6-4v4M3 9h4m-4 6h4m10-6h4m-4 6h4"/></svg>`,
};

function logoHTML(size = 1, align = 'left') {
  return `<div class="logo" style="text-align:${align}">
    <div class="l1" style="font-size:${118 * size}px">Outpost</div>
    <div class="l1" style="font-size:${118 * size}px">Kaloki X</div>
    <div class="l2" style="font-size:${26 * size}px;margin-top:${14 * size}px;letter-spacing:${14 * size}px">Recompiled</div></div>`;
}

function showScreen() {
  const id = (location.hash || '#home').slice(1);
  document.querySelectorAll('.screen').forEach(s => s.classList.toggle('on', s.id === id));
  if (window.onScreen) window.onScreen(id);
}
window.addEventListener('DOMContentLoaded', showScreen);
window.addEventListener('hashchange', showScreen);
