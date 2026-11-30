// "The Man Who Sold the Eiffel Tower" – wahre Geschichte, Vorlage-Stil: weiche Kulissen, 2D-Figuren (look 'ref') mit Szenenlicht.
// Abstaende: Laufwege >= 0,6 zu allen Requisiten; feste Figuren mit Kontakt (Tisch, Bett) >= 0,1.
import { V, mat, emissive, plane, box, cylinder, noShadow, checker, brick, plaster, marble, wallpaperDamask, nightSet, warmSet, daySet, lampOver, cam, bubble, card, spriteCard } from '/stories/_kit/kit.js';

// ------------------------------------------------------------ Figuren (Cartoon-Darstellung, Vorlage-Zeichenstil)
const BASE = { style: '2d', look: 'ref', build: 'tall', collar: '#f2efe6', skin: '#f6efe6' };
const LUSTIG = { ...BASE, coat: '#2a2c38', lapels: '#3a3c4c', tie: '#8a2f3a', pinstripe: '#5a5c6c', hairStyle: 'slick2', hair: '#1f1a1a', hat: 'bowler', hatColor: '#1d1b22', mustache: 'thin', expr: 'smirk', scale: 0.86 };
const POISSON = { ...BASE, body: 'egg', coat: '#7a5a3a', lapels: '#6a4a2e', tie: '#3a5a8a', hairStyle: 'bald', hair: '#5a4030', glasses: '#2a2020', skin: '#f6e8da', expr: 'worried', scale: 0.78 };
const MADAME = { ...BASE, dress: true, coat: '#6a2a3a', collar: null, pearls: true, hairStyle: 'bun', hair: '#3a2a20', skin: '#f6ece2', expr: 'stern', scale: 0.8 };
const BOSS = { ...BASE, body: 'egg', coat: '#2f2f3a', pinstripe: '#9a9aa8', lapels: '#24242c', tie: '#c8a030', hat: 'fedora', hatColor: '#3a3a44', hatBand: '#141414', hairStyle: 'slick2', hair: '#1a1414', skin: '#f0dcc8', expr: 'smirk', scale: 0.9 };
const COP = { ...BASE, coat: '#1f2f5a', collar: null, buttons: '#d8b34a', hat: 'cap', hatColor: '#1a2448', hairStyle: 'slick2', hair: '#3a2a20', mustache: true, mustacheColor: '#3a2a20', skin: '#f2e2d2', expr: 'stern', scale: 0.88 };
const BUYER = { ...BASE, body: 'egg', coat: '#5a6a4a', lapels: '#4a5a3a', tie: '#c96f5a', hat: 'fedora', hatColor: '#6a5a4a', hairStyle: 'bald', hair: '#8a7a6a', expr: 'surprised', scale: 0.84 };
const DEALERS = [
  { ...BASE, coat: '#5a4a3a', lapels: '#4a3a2a', tie: '#2f4a3a', hat: 'bowler', hatColor: '#3a2a20', hairStyle: 'bald', hair: '#6a5a4a', mustache: true, mustacheColor: '#5a4a3a', expr: 'blank', scale: 0.84 },
  { ...BASE, coat: '#3a4a5a', lapels: '#2a3a4a', tie: '#a8843a', hat: 'fedora', hatColor: '#4a4a52', hairStyle: 'slick2', hair: '#2a2020', expr: 'blank', scale: 0.86 },
  { ...BASE, body: 'egg', coat: '#6a3a3a', lapels: '#5a2a2a', tie: '#e8dcc0', hairStyle: 'swoop', hair: '#8a5a3a', cowlick: false, glasses: '#2a2020', expr: 'blank', scale: 0.82 },
  { ...BASE, coat: '#4a5a3a', lapels: '#3a4a2a', tie: '#8a2f3a', hat: 'bowler', hatColor: '#1d1b22', hairStyle: 'slick2', hair: '#c8c0b0', mustache: true, mustacheColor: '#d8d0c0', expr: 'blank', scale: 0.84 },
];
const MOUTH = 95;

// ------------------------------------------------------------ Eiffelturm (stilisiert)
function lattice(L, color = '#7a5a3a') {
  return L.canvasTex(256, 256, (g) => { g.clearRect(0, 0, 256, 256); g.strokeStyle = color; g.lineWidth = 10;
    g.strokeRect(5, 5, 246, 246); g.lineWidth = 7; g.beginPath(); g.moveTo(0, 0); g.lineTo(256, 256); g.moveTo(256, 0); g.lineTo(0, 256); g.moveTo(128, 0); g.lineTo(128, 256); g.stroke(); }, { repeat: [3, 4] });
}
function eiffel(L, { s = 1, lit = true, color = '#8a6a44', pos = [0, 0, -45] } = {}) {
  const g = new L.THREE.Group(); g.position.set(...pos); g.scale.setScalar(s); L.scene.add(g);
  const lt = lattice(L, color);
  const m = new L.THREE.MeshStandardMaterial({ map: lt, color: '#ffffff', transparent: true, alphaTest: 0.4, side: L.THREE.DoubleSide, roughness: 0.6, emissive: new L.THREE.Color(lit ? '#ffb24a' : '#000000'), emissiveMap: lt, emissiveIntensity: lit ? 0.9 : 0 });
  m.userData.outlineParameters = { visible: false };
  const seg = (rb, rt, h, y) => { const c = L.mesh(new L.THREE.CylinderGeometry(rt, rb, h, 4, 1, true), m, { pos: [0, y + h / 2, 0], rot: [0, Math.PI / 4, 0], shadow: false }); g.add(c); };
  seg(5.2, 2.7, 6, 0); seg(2.7, 1.45, 6.5, 6); seg(1.45, 0.28, 15, 12.5);
  const pm = mat(L, '#6a4a30', { emissive: new L.THREE.Color(lit ? '#ff9a3a' : '#000'), emissiveIntensity: lit ? 0.5 : 0 });
  g.add(L.mesh(new L.THREE.BoxGeometry(4.6, 0.5, 4.6), pm, { pos: [0, 6.1, 0] })); g.add(L.mesh(new L.THREE.BoxGeometry(2.4, 0.35, 2.4), pm, { pos: [0, 12.5, 0] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(0.6, 0.6, 0.6), pm, { pos: [0, 27.6, 0] })); g.add(L.mesh(new L.THREE.CylinderGeometry(0.05, 0.08, 2.5, 6), pm, { pos: [0, 29.1, 0] }));
  for (const [rx, ry] of [[0, 0], [0, Math.PI / 2]]) for (const sd of [-1, 1]) { const a = L.mesh(new L.THREE.TorusGeometry(2.3, 0.18, 6, 24, Math.PI), pm, { rot: [rx, ry, 0], shadow: false }); a.position.set(ry ? sd * 3.6 : 0, 0.6, ry ? 0 : sd * 3.6); g.add(a); }
  if (lit) { const gl = L.glow('#ffb24a', 22, 0.35); gl.position.set(0, 12, 0); g.add(gl); }
  return g;
}
function haussmann(L, w, h, d, pos, ry = 0, { lit = 0.35, seed = 1, base = '#e6d6b8' } = {}) {
  const r = L.rand(seed); const wins = [];
  const front = L.canvasTex(512, Math.round(512 * h / w), (c, W, H) => { c.fillStyle = base; c.fillRect(0, 0, W, H);
    const floors = Math.max(3, Math.round(h / 1.8)), cols = Math.max(3, Math.round(w / 1.3));
    for (let f = 0; f < floors; f++) for (let k = 0; k < cols; k++) { const x = (k + 0.25) * W / cols, y = H - (f + 0.85) * H / floors, ww = W / cols * 0.5, wh = H / floors * 0.6; const on = r() < lit;
      c.fillStyle = on ? '#ffcf7a' : '#2a3048'; c.fillRect(x, y, ww, wh); if (on) wins.push([x, y, ww, wh]); c.fillStyle = L.shade(base, -0.25); c.fillRect(x - 4, y + wh, ww + 8, 6);
      if (f > 0 && f % 2 === 0) { c.strokeStyle = '#2a2a2a'; c.lineWidth = 3; c.strokeRect(x - 8, y + wh - 18, ww + 16, 18); } }
    L.paintNoise(c, W, H, seed, 1); });
  const emis = L.canvasTex(512, Math.round(512 * h / w), (c, W, H) => { c.fillStyle = '#000'; c.fillRect(0, 0, W, H); c.fillStyle = '#ffb35a'; for (const [x, y, ww, wh] of wins) c.fillRect(x, y, ww, wh); });
  const fm = new L.THREE.MeshStandardMaterial({ map: front, emissiveMap: emis, emissive: new L.THREE.Color('#ffb35a'), emissiveIntensity: 1.0, roughness: 0.85 }); fm.userData.outlineParameters = { visible: false };
  const side = mat(L, L.shade(base, -0.1));
  const g = new L.THREE.Group(); g.position.set(...pos); g.rotation.y = ry; L.scene.add(g);
  g.add(L.mesh(new L.THREE.BoxGeometry(w, h, d), [side, side, side, side, fm, side], { pos: [0, h / 2, 0] }));
  const roof = L.mesh(new L.THREE.CylinderGeometry(0.01, 1, 1, 4, 1), mat(L, '#3a4458'), { pos: [0, h + 0.7, 0], rot: [0, Math.PI / 4, 0] }); roof.scale.set(w * 0.72, 1.4, d * 0.72); g.add(roof);
  return g;
}
function bowlerHat(L, pos) {
  const g = new L.THREE.Group(); g.position.set(...pos); L.scene.add(g); const hm = mat(L, '#1d1b22', { roughness: 0.4 });
  g.add(L.mesh(new L.THREE.CylinderGeometry(0.24, 0.24, 0.02, 24), hm)); g.add(L.mesh(new L.THREE.SphereGeometry(0.15, 20, 12, 0, Math.PI * 2, 0, Math.PI / 2), hm, { pos: [0, 0.01, 0], scale: [1, 1.1, 1] }));
  g.add(L.mesh(new L.THREE.CylinderGeometry(0.152, 0.152, 0.04, 20), mat(L, '#5a1a1a'), { pos: [0, 0.03, 0] })); return g;
}
function bench(L, x, z, ry = 0) { const g = new L.THREE.Group(); g.position.set(x, 0, z); g.rotation.y = ry; L.scene.add(g); const w = mat(L, '#6a4a2a'), ir = mat(L, '#1d1b22', { metalness: 0.5, roughness: 0.4 });
  g.add(L.mesh(new L.THREE.BoxGeometry(2, 0.07, 0.45), w, { pos: [0, 0.45, 0] })); for (const y of [0.7, 0.92]) g.add(L.mesh(new L.THREE.BoxGeometry(2, 0.1, 0.05), w, { pos: [0, y, -0.25] }));
  for (const sx of [-0.95, 0.95]) { g.add(L.mesh(new L.THREE.BoxGeometry(0.06, 0.45, 0.45), ir, { pos: [sx, 0.22, 0] })); g.add(L.mesh(new L.THREE.BoxGeometry(0.06, 0.7, 0.06), ir, { pos: [sx, 0.75, -0.25] })); } return g; }

// ------------------------------------------------------------ Kulissen
/** Paris bei Nacht: Platz mit Laternen, Haussmann-Haeuser links/rechts, Eiffelturm im Hintergrund */
function parisNight(L, { sign = 'SOLD' } = {}) {
  nightSet(L, { bg: '#0d1030', fogC: '#1c2050', fogD: 0.012, amb: 0.9, moon: [-8, 12, 6], shadowSize: 12, bloomS: 0.7 });
  L.backdrop('night', { z: -90, y: 28, w: 240, h: 80 });
  plane(L, 80, 80, mat(L, '#ffffff', { map: L.cobble([30, 30], '#4a4a64'), roughness: 0.4 }), [0, 0, -20], [-Math.PI / 2, 0, 0]);
  for (let i = 0; i < 4; i++) { haussmann(L, 7, 11 + (i % 2) * 2, 6, [-11, 0, 2 - i * 8], Math.PI / 2, { seed: i + 1 }); haussmann(L, 7, 10 + ((i + 1) % 2) * 2.5, 6, [11, 0, 2 - i * 8], -Math.PI / 2, { seed: i + 7, base: '#e0ccaa' }); }
  const tower = eiffel(L, { pos: [0, 0, -48], s: 1.15 });
  const sg = card(L, 9, 3.2, (c, W, H) => { c.fillStyle = '#c8312f'; c.fillRect(0, 0, W, H); c.strokeStyle = '#fff4d8'; c.lineWidth = 14; c.strokeRect(10, 10, W - 20, H - 20); L.fitText(c, sign, W / 2, H / 2 + 6, W - 60, 150, '700 $px Fredoka', '#fff4d8'); }, { px: 768, lit: true, pos: [0, 15, -44.5] });
  for (const [x, z] of [[-4.2, 1], [4.2, -2], [-4.2, -7], [4.2, -12]]) L.lamp(x, z, true);
  L.wetGlint(-2.6, 2.5, '#ffc977', 3, 0.8); L.wetGlint(2.6, -0.5, '#ffc977', 3, 0.8);
  return { tower, sign: sg };
}
function setSign(L, sg, text, color = '#2f7a4a') { const c = sg.userData.canvas.getContext('2d'), W = sg.userData.canvas.width, H = sg.userData.canvas.height; c.fillStyle = color; c.fillRect(0, 0, W, H); c.strokeStyle = '#fff4d8'; c.lineWidth = 14; c.strokeRect(10, 10, W - 20, H - 20); L.fitText(c, text, W / 2, H / 2 + 6, W - 60, 150, '700 $px Fredoka', '#fff4d8'); sg.userData.tex.needsUpdate = true; }
/** Pariser Cafe-Terrasse am Morgen, Turm im Hintergrund */
function cafe(L) {
  daySet(L, { sky: { top: '#86b8e0', bottom: '#ffe8c8' }, key: '#fff0d8', fill: '#c8d0f0', side: 0.6, sun: [-8, 10, 6] });
  L.backdrop('day', { z: -90, y: 26, w: 220, h: 70 });
  plane(L, 80, 80, mat(L, '#ffffff', { map: L.cobble([30, 30], '#b8a890') }), [0, 0, -20], [-Math.PI / 2, 0, 0]);
  eiffel(L, { pos: [6, 0, -55], s: 1.2, lit: false, color: '#7a5a3a' });
  const b = haussmann(L, 10, 9, 5, [-1.5, 0, -4.2], 0, { lit: 0, seed: 3 });
  const aw = L.makeAwning(8, ['#2f6a4a', '#f2ead8'], [-1.5, 3.0, -1.7]); aw.material.userData.outlineParameters = { visible: false }; L.scene.add(aw);
  const sgn = card(L, 3.2, 0.6, (c, W, H) => { c.fillStyle = '#1d3a2a'; c.fillRect(0, 0, W, H); L.fitText(c, 'CAFÉ DE LA PAIX', W / 2, H / 2 + 4, W - 30, 80, '700 $px "Playfair Display"', '#f2d88a'); }, { pos: [-1.5, 3.6, -1.68] });
  for (const [x, z] of [[-3.2, 0.2], [1.4, -0.4], [-0.9, 2.2]]) { cylinder(L, 0.42, 0.42, 0.04, mat(L, '#e9e4da', { roughness: 0.4 }), [x, 0.76, z], [0, 0, 0], 24); cylinder(L, 0.04, 0.06, 0.76, '#2a2a2a', [x, 0.38, z]); cylinder(L, 0.2, 0.2, 0.03, '#2a2a2a', [x, 0.02, z]); }
  for (const [x, z] of [[-3.9, 0.6], [-2.5, 0.6], [2.1, 0.0], [0.7, 0.0]]) { box(L, 0.42, 0.05, 0.42, '#8a5a3a', [x, 0.46, z]); box(L, 0.42, 0.5, 0.05, '#8a5a3a', [x, 0.72, z - 0.2]); }
  for (let i = 0; i < 5; i++) { box(L, 0.6, 0.25, 0.25, '#7a4a2a', [-5 + i * 1.6, 1.2, -1.66]); for (let k = 0; k < 4; k++) L.scene.add(L.mesh(new L.THREE.SphereGeometry(0.08, 8, 6), mat(L, ['#e8343a', '#ffd21f', '#ff8fb5'][k % 3]), { pos: [-5.2 + i * 1.6 + k * 0.13, 1.38, -1.62] })); }
  // Tisch vor Lustig (verdeckt die Beine)
  cylinder(L, 0.42, 0.42, 0.04, mat(L, '#e9e4da', { roughness: 0.4 }), [0.6, 0.76, 1.15], [0, 0, 0], 24); cylinder(L, 0.04, 0.06, 0.76, '#2a2a2a', [0.6, 0.38, 1.15]);
  L.mug(0.85, 0.78, 1.2, '#f6f2ea');
  const lus = L.place(L.makeChar({ ...LUSTIG, expr: 'smirk' }), 0.55, 0.62, 0);
  return { lus };
}
/** Druckerei / Hinterzimmer bei Nacht: Schreibtisch, Briefbogen, Stempel */
function printShop(L) {
  warmSet(L, { bg: '#120c0a' });
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.planks([7, 11], '#5a3a28') }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 14, 6, mat(L, '#ffffff', { map: plaster(L, '#4a3a30', [4, 2]) }), [0, 3, -0.6]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: plaster(L, '#3f3028', [6, 2]) }), [sx * 5.5, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  for (let i = 0; i < 3; i++) { box(L, 3.2, 0.06, 0.45, '#5a3a24', [-2.6, 1.6 + i * 0.7, -0.35]); for (let k = 0; k < 9; k++) box(L, 0.22, 0.5, 0.3, ['#8a3a2a', '#3a5a6a', '#c8b890', '#5a4a3a'][(k + i) % 4], [-3.9 + k * 0.3, 1.88 + i * 0.7, -0.35]); }
  // Druckerpresse rechts
  box(L, 1.4, 1.2, 0.9, mat(L, '#2a2a30', { metalness: 0.5, roughness: 0.4 }), [3.2, 0.6, 0.2]); cylinder(L, 0.25, 0.25, 1.3, mat(L, '#8a8a90', { metalness: 0.7, roughness: 0.3 }), [3.2, 1.45, 0.2], [0, 0, Math.PI / 2]);
  cylinder(L, 0.5, 0.5, 0.06, mat(L, '#8a6a3a', { metalness: 0.6 }), [3.95, 1.0, 0.2], [0, 0, Math.PI / 2], 16);
  // Schreibtisch
  box(L, 2.6, 0.08, 1.1, '#6a4428', [0, 1.0, 1.2]); box(L, 2.5, 0.9, 0.06, '#5a3a22', [0, 0.5, 1.72]); for (const sx of [-1.25, 1.25]) box(L, 0.08, 1.0, 1.0, '#5a3a22', [sx, 0.5, 1.2]);
  const letter = (y, rz) => card(L, 0.5, 0.7, (c, W, H) => { c.fillStyle = '#f4ecd8'; c.fillRect(0, 0, W, H); L.fitText(c, 'RÉPUBLIQUE FRANÇAISE', W / 2, 50, W - 40, 30, '700 $px "Playfair Display"', '#2a2a5a');
    L.fitText(c, 'Ministère des Postes', W / 2, 92, W - 40, 26, '700 $px "Playfair Display"', '#2a2a5a'); L.fitText(c, 'et Télégraphes', W / 2, 124, W - 40, 26, '700 $px "Playfair Display"', '#2a2a5a');
    c.fillStyle = 'rgba(40,40,60,0.5)'; for (let k = 0; k < 10; k++) c.fillRect(40, 180 + k * 40, W - 80 - (k % 3) * 60, 6); }, { px: 360, pos: [0.3, 1.045 + y, 1.15], rot: [-Math.PI / 2, 0, rz] });
  const stack = [letter(0, 0.1), letter(0.003, -0.05), letter(0.006, 0.02)];
  const seal = card(L, 0.2, 0.2, (c, W, H) => { c.strokeStyle = '#c8312f'; c.lineWidth = 12; c.beginPath(); c.arc(W / 2, H / 2, W / 2 - 10, 0, 7); c.stroke(); L.fitText(c, 'RF', W / 2, H / 2 + 4, W - 50, 80, '700 $px "Playfair Display"', '#c8312f'); }, { px: 200, pos: [0.42, 1.054, 0.95], rot: [-Math.PI / 2, 0, 0.2] });
  seal.visible = false;
  const stamp = new L.THREE.Group(); L.scene.add(stamp); stamp.add(L.mesh(new L.THREE.CylinderGeometry(0.09, 0.11, 0.08, 16), mat(L, '#2a2020'))); stamp.add(L.mesh(new L.THREE.CylinderGeometry(0.035, 0.035, 0.22, 10), mat(L, '#8a5a3a'), { pos: [0, 0.14, 0] })); stamp.add(L.mesh(new L.THREE.SphereGeometry(0.07, 12, 10), mat(L, '#8a5a3a'), { pos: [0, 0.28, 0] }));
  lampOver(L, 0.2, 3.1, 1.3, { power: 9, color: '#ffc27a', cone: 0.04 });
  return { stamp, seal };
}
/** Luxushotel-Lobby: Marmor, Saeulen, Kronleuchter, roter Teppich (Laufweg x -0.3..0.3) */
function hotelLobby(L, { dealersIn = true, dealerSet = 0 } = {}) {
  warmSet(L, { bg: '#1a120c', fogD: 0.018, key: '#ffe2bc', fill: '#e0d0e8', floor: '#7a5a50', amb: 1.0, bloomS: 0.55 });
  plane(L, 16, 30, mat(L, '#ffffff', { map: marble(L, '#e8e0d0', '#b8a888', [6, 12]), roughness: 0.25, metalness: 0.05 }), [0, 0, 3], [-Math.PI / 2, 0, 0]);
  plane(L, 1.6, 24, mat(L, '#9a1f2a'), [0, 0.01, 2], [-Math.PI / 2, 0, 0]);
  plane(L, 16, 8, mat(L, '#ffffff', { map: wallpaperDamask(L, '#6a2a2a', [8, 4]) }), [0, 4, -10]);
  for (const sx of [-1, 1]) plane(L, 30, 8, mat(L, '#ffffff', { map: wallpaperDamask(L, '#5a2424', [14, 4]) }), [sx * 6, 4, 3], [0, -sx * Math.PI / 2, 0]);
  const gold = mat(L, '#d4aa3a', { metalness: 0.7, roughness: 0.3 });
  for (const sx of [-2.4, 2.4]) for (let i = 0; i < 4; i++) { const z = 1.5 - i * 3.5; cylinder(L, 0.32, 0.36, 5, mat(L, '#efe6d6', { roughness: 0.35 }), [sx, 2.5, z], [0, 0, 0], 20); cylinder(L, 0.46, 0.46, 0.25, gold, [sx, 5.1, z]); cylinder(L, 0.46, 0.46, 0.2, gold, [sx, 0.1, z]); }
  for (const z of [0, -5]) { const ch = new L.THREE.Group(); ch.position.set(0, 5.2, z); L.scene.add(ch); for (let k = 0; k < 10; k++) { const a = k / 10 * Math.PI * 2; ch.add(L.mesh(new L.THREE.SphereGeometry(0.09, 10, 8), emissive(L, '#ffe0a0', 1.6), { pos: [Math.cos(a) * 0.7, 0, Math.sin(a) * 0.7], shadow: false })); }
    ch.add(L.mesh(new L.THREE.TorusGeometry(0.7, 0.04, 6, 30), gold, { rot: [Math.PI / 2, 0, 0] })); const gl = L.glow('#ffd890', 3, 0.6); gl.position.set(0, 5.2, z); L.pointLight('#ffd9a0', 7, [0, 4.6, z], 10); }
  // Empfang links hinten, Palmen
  box(L, 2.4, 1.1, 0.7, '#5a3422', [-4.2, 0.55, -4]); box(L, 2.5, 0.08, 0.8, gold, [-4.2, 1.12, -4]);
  for (const [x, z] of [[-4.4, 1.5], [4.4, 1.5], [4.4, -5]]) { cylinder(L, 0.3, 0.24, 0.55, '#c9a27a', [x, 0.28, z]); for (let k = 0; k < 7; k++) L.scene.add(L.mesh(new L.THREE.ConeGeometry(0.1, 1.3, 5), mat(L, '#3f8a4a'), { pos: [x + Math.cos(k) * 0.28, 1.0, z + Math.sin(k) * 0.28], rot: [Math.cos(k) * 0.7, 0, Math.sin(k) * 0.7] })); }
  const lus = L.place(L.makeChar({ ...LUSTIG }), 1.3, 1.2, 0);
  const dealers = dealersIn ? [0, 1, 2].map((k) => L.place(L.makeChar({ ...DEALERS[(k + dealerSet) % 4] }), -0.25 + (k % 2) * 0.5, -7 - k * 1.3, 0)) : [];
  return { lus, dealers };
}
/** Besprechungsraum im Hotel: langer Tisch (z 0.55..1.65), Turmmodell, Haendler sitzen hinter dem Tisch (z 0.2) */
function meetingRoom(L, { dealers = true, lustigAt = [2.0, 0.25], poissonIdx = 2 } = {}) {
  warmSet(L, { bg: '#1a100c', key: '#ffdcb0', fill: '#d8c4e8', floor: '#6a4a40', amb: 0.9 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.planks([7, 11], '#4a2a1c') }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 14, 6, mat(L, '#ffffff', { map: wallpaperDamask(L, '#3a2a4a', [8, 3]) }), [0, 3, -0.6]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: wallpaperDamask(L, '#34263f', [10, 3]) }), [sx * 5.5, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  // Fenster mit Turm bei Nacht
  card(L, 2.2, 2.6, (c, W, H) => { const gr = c.createLinearGradient(0, 0, 0, H); gr.addColorStop(0, '#141a44'); gr.addColorStop(1, '#3a3f80'); c.fillStyle = gr; c.fillRect(0, 0, W, H);
    c.fillStyle = '#ffb24a'; c.shadowColor = '#ffb24a'; c.shadowBlur = 30; c.beginPath(); c.moveTo(W / 2, 40); c.lineTo(W / 2 + 18, 260); c.lineTo(W / 2 + 70, 520); c.lineTo(W / 2 + 120, 620); c.lineTo(W / 2 - 120, 620); c.lineTo(W / 2 - 70, 520); c.lineTo(W / 2 - 18, 260); c.closePath(); c.fill(); c.shadowBlur = 0;
    c.fillStyle = '#1a1e3a'; c.fillRect(0, 600, W, H - 600); c.strokeStyle = '#2a2018'; c.lineWidth = 18; c.strokeRect(0, 0, W, H); c.beginPath(); c.moveTo(W / 2, 0); c.lineTo(W / 2, H); c.moveTo(0, H / 2); c.lineTo(W, H / 2); c.stroke(); }, { px: 440, lit: true, pos: [-2.6, 2.6, -0.55] });
  for (const sx of [-3.9, -1.3]) box(L, 0.5, 3.2, 0.1, '#7a1f2a', [sx, 2.6, -0.5]);
  // Tisch
  box(L, 4.6, 0.08, 1.1, mat(L, '#5a3422', { roughness: 0.35 }), [0, 0.84, 1.1]); box(L, 4.5, 0.6, 0.06, '#4a2a1a', [0, 0.5, 1.63]);
  for (const sx of [-2.2, 2.2]) box(L, 0.08, 0.84, 1.0, '#4a2a1a', [sx, 0.42, 1.1]);
  const model = eiffel(L, { pos: [-0.45, 0.88, 1.25], s: 0.022, lit: false, color: '#8a6a3a' });
  for (const x of [-1.6, -0.9, 0.6, 1.3]) { cylinder(L, 0.05, 0.04, 0.16, mat(L, '#cfe6ff', { transparent: true, opacity: 0.5 }), [x, 0.96, 1.35]); }
  const chand = new L.THREE.Group(); chand.position.set(0, 3.4, 1.0); L.scene.add(chand); for (let k = 0; k < 8; k++) { const a = k / 8 * Math.PI * 2; chand.add(L.mesh(new L.THREE.SphereGeometry(0.07, 10, 8), emissive(L, '#ffe0a0', 1.5), { pos: [Math.cos(a) * 0.5, 0, Math.sin(a) * 0.5], shadow: false })); }
  L.pointLight('#ffd9a0', 7, [0, 3.0, 1.4], 8);
  const ds = dealers ? [-1.65, -0.85, -0.05, 0.75].map((x, k) => L.place(L.makeChar(k === poissonIdx ? { ...POISSON } : { ...DEALERS[k] }), x, 0.2, 0)) : [];
  const lus = L.place(L.makeChar({ ...LUSTIG }), lustigAt[0], lustigAt[1], 0);
  return { ds, lus, model, poisson: ds[poissonIdx] };
}
/** Esszimmer der Poissons: Kerze, Fisch auf dem Teller */
function diningRoom(L) {
  warmSet(L, { bg: '#140c0a', key: '#ffd49c', fill: '#b8a8d8', floor: '#5a3a3a', amb: 0.75 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.planks([7, 11], '#5a3422') }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 14, 6, mat(L, '#ffffff', { map: wallpaperDamask(L, '#2f4a3a', [8, 3]) }), [0, 3, -0.6]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: wallpaperDamask(L, '#2a4234', [10, 3]) }), [sx * 5.5, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  card(L, 1.1, 0.8, (c, W, H) => { c.fillStyle = '#c8a050'; c.fillRect(0, 0, W, H); c.fillStyle = '#6a8ab0'; c.fillRect(20, 20, W - 40, H - 40); c.fillStyle = '#3a6a3a'; c.fillRect(20, H * 0.6, W - 40, H * 0.4 - 20); }, { px: 300, pos: [1.6, 2.4, -0.55] });
  box(L, 2.8, 0.06, 1.1, mat(L, '#c8bca6'), [0, 0.8, 1.1]); box(L, 2.82, 0.4, 1.12, '#b8ac96', [0, 0.6, 1.1]);
  cylinder(L, 0.24, 0.24, 0.02, mat(L, '#ffffff', { roughness: 0.3 }), [0.35, 0.84, 1.15]);
  const fish = new L.THREE.Group(); fish.position.set(0.35, 0.9, 1.15); L.scene.add(fish); fish.add(L.mesh(new L.THREE.SphereGeometry(0.16, 16, 10), mat(L, '#9ab0c0', { roughness: 0.3, metalness: 0.2 }), { scale: [1, 0.4, 0.45] }));
  fish.add(L.mesh(new L.THREE.ConeGeometry(0.08, 0.14, 4), mat(L, '#8aa0b0'), { pos: [-0.19, 0, 0], rot: [0, 0, Math.PI / 2] })); fish.add(L.mesh(new L.THREE.SphereGeometry(0.02, 8, 6), mat(L, '#141414'), { pos: [0.11, 0.02, 0.05] }));
  cylinder(L, 0.03, 0.03, 0.25, mat(L, '#f6f0e0'), [-1.15, 0.95, 1.3]); const fl = L.glow('#ffcf6a', 0.22, 1.2); fl.position.set(-1.15, 1.11, 1.3); L.pointLight('#ffb060', 2.2, [-1.0, 1.3, 1.6], 5);
  const mad = L.place(L.makeChar({ ...MADAME }), -0.55, 0.3, 0), poi = L.place(L.makeChar({ ...POISSON }), 0.6, 0.3, 0);
  mad.userData.lookAt = [0.6, 1.5, 0.3]; poi.userData.lookAt = [-0.55, 1.5, 0.3];
  return { mad, poi, fish };
}
/** Dunkle Buehne fuer die Erklaerung: kleines Schild "BRIBE" mit Lupe, dahinter der riesige Turm "FAKE" */
function ahaStage(L) {
  warmSet(L, { bg: '#0c0a10', fogC: '#100c14', fogD: 0.015, amb: 0.6 });
  plane(L, 40, 40, mat(L, '#2a2420'), [0, 0, 0], [-Math.PI / 2, 0, 0]);
  const t = eiffel(L, { pos: [0, 0, -9], s: 0.42, lit: true, color: '#5a4a5a' }); L.pointLight('#ffd0a0', 10, [0, 6, -4], 14);
  const sp = L.pointLight('#fff0d0', 8, [0, 2.4, 1.8], 5);
  box(L, 0.9, 0.7, 0.6, '#3a2a20', [0, 0.35, 0.6]);
  const small = card(L, 0.5, 0.25, (c, W, H) => { c.fillStyle = '#f2e6c8'; c.fillRect(0, 0, W, H); c.strokeStyle = '#2a1f1c'; c.lineWidth = 8; c.strokeRect(4, 4, W - 8, H - 8); L.fitText(c, 'BRIBE', W / 2, H / 2 + 4, W - 30, 90, '700 $px Fredoka', '#2a1f1c'); }, { px: 320, pos: [0, 0.82, 0.62], rot: [-0.35, 0, 0] });
  const lens = spriteCard(L, 0.75, 0.75, (c, W, H) => { c.lineWidth = 26; c.strokeStyle = '#2b1f1c'; c.beginPath(); c.arc(W * 0.42, H * 0.42, W * 0.3, 0, 7); c.stroke(); c.strokeStyle = '#c9a24a'; c.lineWidth = 16; c.stroke();
    c.fillStyle = 'rgba(200,230,255,0.18)'; c.fill(); c.lineCap = 'round'; c.lineWidth = 40; c.strokeStyle = '#2b1f1c'; c.beginPath(); c.moveTo(W * 0.64, H * 0.64); c.lineTo(W * 0.92, H * 0.92); c.stroke(); c.lineWidth = 26; c.strokeStyle = '#6a3f22'; c.stroke(); });
  lens.position.set(0.1, 1.0, 0.75);
  const fake = card(L, 3.6, 1.2, (c, W, H) => { c.fillStyle = '#c8312f'; c.fillRect(0, 0, W, H); L.fitText(c, 'FAKE', W / 2, H / 2 + 6, W - 40, 170, '700 $px Fredoka', '#fff4d8'); }, { px: 600, lit: true, pos: [0, 5.2, -7.6] });
  const cone = L.lightCone([0, 9.5, -7.5], { r: 3, h: 7, color: '#ffe8c0', opacity: 0.0 });
  return { tower: t, fake, cone, lens };
}
/** Zugabteil bei Nacht, Landschaft zieht vorbei */
function train(L) {
  warmSet(L, { bg: '#0c0a10', key: '#ffd8a8', fill: '#a8b0e0', floor: '#5a3a40', amb: 0.7 });
  plane(L, 8, 8, mat(L, '#5a3a28'), [0, 0, 1.5], [-Math.PI / 2, 0, 0]);
  plane(L, 8, 4, mat(L, '#ffffff', { map: L.planks([4, 2], '#6a4a2e') }), [0, 2, -0.6]);
  const land = L.canvasTex(1024, 256, (c) => { const gr = c.createLinearGradient(0, 0, 0, 256); gr.addColorStop(0, '#141a44'); gr.addColorStop(1, '#2a3060'); c.fillStyle = gr; c.fillRect(0, 0, 1024, 256);
    c.fillStyle = '#f6f0d4'; c.beginPath(); c.arc(800, 60, 22, 0, 7); c.fill(); const r = L.rand(3); c.fillStyle = '#0e1230'; c.beginPath(); c.moveTo(0, 256); for (let x = 0; x <= 1024; x += 32) c.lineTo(x, 170 - r() * 50); c.lineTo(1024, 256); c.fill();
    for (let i = 0; i < 20; i++) { c.fillStyle = '#ffcf6a'; c.fillRect(r() * 1024, 190 + r() * 40, 4, 4); } }, { repeat: [1, 1] });
  land.wrapS = L.THREE.RepeatWrapping;
  const win = plane(L, 2.6, 1.3, new L.THREE.MeshBasicMaterial({ map: land }), [0, 2.0, -0.55]); win.material.userData.outlineParameters = { visible: false };
  box(L, 2.8, 0.12, 0.12, '#3a2418', [0, 2.7, -0.5]); box(L, 2.8, 0.12, 0.12, '#3a2418', [0, 1.3, -0.5]);
  box(L, 3.2, 0.5, 0.8, '#7a2a2a', [0, 0.45, 0.1]); box(L, 3.2, 1.2, 0.2, '#6a2424', [0, 1.1, -0.35]);
  lampOver(L, 0.9, 3.4, 1.0, { power: 6, color: '#ffd09a', cone: 0 });
  const lus = L.place(L.makeChar({ ...LUSTIG }), -0.35, 0.15, 0, 0.25);
  return { lus, land };
}
/** Wiener Kaffeehaus: Zeitungsstapel waechst, Kalender blaettert */
function viennaCafe(L) {
  warmSet(L, { bg: '#140e0a', key: '#ffdcb0', fill: '#d0c0e0', floor: '#6a4a40', amb: 0.95 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: checker(L, '#d8cdb8', '#3a2a24', [8, 13]) }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 14, 6, mat(L, '#ffffff', { map: plaster(L, '#8a6a4a', [4, 2]) }), [0, 3, -0.6]);
  for (let i = 0; i < 4; i++) card(L, 0.6, 0.8, (c, W, H) => { c.fillStyle = '#c8a050'; c.fillRect(0, 0, W, H); c.fillStyle = ['#6a3a3a', '#3a5a6a', '#5a6a3a', '#6a4a7a'][i]; c.fillRect(16, 16, W - 32, H - 32); }, { px: 200, pos: [-3 + i * 1.3, 2.4, -0.55] });
  const cal = card(L, 0.7, 0.9, () => {}, { px: 280, pos: [2.6, 2.2, -0.55] });
  const setCal = (d) => { const c = cal.userData.canvas.getContext('2d'), W = 280, H = 360; c.fillStyle = '#f4ecd8'; c.fillRect(0, 0, W, H); c.fillStyle = '#c8312f'; c.fillRect(0, 0, W, 70); L.fitText(c, 'WIEN', W / 2, 38, W - 40, 44, '700 $px "Playfair Display"', '#fff'); L.fitText(c, String(d), W / 2, 210, W - 40, 170, '700 $px "Playfair Display"', '#2a2a2a'); cal.userData.tex.needsUpdate = true; };
  setCal(3);
  cylinder(L, 0.5, 0.5, 0.04, mat(L, '#e9e4da', { roughness: 0.4 }), [0, 0.8, 1.1], [0, 0, 0], 24); cylinder(L, 0.05, 0.07, 0.8, '#2a2a2a', [0, 0.4, 1.1]);
  L.mug(0.3, 0.82, 1.25, '#f6f2ea');
  const papers = []; for (let k = 0; k < 10; k++) { const p = box(L, 0.42, 0.025, 0.3, mat(L, '#e8dfca'), [-0.22, 0.835 + k * 0.026, 1.1], [0, (k % 3 - 1) * 0.08, 0]); p.visible = false; papers.push(p); }
  lampOver(L, 0, 3.2, 1.2, { power: 7, color: '#ffd09a', cone: 0.03 });
  const lus = L.place(L.makeChar({ ...LUSTIG, hat: null }), 0.15, 0.55, 0);
  return { lus, papers, setCal };
}
/** Schlafzimmer der Poissons: Poisson im Bett mit dem Kaufvertrag */
function bedroomPoisson(L) {
  nightSet(L, { bg: '#0c0e20', key: '#ffd6ac', fill: '#b8bcf0', floor: '#4a4a80', amb: 0.8 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.planks([7, 11], '#5a3a28') }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 14, 6, mat(L, '#ffffff', { map: wallpaperDamask(L, '#3a4a6a', [8, 3]) }), [0, 3, -0.6]);
  L.windowFrame(-2.4, 2.6, -0.55, { night: true, w: 1.4, h: 1.6 });
  box(L, 1.6, 1.3, 0.1, '#5a3422', [0, 0.95, -0.4]); box(L, 1.6, 0.35, 2.1, '#6a4428', [0, 0.3, 0.6]); box(L, 1.5, 0.15, 2.0, mat(L, '#f2ece0'), [0, 0.55, 0.6]);
  box(L, 1.0, 0.2, 0.35, mat(L, '#ffffff'), [0, 0.72, -0.2]);
  box(L, 1.56, 0.36, 1.35, mat(L, '#8a3a4a'), [0, 0.8, 0.95]);
  box(L, 0.5, 0.6, 0.45, '#5a3422', [1.25, 0.3, -0.1]); cylinder(L, 0.12, 0.16, 0.25, mat(L, '#e8d8b0'), [1.25, 0.75, -0.1]); L.pointLight('#ffc98a', 3, [1.1, 1.0, 0.3], 4);
  const poi = noShadow(L.place(L.makeChar({ ...POISSON, expr: 'worried' }), 0, 0.15, 0, 0.42));
  const contract = card(L, 0.36, 0.48, (c, W, H) => { c.fillStyle = '#f4ecd8'; c.fillRect(0, 0, W, H); L.fitText(c, 'BILL OF SALE', W / 2, 40, W - 30, 34, '700 $px "Playfair Display"', '#2a2a2a'); L.fitText(c, 'TOUR EIFFEL', W / 2, 90, W - 30, 30, '700 $px "Playfair Display"', '#8a2f3a');
    c.fillStyle = 'rgba(40,40,60,0.5)'; for (let k = 0; k < 7; k++) c.fillRect(24, 130 + k * 28, W - 48, 5); c.strokeStyle = '#2a2a5a'; c.lineWidth = 3; c.beginPath(); c.moveTo(40, H - 40); c.bezierCurveTo(80, H - 70, 120, H - 20, 170, H - 50); c.stroke(); }, { px: 260, pos: [0.05, 1.35, 0.32], rot: [-0.15, 0, 0.08] });
  return { poi, contract };
}
/** Hotelzimmer: Polizei stuermt herein, Fenster offen, Papiere fliegen */
function hotelRoom(L) {
  warmSet(L, { bg: '#140c0a', key: '#ffdcb0', fill: '#c8c0e8', floor: '#6a4a40', amb: 0.95 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.planks([7, 11], '#5a3422') }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 14, 6, mat(L, '#ffffff', { map: wallpaperDamask(L, '#6a2a2a', [8, 3]) }), [0, 3, -0.6]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: wallpaperDamask(L, '#5a2424', [10, 3]) }), [sx * 5.5, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  L.windowFrame(1.8, 2.4, -0.55, { night: true, w: 1.6, h: 1.9 });
  const curtain = box(L, 0.6, 2.4, 0.06, '#c8a050', [2.9, 2.3, -0.3], [0, 0, 0.12]);
  box(L, 1.8, 0.45, 2.0, '#7a4a30', [-2.4, 0.25, 0.8]); box(L, 1.7, 0.2, 1.9, mat(L, '#f2ece0'), [-2.4, 0.55, 0.8]);
  box(L, 1.1, 0.75, 0.55, '#5a3422', [0.4, 0.38, 0.0]); box(L, 1.2, 0.05, 0.6, mat(L, '#d4aa3a', { metalness: 0.6 }), [0.4, 0.78, 0.0]);
  const papers = []; for (let k = 0; k < 8; k++) { const p = card(L, 0.3, 0.4, (c, W, H) => { c.fillStyle = '#f4ecd8'; c.fillRect(0, 0, W, H); c.fillStyle = 'rgba(40,40,60,0.5)'; for (let j = 0; j < 6; j++) c.fillRect(16, 30 + j * 26, W - 32, 5); }, { px: 160, double: true, pos: [0, 1, 0] }); papers.push([p, k]); }
  lampOver(L, 0, 3.4, 1.2, { power: 7, color: '#ffd09a', cone: 0 });
  const cops = [L.place(L.makeChar({ ...COP }), 3.6, 3.4, 0), L.place(L.makeChar({ ...COP, mustache: false, hairStyle: 'bald', hair: '#8a7a6a' }), 4.6, 4.4, 0)];
  return { cops, papers, curtain };
}
/** Atlantik in der Daemmerung: Ozeandampfer, Freiheitsstatue (gemalt) */
function ocean(L) {
  L.post.on = true; L.post.halftone = 0.04; L.newScene({ soft: true }); L.sky({ top: '#2a3a7a', bottom: '#ffa07a' });
  const T = L.THREE; L.scene.add(new T.HemisphereLight('#c8c8ff', '#4a3a48', 1.4)); const d = new T.DirectionalLight('#ffb080', 2.0); d.position.set(-20, 8, -30); L.scene.add(d);
  L.fog('#c88a7a', 0.006); L.bloom(0.7, 0.7, 0.9); L.grade({ vignette: 0.5, contrast: 1.06, sat: 1.12, grain: 0.04 });
  const wt = L.canvasTex(256, 256, (c) => { c.fillStyle = '#2a4a8a'; c.fillRect(0, 0, 256, 256); const r = L.rand(4); for (let i = 0; i < 200; i++) { c.fillStyle = `rgba(255,${180 + r() * 60},${140 + r() * 60},${0.15 + r() * 0.3})`; c.fillRect(r() * 256, r() * 256, 10 + r() * 30, 2); } }, { repeat: [20, 20] });
  const water = plane(L, 400, 400, mat(L, '#ffffff', { map: wt, roughness: 0.2, metalness: 0.2 }), [0, 0, -50], [-Math.PI / 2, 0, 0]);
  const ship = new L.THREE.Group(); L.scene.add(ship); ship.position.set(-8, 0, -30);
  ship.add(L.mesh(new L.THREE.BoxGeometry(14, 2.2, 2.6), mat(L, '#1a1a22'), { pos: [0, 1.0, 0] })); ship.add(L.mesh(new L.THREE.BoxGeometry(14, 0.5, 2.62), mat(L, '#8a1f1f'), { pos: [0, 0.1, 0] }));
  ship.add(L.mesh(new L.THREE.BoxGeometry(10, 1.4, 2.2), mat(L, '#f2ece0'), { pos: [-0.5, 2.8, 0] })); ship.add(L.mesh(new L.THREE.BoxGeometry(7, 0.9, 1.8), mat(L, '#f2ece0'), { pos: [-0.5, 3.9, 0] }));
  for (const x of [-3, 0, 3]) { ship.add(L.mesh(new L.THREE.CylinderGeometry(0.55, 0.6, 2.6, 16), mat(L, '#d8a030'), { pos: [x, 5.4, 0] })); ship.add(L.mesh(new L.THREE.CylinderGeometry(0.57, 0.57, 0.5, 16), mat(L, '#1a1a1a'), { pos: [x, 6.6, 0] })); }
  for (let i = 0; i < 14; i++) ship.add(L.mesh(new L.THREE.CircleGeometry(0.12, 10), emissive(L, '#ffd080', 1.2), { pos: [-6 + i * 0.9, 1.4, 1.31], shadow: false }));
  const lib = spriteCard(L, 6, 12, (c, W, H) => { c.fillStyle = '#3a5a5a'; c.strokeStyle = '#1a2a2a'; c.lineWidth = 6;
    c.fillRect(W * 0.3, H * 0.68, W * 0.4, H * 0.32); c.fillRect(W * 0.36, H * 0.58, W * 0.28, H * 0.12);
    c.beginPath(); c.moveTo(W * 0.38, H * 0.58); c.lineTo(W * 0.42, H * 0.3); c.lineTo(W * 0.58, H * 0.3); c.lineTo(W * 0.62, H * 0.58); c.closePath(); c.fill();
    c.beginPath(); c.arc(W * 0.5, H * 0.26, W * 0.08, 0, 7); c.fill(); for (let k = 0; k < 7; k++) { const a = -Math.PI / 2 + (k - 3) * 0.3; c.beginPath(); c.moveTo(W * 0.5, H * 0.24); c.lineTo(W * 0.5 + Math.cos(a) * W * 0.13, H * 0.24 + Math.sin(a) * W * 0.13); c.lineWidth = 8; c.strokeStyle = '#3a5a5a'; c.stroke(); }
    c.fillRect(W * 0.56, H * 0.06, W * 0.05, H * 0.24); c.fillStyle = '#ffd27a'; c.shadowColor = '#ffd27a'; c.shadowBlur = 40; c.beginPath(); c.arc(W * 0.585, H * 0.05, W * 0.05, 0, 7); c.fill(); }, { px: 300 });
  lib.position.set(14, 6, -60);
  return { ship, water: wt };
}
/** Hinterzimmer mit der "Geldmaschine" (Mahagoni-Kiste mit Kurbel), Wanduhr */
function moneyRoom(L) {
  warmSet(L, { bg: '#120c0a', key: '#ffdcb0', fill: '#c8c0e8', floor: '#6a4a40', amb: 0.9 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.planks([7, 11], '#4a3024') }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 14, 6, mat(L, '#ffffff', { map: L.wallpaper('#4a5a4a', '#52624f', [8, 3]) }), [0, 3, -0.6]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: L.wallpaper('#44523f', '#4a5a46', [10, 3]) }), [sx * 5.5, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  box(L, 2.4, 0.08, 1.1, '#5a3a24', [0, 0.95, 1.1]); for (const sx of [-1.15, 1.15]) box(L, 0.08, 0.95, 1.0, '#4a2a1a', [sx, 0.47, 1.1]);
  const mb = new L.THREE.Group(); mb.position.set(-0.1, 0.99, 1.05); L.scene.add(mb); const gold = mat(L, '#d4aa3a', { metalness: 0.7, roughness: 0.3 });
  mb.add(L.mesh(new L.THREE.BoxGeometry(0.9, 0.5, 0.55), mat(L, '#6a2a1a', { roughness: 0.35 }), { pos: [0, 0.25, 0] }));
  for (const [x, y] of [[-0.45, 0.25], [0.45, 0.25]]) mb.add(L.mesh(new L.THREE.BoxGeometry(0.04, 0.52, 0.57), gold, { pos: [x, y, 0] }));
  mb.add(L.mesh(new L.THREE.BoxGeometry(0.5, 0.03, 0.02), mat(L, '#141010'), { pos: [0, 0.12, 0.28] }));
  const crank = new L.THREE.Group(); crank.position.set(0.47, 0.32, 0); mb.add(crank); crank.add(L.mesh(new L.THREE.CylinderGeometry(0.03, 0.03, 0.12, 10), gold, { rot: [0, 0, Math.PI / 2], pos: [0.05, 0, 0] })); crank.add(L.mesh(new L.THREE.BoxGeometry(0.03, 0.2, 0.03), gold, { pos: [0.11, 0.08, 0] })); crank.add(L.mesh(new L.THREE.SphereGeometry(0.035, 10, 8), mat(L, '#2a1a10'), { pos: [0.11, 0.18, 0] }));
  for (let k = 0; k < 3; k++) mb.add(L.mesh(new L.THREE.CylinderGeometry(0.04, 0.04, 0.02, 12), gold, { pos: [-0.25 + k * 0.12, 0.42, 0.28], rot: [Math.PI / 2, 0, 0] }));
  const bill = (blank) => card(L, 0.4, 0.17, (c, W, H) => { c.fillStyle = blank ? '#f6f2e6' : '#cfe0c0'; c.fillRect(0, 0, W, H); if (!blank) { c.strokeStyle = '#2a5a2a'; c.lineWidth = 6; c.strokeRect(6, 6, W - 12, H - 12); L.fitText(c, '100', 50, H / 2, 70, 50, '700 $px "Playfair Display"', '#2a5a2a'); L.fitText(c, '100', W - 50, H / 2, 70, 50, '700 $px "Playfair Display"', '#2a5a2a'); c.fillStyle = '#2a5a2a'; c.beginPath(); c.ellipse(W / 2, H / 2, 40, 46, 0, 0, 7); c.fill(); } }, { px: 360, pos: [-0.1, 1.11, 1.33], rot: [-Math.PI / 2, 0, 0] });
  const b1 = bill(false), b2 = bill(true); b2.visible = false;
  const clock = new L.THREE.Group(); clock.position.set(1.9, 2.6, -0.55); L.scene.add(clock); clock.add(L.mesh(new L.THREE.CylinderGeometry(0.4, 0.4, 0.06, 28), mat(L, '#efe6d2'), { rot: [Math.PI / 2, 0, 0] })); clock.add(L.mesh(new L.THREE.TorusGeometry(0.4, 0.04, 6, 28), gold));
  const hh = new L.THREE.Group(); hh.position.z = 0.05; clock.add(hh); hh.add(L.mesh(new L.THREE.BoxGeometry(0.035, 0.22, 0.01), mat(L, '#1a1414'), { pos: [0, 0.1, 0] }));
  const mh = new L.THREE.Group(); mh.position.z = 0.06; clock.add(mh); mh.add(L.mesh(new L.THREE.BoxGeometry(0.025, 0.32, 0.01), mat(L, '#1a1414'), { pos: [0, 0.15, 0] }));
  lampOver(L, 0, 3.2, 1.2, { power: 8, color: '#ffd09a', cone: 0.04 });
  const door = box(L, 1.1, 2.4, 0.08, '#5a3422', [-3.2, 1.2, -0.45]);
  const buyer = L.place(L.makeChar({ ...BUYER }), 0.75, 0.4, 0), lus = L.place(L.makeChar({ ...LUSTIG }), -0.85, 0.4, 0);
  buyer.userData.lookAt = [-0.1, 1.1, 1.05]; lus.userData.lookAt = [0.75, 1.8, 0.4];
  return { crank, b1, b2, hh, mh, buyer, lus };
}
/** Buero in Chicago: Schreibtisch, Jalousie-Licht, Zigarrenrauch */
function chicagoOffice(L) {
  nightSet(L, { bg: '#0a0c14', fogC: '#1a1a24', fogD: 0.025, key: '#ffd8a8', fill: '#a8b4e0', floor: '#3a3a5a', amb: 0.75 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.planks([7, 11], '#3a2418') }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 14, 6, mat(L, '#ffffff', { map: plaster(L, '#3a3a44', [4, 2]) }), [0, 3, -0.6]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: plaster(L, '#34343e', [6, 2]) }), [sx * 5.5, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  card(L, 2.4, 2.0, (c, W, H) => { const gr = c.createLinearGradient(0, 0, 0, H); gr.addColorStop(0, '#0e1230'); gr.addColorStop(1, '#2a2a50'); c.fillStyle = gr; c.fillRect(0, 0, W, H);
    const r = L.rand(2); for (let i = 0; i < 14; i++) { const x = i * W / 14, hh = 120 + r() * 260; c.fillStyle = '#141838'; c.fillRect(x, H - hh, W / 14 - 4, hh); for (let k = 0; k < 20; k++) if (r() < 0.4) { c.fillStyle = '#ffcf6a'; c.fillRect(x + 6 + (k % 2) * 14, H - hh + 12 + Math.floor(k / 2) * 18, 6, 8); } }
    c.fillStyle = 'rgba(20,16,12,0.85)'; for (let y = 0; y < H; y += 26) c.fillRect(0, y, W, 13); }, { px: 480, lit: true, pos: [-1.6, 2.5, -0.55] });
  for (let y = 0; y < 8; y++) plane(L, 2.2, 0.08, emissive(L, '#ffd9a0', 0.35), [2.2, 1.4 + y * 0.22, -0.54], [0, 0, -0.25]);
  box(L, 2.6, 0.08, 1.2, mat(L, '#4a2a1a', { roughness: 0.35 }), [0, 0.92, 1.0]); box(L, 2.5, 0.85, 0.06, '#3a2014', [0, 0.45, 1.57]); for (const sx of [-1.25, 1.25]) box(L, 0.08, 0.92, 1.1, '#3a2014', [sx, 0.46, 1.0]);
  cylinder(L, 0.06, 0.1, 0.4, mat(L, '#c9a24a', { metalness: 0.6 }), [-0.85, 1.16, 0.75]); cylinder(L, 0.12, 0.22, 0.18, mat(L, '#2f6a4a'), [-0.85, 1.42, 0.75]); L.pointLight('#ffd09a', 7, [-0.6, 1.8, 1.4], 6); L.pointLight('#ffd09a', 4, [1.2, 2.6, 3.0], 7);
  cylinder(L, 0.1, 0.12, 0.05, mat(L, '#5a5a5a', { metalness: 0.6 }), [0.7, 0.98, 0.8]);
  const boss = L.place(L.makeChar({ ...BOSS }), 0.1, 0.3, 0);
  const lus = L.place(L.makeChar({ ...LUSTIG }), 1.6, 2.3, 0); boss.userData.lookAt = [1.6, 1.8, 2.3]; lus.userData.lookAt = [0.1, 1.7, 0.3];
  const smoke = []; for (let i = 0; i < 8; i++) { const s = L.glow('#c8c8d8', 0.4, 0.35); smoke.push(s); }
  const brief = new L.THREE.Group(); L.scene.add(brief); brief.add(L.mesh(new L.THREE.BoxGeometry(0.55, 0.36, 0.14), mat(L, '#5a3a22'))); brief.add(L.mesh(new L.THREE.TorusGeometry(0.08, 0.02, 6, 12, Math.PI), mat(L, '#2a1a10'), { pos: [0, 0.2, 0] }));
  return { boss, lus, smoke, brief };
}
/** Gefaengnismauer bei Nacht, Fenster mit Bettlaken-Seil, Suchscheinwerfer */
function jailWall(L) {
  nightSet(L, { bg: '#070912', fogC: '#10142a', fogD: 0.03, key: '#d8e0ff', fill: '#7f8cc0', floor: '#2a3050', amb: 0.8, bloomS: 0.8 });
  L.backdrop('night', { z: -60, y: 20, w: 160, h: 50 });
  plane(L, 60, 60, mat(L, '#2a2a36'), [0, 0, 0], [-Math.PI / 2, 0, 0]);
  box(L, 16, 9, 1, mat(L, '#ffffff', { map: brick(L, '#5a5a6a', [8, 5]) }), [0, 4.5, -1]);
  const winY = 6.2; box(L, 1.0, 1.1, 0.2, '#1a1a24', [0.4, winY, -0.45]); for (let k = 0; k < 4; k++) cylinder(L, 0.025, 0.025, 1.0, mat(L, '#6a6a7a', { metalness: 0.6 }), [0.1 + k * 0.2, winY, -0.38]);
  const rope = new L.THREE.Group(); L.scene.add(rope); const sheet = mat(L, '#e8e4dc');
  for (let i = 0; i < 12; i++) { const y = winY - 0.5 - i * 0.48; rope.add(L.mesh(new L.THREE.CylinderGeometry(0.05, 0.05, 0.5, 8), sheet, { pos: [0.4 + Math.sin(i * 1.3) * 0.04, y, -0.3], rot: [0, 0, Math.sin(i) * 0.08] })); if (i % 3 === 2) rope.add(L.mesh(new L.THREE.SphereGeometry(0.09, 10, 8), sheet, { pos: [0.4, y - 0.22, -0.3] })); }
  const tower = new L.THREE.Group(); tower.position.set(-5, 0, -3); L.scene.add(tower); tower.add(L.mesh(new L.THREE.BoxGeometry(1.4, 11, 1.4), mat(L, '#4a4a58'), { pos: [0, 5.5, 0] })); tower.add(L.mesh(new L.THREE.BoxGeometry(2, 0.3, 2), mat(L, '#3a3a48'), { pos: [0, 11.1, 0] }));
  const beam = L.lightCone([0, 0, 0], { r: 2.2, h: 14, color: '#e8f0ff', opacity: 0.08 }); beam.geometry.translate(0, -7, 0); beam.position.set(-5, 11, -3);
  L.pointLight('#c8d4ff', 4, [0.4, 4, 1.5], 8);
  const lus = noShadow(L.place(L.makeChar({ ...LUSTIG, hat: null, coat: '#5a5a62', lapels: null, tie: null, pinstripe: '#7a7a82', expr: 'smirk' }), 0.4, -0.25, 0, 3.0));
  return { beam, lus };
}
/** Alcatraz im Nebel bei Nacht */
function alcatraz(L) {
  L.post.on = true; L.post.halftone = 0.05; L.newScene({ bg: '#0a1020', soft: true });
  const T = L.THREE; L.scene.add(new T.HemisphereLight('#8fa0d0', '#1a2030', 1.2)); L.scene.add(new T.AmbientLight('#4a5a88', 0.6));
  const d = new T.DirectionalLight('#a8b8ff', 1.2); d.position.set(-10, 12, 8); L.scene.add(d);
  L.sky({ top: '#0a1030', bottom: '#3a4a70' }); L.fog('#5a6a88', 0.025); L.bloom(0.8, 0.7, 0.85); L.grade({ vignette: 0.6, contrast: 1.05, sat: 0.9, grain: 0.05 });
  const wt = L.canvasTex(256, 256, (c) => { c.fillStyle = '#1a2a4a'; c.fillRect(0, 0, 256, 256); const r = L.rand(4); for (let i = 0; i < 160; i++) { c.fillStyle = `rgba(160,190,255,${0.1 + r() * 0.2})`; c.fillRect(r() * 256, r() * 256, 10 + r() * 30, 2); } }, { repeat: [24, 24] });
  plane(L, 400, 400, mat(L, '#ffffff', { map: wt, roughness: 0.2, metalness: 0.2 }), [0, 0, -40], [-Math.PI / 2, 0, 0]);
  const isl = new L.THREE.Group(); isl.position.set(0, 0, -22); L.scene.add(isl); const rock = mat(L, '#4a4a52');
  for (const [x, y, z, s] of [[0, 0, 0, 5], [-4, -0.5, 1, 3.5], [4, -0.8, 0.5, 3.8], [-1, 0.5, -2, 4]]) isl.add(L.mesh(new L.THREE.SphereGeometry(s, 14, 10), rock, { pos: [x, y - s * 0.55, z], scale: [1.3, 0.7, 1] }));
  for (const [x, z, w, h] of [[-1.5, 0, 7, 2.4], [2.5, -1, 4, 1.8]]) { const tx = L.canvasTex(512, 160, (c) => { c.fillStyle = '#d8d4c8'; c.fillRect(0, 0, 512, 160); for (let i = 0; i < 26; i++) for (let k = 0; k < 3; k++) { c.fillStyle = (i * 7 + k) % 5 === 0 ? '#ffcf7a' : '#2a2a34'; c.fillRect(8 + i * 19.4, 20 + k * 44, 9, 24); } L.paintNoise(c, 512, 160, 3, 1); });
    const m = new L.THREE.MeshStandardMaterial({ map: tx, roughness: 0.85 }); m.userData.outlineParameters = { visible: false }; isl.add(L.mesh(new L.THREE.BoxGeometry(w, h, 2.4), m, { pos: [x, 2.2 + h / 2, z] })); }
  isl.add(L.mesh(new L.THREE.CylinderGeometry(0.35, 0.45, 5, 10), mat(L, '#e8e4dc'), { pos: [-5, 4.4, -0.5] }));
  const lh = L.glow('#fff4d0', 2.2, 1.6); lh.position.set(-5, 7.1, -22.5);
  const beam = L.lightCone([0, 0, 0], { r: 1.6, h: 22, color: '#fff4d0', opacity: 0.06 }); beam.geometry.translate(0, -11, 0); beam.position.set(-5, 7, -22.5);
  const ferry = new L.THREE.Group(); L.scene.add(ferry); ferry.add(L.mesh(new L.THREE.BoxGeometry(3, 0.6, 1.2), mat(L, '#2a2a30'), { pos: [0, 0.3, 0] })); ferry.add(L.mesh(new L.THREE.BoxGeometry(1.6, 0.6, 1.0), mat(L, '#e8e4dc'), { pos: [-0.2, 0.9, 0] }));
  for (let i = 0; i < 4; i++) ferry.add(L.mesh(new L.THREE.CircleGeometry(0.08, 8), emissive(L, '#ffd080', 1.2), { pos: [-0.8 + i * 0.4, 0.95, 0.51], shadow: false }));
  return { beam, ferry };
}
/** Schreibtisch mit Totenschein */
function certificateDesk(L) {
  warmSet(L, { bg: '#0e0a08', fogD: 0.0, amb: 0.6 });
  plane(L, 20, 20, mat(L, '#ffffff', { map: L.planks([5, 5], '#4a2e1e') }), [0, 0, 0], [-Math.PI / 2, 0, 0]);
  L.pointLight('#ffd9a0', 5, [0.7, 1.8, 0.6], 6);
  let cv; const t = L.canvasTex(720, 1000, (c) => { cv = c; });
  const draw = (occ) => { const c = cv; c.fillStyle = '#efe6cc'; c.fillRect(0, 0, 720, 1000); c.strokeStyle = '#4a4a3a'; c.lineWidth = 4; c.strokeRect(20, 20, 680, 960);
    L.fitText(c, 'CERTIFICATE OF DEATH', 360, 80, 620, 50, '700 $px "Playfair Display"', '#2a2a2a'); L.fitText(c, 'STATE OF MISSOURI', 360, 130, 620, 30, '400 $px monospace', '#3a3a3a');
    const rows = [['NAME', 'Victor Lustig'], ['DATE OF DEATH', 'March 11, 1947'], ['PLACE', 'Springfield, Missouri'], ['OCCUPATION', occ]];
    rows.forEach(([k, v], i) => { const y = 260 + i * 150; c.fillStyle = '#5a5a4a'; c.fillRect(50, y + 40, 620, 3); L.fitText(c, k, 52, y - 10, 300, 28, '700 $px monospace', '#5a5a4a', 'left'); if (v) L.fitText(c, v, 60, y + 10, 600, 54, '700 $px Caveat', '#1a2a6a', 'left'); });
    L.paintNoise(c, 720, 1000, 5, 0.7); t.needsUpdate = true; };
  draw('');
  const paper = L.mesh(new L.THREE.BoxGeometry(1.44, 0.02, 2.0), mat(L, '#ffffff', { map: t }), { pos: [0, 0.01, 0], rot: [0, 0.04, 0] }); L.scene.add(paper);
  const pen = new L.THREE.Group(); L.scene.add(pen); pen.add(L.mesh(new L.THREE.CylinderGeometry(0.03, 0.025, 0.7, 12), mat(L, '#1a1a1a', { roughness: 0.3 }), { rot: [Math.PI / 2, 0, 0], pos: [0, 0, 0.35] })); pen.add(L.mesh(new L.THREE.ConeGeometry(0.025, 0.08, 10), mat(L, '#d4aa3a', { metalness: 0.7 }), { rot: [-Math.PI / 2, 0, 0], pos: [0, 0, -0.03] }));
  pen.rotation.set(0.5, 0.6, 0);
  return { draw, pen };
}

// ------------------------------------------------------------ Hilfen
function setE(ch, e) { if (ch.userData.parts.expr !== e) { ch.userData.parts.expr = e; ch.userData.setExpr(e); } }
function talk(ch, t, on, base = 'smirk') { setE(ch, on && Math.floor(t * 7) % 2 ? 'talk' : base); }

// ------------------------------------------------------------ Shots
export const shots = {
  // 1 · In 1925, a man sold the Eiffel Tower.
  tower_sold(L, dur) {
    const S = parisNight(L, { sign: 'SOLD' });
    const lus = L.place(L.makeChar({ ...LUSTIG }), -0.48, 1.6, 0), poi = L.place(L.makeChar({ ...POISSON, expr: 'happy' }), 0.48, 1.66, 0);
    return (t) => { const u = t / dur; const sh = Math.sin(t * 9) * 0.12;
      L.spritePose(lus, { t, arms: [[0.14, 0], [1.25 + sh, -0.25]], hold2: L.hold.cane(), holdHand: 0 }); L.spritePose(poi, { t, arms: [[1.25 - sh, -0.25], [0.14, 0]] });
      L.dof(cam(L, u, { from: [0.2, 1.4, 8.5], to: [0.1, 1.55, 6.6], look: [0, 4.0, -10], lookTo: [0, 3.0, -6], fov: 50 }), 0.0012, 0.007); };
  },
  // 2 · Then he came back and tried to sell it again.
  tower_again(L, dur) {
    const S = parisNight(L, { sign: 'SOLD' });
    const lus = L.place(L.makeChar({ ...LUSTIG }), 0, 2.2, 0);
    let flipped = false;
    return (t) => { const u = t / dur; if (u > 0.35 && !flipped) { flipped = true; setSign(L, S.sign, 'FOR SALE', '#2f6a4a'); }
      setE(lus, u > 0.55 && u < 0.8 ? 'happy' : 'smirk'); L.spritePose(lus, { t, arms: [[0.14, 0], [2.3, -0.4]], hold2: L.hold.cane() });
      L.dof(cam(L, u, { from: [0.6, 1.5, 6.2], to: [0.3, 1.6, 5.4], look: [0, 3.5, -8], fov: 50 }), 0.0012, 0.007); };
  },
  // 3 · His name was Victor Lustig. It started with a newspaper.
  cafe_paper(L, dur) {
    const S = cafe(L);
    return (t) => { const u = t / dur; L.spritePose(S.lus, { t, sit: 1, arms: [[0.7, -1.6], [0.7, -1.6]], hold: L.hold.paper('LE MATIN') });
      L.dof(cam(L, u, { from: [1.9, 1.7, 5.6], to: [1.5, 1.65, 4.8], look: [0.4, 1.55, 0.62], fov: 48 }), 0.0018, 0.009); };
  },
  // 4 · The tower was rusting, and repairs were costing Paris a fortune.
  headline(L, dur) {
    cafe(L); const np = card(L, 0.68, 0.92, (c, W, H) => { c.fillStyle = '#efe6d2'; c.fillRect(0, 0, W, H); L.fitText(c, 'LE MATIN', W / 2, 60, W - 60, 70, '900 $px "Playfair Display"', '#1a1a1a'); c.fillStyle = '#1a1a1a'; c.fillRect(30, 100, W - 60, 5);
      L.fitText(c, 'EIFFEL TOWER', W / 2, 170, W - 60, 70, '900 $px "Playfair Display"', '#1a1a1a'); L.fitText(c, 'RUSTING!', W / 2, 240, W - 60, 70, '900 $px "Playfair Display"', '#8a1f1f'); L.fitText(c, 'Repairs cost Paris a fortune', W / 2, 300, W - 60, 34, '700 $px "Playfair Display"', '#2a2a2a');
      c.strokeStyle = '#3a3a3a'; c.lineWidth = 6; c.beginPath(); c.moveTo(W / 2, 340); c.lineTo(W / 2 - 60, 560); c.lineTo(W / 2 + 60, 560); c.closePath(); c.stroke(); c.fillStyle = 'rgba(160,80,30,0.6)'; for (let k = 0; k < 30; k++) c.fillRect(W / 2 - 50 + (k * 37) % 100, 400 + (k * 53) % 150, 8, 8);
      c.fillStyle = 'rgba(30,30,30,0.5)'; for (let k = 0; k < 8; k++) c.fillRect(30 + (k % 2) * (W / 2), 600 + Math.floor(k / 2) * 30, W / 2 - 50, 6); L.paintNoise(c, W, H, 4, 0.8); }, { px: 520, pos: [0.47, 0.79, 1.12], rot: [-Math.PI / 2, 0, 0.12] });
    return (t) => { const u = t / dur; L.dof(cam(L, u, { from: [0.65, 2.7, 1.75], to: [0.62, 2.1, 1.5], look: [0.6, 0.78, 1.1], fov: 46, e: L.easeOut }), 0.003, 0.01); };
  },
  // 5 · So Lustig printed fake government letters.
  forge_letters(L, dur) {
    const S = printShop(L);
    const lus = L.place(L.makeChar({ ...LUSTIG, hat: null }), -0.35, 0.45, 0);
    return (t) => { const u = t / dur; const ph = (t * 1.6) % 1; const down = ph > 0.45 && ph < 0.6;
      S.stamp.position.set(0.42, 1.07 + (down ? 0 : 0.18 + Math.sin(ph * Math.PI) * 0.1), 0.95); if (down) S.seal.visible = true;
      L.spritePose(lus, { t, arms: [[0.14, 0], [0.9, -0.9]] });
      L.dof(cam(L, u, { from: [1.2, 2.1, 4.6], to: [1.0, 1.95, 3.9], look: [0.1, 1.2, 1.1], fov: 46 }), 0.0018, 0.009); };
  },
  // 6 · He invited scrap metal dealers to the fanciest hotel in Paris.
  hotel_lobby(L, dur) {
    const S = hotelLobby(L);
    return (t) => { const u = t / dur; S.dealers.forEach((d, k) => { L.moveTo(d, d.position.x, L.lerp(-7 - k * 1.3, -2.2 - k * 1.3, u)); L.spritePose(d, { t: t + k, walk: 1 }); });
      L.spritePose(S.lus, { t, arms: [[0.14, 0], [1.6, -0.2]], hold2: L.hold.cane() }); S.lus.userData.lookAt = [0, 1.6, -4];
      L.dof(cam(L, u, { from: [2.2, 3.4, 8.2], to: [1.8, 2.6, 6.6], look: [0.2, 1.8, -2.5], fov: 50 }), 0.0012, 0.007); };
  },
  // 7 · "Top secret," he told them. "The city is scrapping the tower. Who wants it?"
  secret_meeting(L, dur) {
    const S = meetingRoom(L, { lustigAt: [1.55, 0.2] });
    S.ds.forEach((d) => { d.userData.lookAt = [1.55, 1.8, 0.2]; });
    return (t) => { const u = t / dur; const fl = u < 0.35;
      talk(S.lus, t, !fl, 'smirk'); L.spritePose(S.lus, { t, arms: fl ? [[0.14, 0], [0.6, -2.9]] : [[0.14, 0], [1.4 + Math.sin(t * 4) * 0.2, -0.4]] });
      S.ds.forEach((d, k) => { setE(d, u > 0.5 ? 'surprised' : 'blank'); L.spritePose(d, { t: t + k, sit: 1 }); });
      L.dof(cam(L, u, { from: [0.8, 2.0, 7.0], to: [0.8, 1.95, 6.2], look: [0.5, 1.45, 0.8], fov: 50 }), 0.0016, 0.008); };
  },
  // 8 · He watched which dealer wanted it most: a nervous newcomer named André Poisson.
  dealers_faces(L, dur) {
    const S = meetingRoom(L, { lustigAt: [2.6, 0.2] });
    return (t) => { const u = t / dur; S.ds.forEach((d, k) => L.spritePose(d, { t: t + k, sit: 1, sweat: k === 2 && u > 0.6 })); setE(S.poisson, u > 0.6 ? 'gasp' : 'worried');
      L.dof(cam(L, u, { from: [-1.65, 1.55, 3.9], to: [-0.05, 1.5, 3.4], look: [-1.65, 1.45, 0.2], lookTo: [-0.05, 1.4, 0.2], fov: 44, e: (x) => L.ease(Math.min(1, x * 1.25)) }), 0.003, 0.011); };
  },
  // 9 · But Poisson's wife thought something smelled fishy.
  wife_fishy(L, dur) {
    const S = diningRoom(L);
    return (t) => { const u = t / dur; L.spritePose(S.mad, { t, sit: 1, arms: [[0.55, -2.4], [0.55, -2.4]] }); L.spritePose(S.poi, { t, sit: 1 });
      setE(S.mad, u > 0.4 ? 'squint' : 'stern'); S.fish.rotation.y = Math.sin(t * 2) * 0.1;
      L.dof(cam(L, u, { from: [0.2, 1.7, 5.0], to: [0.1, 1.6, 4.2], look: [0, 1.3, 0.7], fov: 46 }), 0.0018, 0.009); };
  },
  // 10 · So Lustig did something brilliant. He confessed.
  confess(L, dur) {
    const S = meetingRoom(L, { dealers: false, lustigAt: [0.6, 2.4] });
    const poi = L.place(L.makeChar({ ...POISSON }), -0.5, 2.5, 0); poi.userData.lookAt = [0.6, 1.8, 2.4]; S.lus.userData.lookAt = [-0.5, 1.6, 2.5];
    return (t) => { const u = t / dur; setE(S.lus, u < 0.5 ? 'smirk' : 'sad'); L.spritePose(S.lus, { t, arms: [[0.14, 0], [0.55, -2.5]], tilt: -0.08 * L.ease(u) });
      L.spritePose(poi, { t });
      L.dof(cam(L, u, { from: [0.9, 2.05, 5.4], to: [0.75, 2.0, 4.9], look: [0.6, 1.95, 2.4], fov: 42 }), 0.003, 0.011); };
  },
  // 11 · He admitted he was just a poorly paid official, who'd need a little bribe.
  bribe_hint(L, dur) {
    const S = meetingRoom(L, { dealers: false, lustigAt: [0.6, 2.4] });
    const poi = L.place(L.makeChar({ ...POISSON }), -0.5, 2.5, 0); poi.userData.lookAt = [0.6, 1.8, 2.4]; S.lus.userData.lookAt = [-0.5, 1.6, 2.5];
    return (t) => { const u = t / dur; talk(S.lus, t, u < 0.85, 'sad');
      const rub = u > 0.45; L.spritePose(S.lus, { t, arms: rub ? [[0.14, 0], [1.2, -1.2 + Math.sin(t * 14) * 0.12]] : [[0.5, 0.4], [0.5, 0.4]] });
      setE(poi, rub ? 'surprised' : 'worried'); L.spritePose(poi, { t });
      L.dof(cam(L, u, { from: [0.2, 1.85, 6.0], to: [0.1, 1.85, 5.4], look: [0.05, 1.6, 2.45], fov: 46 }), 0.0022, 0.01); };
  },
  // 12 · And that's what sold it.
  poisson_relief(L, dur) {
    const S = meetingRoom(L, { dealers: false, lustigAt: [0.6, 2.4] });
    const poi = L.place(L.makeChar({ ...POISSON, expr: 'happy' }), -0.5, 2.5, 0); poi.userData.lookAt = [0.6, 1.8, 2.4];
    return (t) => { const u = t / dur; L.spritePose(poi, { t, laugh: 0, tilt: Math.sin(t * 8) * 0.06 }); L.spritePose(S.lus, { t });
      L.dof(cam(L, u, { from: [-0.6, 1.8, 4.4], to: [-0.55, 1.78, 4.1], look: [-0.5, 1.7, 2.5], fov: 42 }), 0.003, 0.011); };
  },
  // 13 · Because when someone confesses to a small crime, you stop looking for a big one.
  aha_lens(L, dur) {
    const S = ahaStage(L);
    return (t) => { const u = t / dur; const rv = L.ease(L.clamp((u - 0.45) / 0.45));
      S.cone.material.opacity = 0.12 * rv; S.fake.visible = rv > 0.05; S.fake.material.color.setScalar(rv);
      S.lens.position.set(0.1 + Math.sin(t * 2) * 0.05, 1.0, 0.75);
      L.dof(cam(L, u, { from: [0.2, 1.3, 2.8], to: [0.3, 2.4, 7.5], look: [0, 0.9, 0.6], lookTo: [0, 4.2, -6], fov: 50 }), 0.0018, 0.009); };
  },
  // 14 · Poisson paid for the tower, plus the bribe.
  money_table(L, dur) {
    const S = meetingRoom(L, { dealers: false, lustigAt: [1.7, 0.2] });
    const stacks = Array.from({ length: 5 }, () => { const g = new L.THREE.Group(); L.scene.add(g); for (let k = 0; k < 3; k++) g.add(L.mesh(new L.THREE.BoxGeometry(0.3, 0.03, 0.14), mat(L, ['#5a9a5a', '#6aaa66', '#7aba74'][k]), { pos: [0, 0.015 + k * 0.032, 0] })); g.add(L.mesh(new L.THREE.BoxGeometry(0.05, 0.1, 0.145), mat(L, '#e9d9a8'), { pos: [0, 0.05, 0] })); return g; });
    return (t) => { const u = t / dur; stacks.forEach((g, i) => { const k = L.ease(L.clamp((u - i * 0.12) / 0.35)); g.position.set(L.lerp(-1.4, 1.2, k) , 0.88 + (i % 2) * 0.1, 1.0 + (i % 3) * 0.15); g.visible = u > i * 0.12 - 0.02; });
      L.spritePose(S.lus, { t, arms: [[0.14, 0], [1.1, -0.6]] }); setE(S.lus, u > 0.6 ? 'happy' : 'smirk');
      L.dof(cam(L, u, { from: [-0.4, 2.1, 4.6], to: [0.0, 2.0, 4.1], look: [0.9, 1.3, 0.8], fov: 46 }), 0.002, 0.009); };
  },
  // 15 · Lustig fled to Vienna with a suitcase of cash.
  train_vienna(L, dur) {
    const S = train(L);
    return (t) => { const u = t / dur; S.land.offset.x = t * 0.25; L.spritePose(S.lus, { t, sit: 1, arms: [[0.14, 0], [0.6, -1.0]], hold: L.hold.suitcase() }); setE(S.lus, 'smirk');
      L.dof(cam(L, u, { from: [0.9, 1.8, 4.6], to: [0.7, 1.75, 4.0], look: [-0.1, 1.5, 0.15], fov: 46 }), 0.0018, 0.009); };
  },
  // 16 · Every day, he checked the papers. Nothing.
  papers_vienna(L, dur) {
    const S = viennaCafe(L);
    return (t) => { const u = t / dur; const n = Math.min(10, 1 + Math.floor(u * 11)); S.papers.forEach((p, k) => { p.visible = k < n; }); if (S.lastN !== n) { S.lastN = n; S.setCal(3 + n); }
      setE(S.lus, u > 0.75 ? 'happy' : 'blank'); L.spritePose(S.lus, { t, sit: 1, arms: [[0.7, -1.6], [0.7, -1.6]], hold: L.hold.paper('WIENER ZEITUNG') });
      L.dof(cam(L, u, { from: [-0.6, 1.9, 4.4], to: [-0.4, 1.85, 3.8], look: [0.05, 1.3, 0.8], fov: 46 }), 0.002, 0.009); };
  },
  // 17 · Poisson was too embarrassed to tell anyone he'd bought the Eiffel Tower.
  poisson_bed(L, dur) {
    const S = bedroomPoisson(L);
    return (t) => { const u = t / dur; L.spritePose(S.poi, { t, sweat: true, arms: [[0.6, -1.9], [0.6, -1.9]] }); setE(S.poi, u > 0.5 ? 'cry' : 'worried');
      S.contract.rotation.z = 0.08 + Math.sin(t * 9) * 0.03;
      L.dof(cam(L, u, { from: [0.3, 1.7, 3.8], to: [0.2, 1.65, 3.3], look: [0, 1.3, 0.2], fov: 44 }), 0.0025, 0.01); };
  },
  // 18 · So Lustig came back and tried the whole thing again.
  hotel_again(L, dur) {
    const S = hotelLobby(L, { dealerSet: 2 });
    return (t) => { const u = t / dur; S.dealers.forEach((d, k) => { L.moveTo(d, d.position.x, L.lerp(-6.2 - k * 1.3, -2.6 - k * 1.3, u)); L.spritePose(d, { t: t + k, walk: 1 }); });
      L.spritePose(S.lus, { t, arms: [[0.14, 0], [2.4, -0.3]], hold2: L.hold.cane() }); setE(S.lus, 'happy'); S.lus.userData.lookAt = [0, 1.6, -4];
      L.dof(cam(L, u, { from: [-2.0, 2.4, 7.4], to: [-1.4, 2.2, 6.2], look: [0.4, 1.7, -1.5], fov: 50 }), 0.0012, 0.007); };
  },
  // 19a · This time, the buyer went to the police …
  police_hotel(L, dur) {
    const S = hotelRoom(L);
    return (t) => { const u = t / dur; S.cops.forEach((c, k) => { L.moveTo(c, L.lerp(3.6 + k, 2.0 + k * 0.9, L.easeOut(u)), L.lerp(3.4 + k, 2.4 + k * 0.6, L.easeOut(u))); L.spritePose(c, { t: t + k, walk: u < 0.9 ? 1 : 0, arms: [[0.14, 0], [1.6, -0.3]] }); c.userData.lookAt = [0, 1.2, 0]; });
      S.papers.forEach(([p, k]) => { const a = t * 2 + k; p.position.set(Math.sin(a) * 1.2 + (k - 4) * 0.25, 2.6 - ((t * 0.9 + k * 0.3) % 2.4), 1.0 + Math.cos(a) * 0.6); p.rotation.set(a, a * 0.7, a * 0.3); });
      S.curtain.rotation.z = 0.12 + Math.sin(t * 6) * 0.15;
      L.dof(cam(L, u, { from: [-1.4, 2.2, 6.8], to: [-1.1, 2.1, 6.2], look: [1.6, 1.5, 1.8], fov: 52 }), 0.0014, 0.008); };
  },
  // 19b · … and Lustig fled to America.
  liner_liberty(L, dur) {
    const S = ocean(L);
    return (t) => { const u = t / dur; S.ship.position.x = -8 + u * 5; S.water.offset.y = t * 0.02;
      L.dof(cam(L, u, { from: [-2, 3.2, 8], to: [1, 3.6, 7], look: [-4, 3.5, -30], lookTo: [4, 4.5, -40], fov: 50 }), 0.0006, 0.004); };
  },
  // 20 · There, he sold a money machine that printed perfect hundred-dollar bills.
  money_box(L, dur) {
    const S = moneyRoom(L);
    return (t) => { const u = t / dur; S.crank.rotation.x = t * 5; const k = L.ease(L.clamp((u - 0.3) / 0.5)); S.b1.position.set(-0.1, 1.11, 1.33 + 0.25 * k);
      setE(S.buyer, u > 0.6 ? 'beam' : 'surprised'); L.spritePose(S.buyer, { t, arms: [[1.6, -0.6], [1.6, -0.6]] }); L.spritePose(S.lus, { t, arms: [[0.14, 0], [1.0, -0.9]] });
      L.dof(cam(L, u, { from: [0.5, 2.2, 4.6], to: [0.3, 2.0, 3.9], look: [-0.1, 1.3, 1.0], fov: 46 }), 0.002, 0.009); };
  },
  // 21 · It took six hours to print each one.
  six_hours(L, dur) {
    const S = moneyRoom(L);
    return (t) => { const u = t / dur; S.mh.rotation.z = -u * Math.PI * 2 * 6; S.hh.rotation.z = -u * Math.PI; S.crank.rotation.x = t * 3;
      setE(S.buyer, u > 0.5 ? 'sleep' : 'blank'); L.spritePose(S.buyer, { t, tilt: u > 0.5 ? 0.15 : 0 }); L.spritePose(S.lus, { t });
      L.dof(cam(L, u, { from: [1.2, 2.5, 2.4], to: [1.0, 2.4, 2.0], look: [1.9, 2.5, -0.55], lookTo: [1.3, 1.9, 0.0], fov: 46 }), 0.0025, 0.01); };
  },
  // 22 · By the time it started printing blank paper, he was gone.
  blank_paper(L, dur) {
    const S = moneyRoom(L); S.b1.visible = false; S.b2.visible = true; S.lus.visible = false; S.lus.userData.shadow.visible = false;
    return (t) => { const u = t / dur; const k = L.ease(L.clamp(u / 0.5)); S.b2.position.set(-0.1, 1.11, 1.33 + 0.25 * k);
      setE(S.buyer, u > 0.45 ? 'gasp' : 'blank'); L.spritePose(S.buyer, { t, sweat: u > 0.5 });
      L.dof(cam(L, u, { from: [-1.2, 2.0, 4.6], to: [-0.8, 1.95, 4.0], look: [0.0, 1.3, 0.9], fov: 48 }), 0.002, 0.009); };
  },
  // 23 · The story goes he even conned Al Capone, by giving his money back.
  capone_office(L, dur) {
    const S = chicagoOffice(L);
    return (t) => { const u = t / dur; L.spritePose(S.boss, { t, sit: 1, arms: [[0.14, 0], [0.8, -1.5]], hold: L.hold.cigar() }); L.spritePose(S.lus, { t, arms: [[0.14, 0], [0.4, -0.3]] });
      const cp = S.boss.userData.handWorld(1, -40); S.smoke.forEach((s, i) => { const k = ((t * 0.4 + i / 8) % 1); s.position.set(cp.x + Math.sin(k * 6 + i) * 0.15, cp.y + k * 1.4, cp.z + 0.1); s.material.opacity = 0.35 * (1 - k); s.scale.setScalar(0.3 + k * 0.7); });
      S.brief.position.set(1.0, 0.98 + 0.18, 1.0);
      L.dof(cam(L, u, { from: [2.2, 2.0, 6.2], to: [1.8, 1.95, 5.4], look: [0.4, 1.55, 0.9], fov: 50 }), 0.0016, 0.008); };
  },
  // 24 · He borrowed fifty thousand, returned every cent, and Capone tipped him five grand for his honesty.
  capone_tip(L, dur) {
    const S = chicagoOffice(L);
    const tip = new L.THREE.Group(); L.scene.add(tip); for (let k = 0; k < 2; k++) tip.add(L.mesh(new L.THREE.BoxGeometry(0.28, 0.03, 0.13), mat(L, ['#5a9a5a', '#7aba74'][k]), { pos: [0, 0.015 + k * 0.032, 0] }));
    return (t) => { const u = t / dur;
      const there = u < 0.25 ? L.ease(u / 0.25) : u < 0.55 ? 1 : 1 - L.ease((u - 0.55) / 0.2);
      S.brief.position.set(L.lerp(1.0, -0.3, there), 1.16, 1.0); const tk = L.ease(L.clamp((u - 0.75) / 0.2)); tip.position.set(L.lerp(-0.2, 0.9, tk), 0.97, 1.2); tip.visible = u > 0.74;
      setE(S.boss, u > 0.6 ? 'happy' : 'stern'); L.spritePose(S.boss, { t, sit: 1, arms: [[0.14, 0], [0.8, -1.5]], hold: L.hold.cigar() });
      setE(S.lus, u > 0.85 ? 'smirk' : 'blank'); L.spritePose(S.lus, { t, arms: [[0.14, 0], [0.4, -0.3]] });
      const cp = S.boss.userData.handWorld(1, -40); S.smoke.forEach((s, i) => { const k = ((t * 0.4 + i / 8) % 1); s.position.set(cp.x + Math.sin(k * 6 + i) * 0.15, cp.y + k * 1.4, cp.z + 0.1); s.material.opacity = 0.35 * (1 - k); s.scale.setScalar(0.3 + k * 0.7); });
      L.dof(cam(L, u, { from: [0.4, 3.0, 5.6], to: [0.6, 2.8, 5.0], look: [0.8, 1.3, 1.3], fov: 50 }), 0.0016, 0.008); };
  },
  // 25 · Eventually, the police caught him printing fake money.
  raid(L, dur) {
    const S = printShop(L);
    const lus = L.place(L.makeChar({ ...LUSTIG, hat: null, expr: 'gasp' }), -0.35, 0.45, 0);
    const cops = [L.place(L.makeChar({ ...COP }), 1.05, 3.4, 0), L.place(L.makeChar({ ...COP, mustache: false }), -1.1, 3.6, 0)];
    const flash = L.glow('#ffffff', 6, 0.0); flash.position.set(0, 2, 3);
    return (t) => { const u = t / dur; cops.forEach((c, k) => { L.moveTo(c, c.position.x, L.lerp(3.4 + k * 0.2, 2.5, L.easeOut(u))); L.spritePose(c, { t: t + k, walk: u < 0.8 ? 1 : 0, arms: [[0.14, 0], [1.5, -0.2]] }); c.userData.lookAt = [-0.35, 1.6, 0.45]; });
      L.spritePose(lus, { t, arms: [[2.6, 0.3], [2.6, 0.3]] }); const f = Math.max(0, 1 - Math.abs(u - 0.35) * 10); flash.material.opacity = f; flash.material.color.setScalar(2 * f);
      L.dof(cam(L, u, { from: [0.4, 2.2, 6.6], to: [0.3, 2.1, 5.8], look: [0, 1.4, 1.5], fov: 50 }), 0.0015, 0.008); };
  },
  // 26 · He escaped from jail on a rope of bedsheets.
  bedsheet_escape(L, dur) {
    const S = jailWall(L);
    return (t) => { const u = t / dur; S.beam.rotation.z = Math.sin(t * 0.8) * 0.5; S.lus.position.y = L.lerp(3.0, 0.9, L.ease(u)); if (S.lus.userData.shadow) S.lus.userData.shadow.visible = false;
      L.spritePose(S.lus, { t, arms: [[2.8, -0.2], [2.9, -0.2]], legs: [Math.sin(t * 6) * 0.2, -Math.sin(t * 6) * 0.2] });
      L.dof(cam(L, u, { from: [1.6, 2.2, 7.0], to: [1.4, 2.6, 6.2], look: [0.4, 4.4, -0.5], lookTo: [0.4, 3.0, -0.5], fov: 52 }), 0.0012, 0.007); };
  },
  // 27 · They arrested him again and sent him to Alcatraz.
  alcatraz(L, dur) {
    const S = alcatraz(L);
    return (t) => { const u = t / dur; S.beam.rotation.z = Math.PI / 2 * 0.9; S.beam.rotation.y = t * 0.9; S.ferry.position.set(L.lerp(6, 2, u), 0, -10);
      L.dof(cam(L, u, { from: [2, 3.0, 8], to: [1, 2.6, 5], look: [0, 3, -22], fov: 50 }), 0.0008, 0.005); };
  },
  // 28 · When he died in 1947, someone filled out his death certificate.
  certificate_desk(L, dur) {
    const S = certificateDesk(L);
    return (t) => { const u = t / dur; S.pen.position.set(0.45 + Math.sin(t * 3) * 0.08, 0.32, 0.55 + Math.cos(t * 2) * 0.05);
      L.dof(cam(L, u, { from: [0.35, 2.6, 1.7], to: [0.2, 2.0, 1.2], look: [0, 0, 0.0], fov: 44, e: L.easeOut }), 0.0025, 0.01); };
  },
  // 29 · Under "occupation," they wrote: "apprentice salesman."
  certificate_close(L, dur) {
    const S = certificateDesk(L); const word = 'apprentice salesman'; let last = -1;
    return (t) => { const u = t / dur; const n = Math.round(word.length * L.clamp((u - 0.15) / 0.6)); if (n !== last) { last = n; S.draw(word.slice(0, n)); }
      const k = n / word.length; S.pen.position.set(-0.6 + k * 0.9, 0.06, 0.6);
      L.dof(cam(L, u, { from: [-0.15, 2.1, 1.0], to: [-0.15, 1.95, 0.92], look: [-0.15, 0, 0.42], fov: 44 }), 0.003, 0.011); };
  },
  // 30 · Not bad for an apprentice.
  final_tower(L, dur) {
    const S = parisNight(L, { sign: 'SOLD' });
    bench(L, 0.9, 2.2, -0.1); bowlerHat(L, [0.7, 0.49, 2.25]); L.pointLight('#ffc98a', 5, [1.4, 2.2, 3.2], 5); const cn = cylinder(L, 0.02, 0.02, 0.95, '#6a4a2a', [1.55, 0.5, 2.3], [0, 0, 0.35]);
    return (t) => { const u = t / dur; L.dof(cam(L, u, { from: [0.9, 1.1, 4.2], to: [0.6, 1.8, 7.8], look: [0.8, 0.8, 2.2], lookTo: [0, 5.0, -20], fov: 48 }), 0.0014, 0.008); };
  },
};
