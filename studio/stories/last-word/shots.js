// "He Sold His Last Word" – Stil nach Vorlagen-Analyse: weiche, bemalte 3D-Kulissen OHNE Konturen,
// gezeichnete 2D-Figuren mit Szenenlicht, Neon-Woerter, Tiefenunschaerfe, Nebel, Bloom.
// Abstaende: Figur ↔ Objekt >= 0,6 (Laufwege), bei Nahkontakt (Hand am Tresen) >= 0,1.

// ------------------------------------------------------------ Figuren (eigene Figuren)
const THEO = { style: '2d', build: 'adult', body: 'egg', coat: '#2f6f73', knit: true, scarf: '#c8312f', hairStyle: 'messy', hair: '#1e1a1c', skin: '#f4e3cf', stubble: true, expr: 'worried', scale: 1.0 };
const GIRL = { style: '2d', build: 'kid', body: 'egg', coat: '#8a63c9', hairStyle: 'pigtails', hair: '#5a3524', ribbon: '#ffd21f', skin: '#f8e6d4', blush: true, expr: 'smile', scale: 0.92 };
const KEEPER = { style: '2d', build: 'adult', body: 'egg', coat: '#3a3550', apron: '#e9e2d0', hairStyle: 'slick', hair: '#2a2630', glasses: '#d8c27a', skin: '#efe3d6', expr: 'smirk', scale: 1.02 };
const RICH = { style: '2d', build: 'adult', body: 'egg', coat: '#d9a53a', robe: '#f6e6a8', hairStyle: 'bald', hair: '#5a4030', shades: true, mustache: true, mustacheColor: '#3b2a1a', skin: '#f6dcc4', expr: 'beam', scale: 1.05 };

// --- Figuren im Zeichenstil der Vorlage (look: 'ref'): heller Kopf, plastische Haare, hoher Pillen-Rumpf, heller Aussenrand
const THEO_R = { style: '2d', look: 'ref', build: 'tall', coat: '#2f7f86', knit: true, collar: '#f2efe6', scarf: '#c8312f', hairStyle: 'swoop', hair: '#4a2f24', skin: '#f7f1ea', expr: 'worried', scale: 0.86 };
const GIRL_R = { style: '2d', look: 'ref', build: 'kid2', coat: '#8a63c9', collar: '#f4f0f8', hairStyle: 'bangs', puffs: true, hair: '#7a4128', ribbon: '#ffd21f', skin: '#f9f3ec', blush: true, expr: 'smile', scale: 0.8 };
const KEEPER_R = { style: '2d', look: 'ref', build: 'tall', coat: '#4a3a5e', vest: '#2f2740', collar: '#f2efe6', tie: '#8a2f3a', badge: '#e8dcc0', hairStyle: 'slick2', hair: '#1f1a22', glasses: '#d8c27a', skin: '#f3efe9', expr: 'smirk', scale: 0.88 };
const WORDS = ['hello', 'Tuesday', 'please', 'sunshine', 'pickle', 'maybe', 'gravy', 'always', 'thanks', 'brave', 'cozy', 'puddle', 'giggle', 'home', 'banana', 'yes', 'wonder', 'snow', 'sorry', 'kitten',
  'later', 'cocoa', 'friend', 'okay', 'hush', 'dream', 'pancake', 'blue', 'goodbye', 'hug', 'tiny', 'honey', 'jelly', 'spring', 'lucky', 'moon', 'socks', 'toast', 'cheers', 'nap'];
const NEON = ['#ffd27a', '#ff9fd0', '#8fd8ff', '#ffe9b0', '#b8a2ff', '#9dffcf', '#ffb37a'];

// ------------------------------------------------------------ Bausteine
/** Nachtlicht im Stil der Vorlage: viel blaues Fuelllicht (alles bleibt lesbar), Mondlicht mit Schatten */
function nightLights(L, { amb = 1, moon = [-4, 9, 6], shadowSize = 10 } = {}) {
  const T = L.THREE;
  L.scene.add(new T.HemisphereLight('#8f9cff', '#2a2148', 1.5 * amb));
  L.scene.add(new T.AmbientLight('#4a5aa8', 0.9 * amb));
  const d = new T.DirectionalLight('#a9b8ff', 1.5 * amb); d.position.set(...moon); d.castShadow = true; d.shadow.mapSize.set(1024, 1024);
  Object.assign(d.shadow.camera, { left: -shadowSize, right: shadowSize, top: shadowSize, bottom: -shadowSize, near: 0.5, far: 60 }); d.shadow.bias = -0.0008; d.shadow.radius = 4; L.scene.add(d);
}
/** Haengelampe mit dezentem Lichtkegel */
function lampOver(L, x, y, z, { power = 9, color = '#ffc27a', cone = 0.05 } = {}) {
  L.hangLamp(x, y, z, { power, color, shade: '#2a3a36', cone: false });
  if (cone) L.lightCone([x, y - 0.12, z], { r: 1.3, h: y - 0.15, color, opacity: cone });
}
function checker(L, a = '#d8d0bd', b = '#26283a', repeat = [6, 6]) {
  return L.canvasTex(256, 256, (g, w, h) => { for (let y = 0; y < 4; y++) for (let x = 0; x < 4; x++) { g.fillStyle = (x + y) % 2 ? a : b; g.fillRect(x * 64, y * 64, 64, 64); } L.paintNoise(g, w, h, 13, 0.8); }, { repeat });
}
function brick(L, base = '#7a4a3a', repeat = [4, 4]) {
  return L.canvasTex(256, 256, (g, w, h) => { g.fillStyle = L.shade(base, -0.25); g.fillRect(0, 0, w, h); const r = L.rand(9);
    for (let y = 0; y < 16; y++) for (let x = -1; x < 5; x++) { g.fillStyle = L.shade(base, (r() - 0.5) * 0.16); g.fillRect(x * 64 + (y % 2) * 32 + 2, y * 16 + 2, 60, 13); } L.paintNoise(g, w, h, 17, 1); }, { repeat });
}
function plaster(L, base = '#2a3550', repeat = [3, 2]) {
  return L.canvasTex(256, 256, (g, w, h) => { g.fillStyle = base; g.fillRect(0, 0, w, h); L.paintNoise(g, w, h, 21, 1.6); }, { repeat });
}
function mat(L, color, o = {}) { const m = new L.THREE.MeshStandardMaterial({ color, roughness: 0.8, metalness: 0, ...o }); m.userData.outlineParameters = { visible: false }; return m; }
function plane(L, w, h, material, pos, rot = [0, 0, 0]) { const m = L.mesh(new L.THREE.PlaneGeometry(w, h), material, { pos, rot, shadow: false }); L.scene.add(m); return m; }
function emissive(L, color, k = 1.4) { const m = new L.THREE.MeshBasicMaterial({ color: new L.THREE.Color(color).multiplyScalar(k) }); m.userData.outlineParameters = { visible: false }; return m; }

/** Glas mit leuchtendem Wort darin */
function wordJar(L, word, color, s = 1) {
  const g = new L.THREE.Group(); g.scale.setScalar(s);
  g.add(L.mesh(new L.THREE.CylinderGeometry(0.2, 0.2, 0.46, 20, 1, true), mat(L, '#cfe6ff', { transparent: true, opacity: 0.2, roughness: 0.15, side: L.THREE.DoubleSide, depthWrite: false }), { pos: [0, 0.26, 0], shadow: false }));
  g.add(L.mesh(new L.THREE.CylinderGeometry(0.2, 0.2, 0.03, 20), mat(L, '#7a5a34'), { pos: [0, 0.02, 0] }));
  g.add(L.mesh(new L.THREE.CylinderGeometry(0.21, 0.21, 0.05, 20), mat(L, '#b08a4a', { metalness: 0.4, roughness: 0.4 }), { pos: [0, 0.5, 0] }));
  g.add(L.mesh(new L.THREE.CylinderGeometry(0.15, 0.13, 0.08, 16), mat(L, '#9a7448'), { pos: [0, 0.56, 0] }));
  const gl = L.glow(color, 0.55, 0.7); gl.position.set(0, 0.26, 0); g.add(gl);
  if (word) { const w = L.neonWord(word, { color, h: 0.13, strength: 1.35 }); const k = Math.min(1, 0.34 / w.scale.x); w.scale.multiplyScalar(k); w.position.set(0, 0.26, 0); g.add(w); }
  return g;
}
/** Regal mit Faechern voller Wortglaeser (Rueckwand des Ladens) */
function jarWall(L, { cols = 9, rows = 6, x0 = -3.85, y0 = 0.35, cw = 0.86, chh = 0.66, z = -0.3, seed = 3, empty = 0.12, skip = [4, 5] } = {}) {
  const r = L.rand(seed), wood = mat(L, '#3b2618'), inner = mat(L, '#1a1420');
  const W = cols * cw, H = rows * chh;
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(W + 0.12, H + 0.12, 0.08), inner, { pos: [x0 + W / 2, y0 + H / 2, z - 0.22] }));
  for (let i = 0; i <= cols; i++) L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.06, H + 0.1, 0.5), wood, { pos: [x0 + i * cw, y0 + H / 2, z] }));
  for (let j = 0; j <= rows; j++) L.scene.add(L.mesh(new L.THREE.BoxGeometry(W + 0.1, 0.06, 0.5), wood, { pos: [x0 + W / 2, y0 + j * chh, z] }));
  let k = 0;
  for (let j = 0; j < rows; j++) for (let i = 0; i < cols; i++) {
    if (skip && i === skip[0] && j === skip[1]) continue;
    if (r() < empty) { if (r() < 0.5) L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.4, 0.22, 0.3), mat(L, ['#6b4a35', '#4f5d7a', '#7a3a3a'][Math.floor(r() * 3)]), { pos: [x0 + (i + 0.5) * cw, y0 + j * chh + 0.14, z] })); continue; }
    const jw = wordJar(L, WORDS[(k++ * 7 + seed) % WORDS.length], NEON[Math.floor(r() * NEON.length)], 0.85);
    jw.position.set(x0 + (i + 0.5) * cw + (r() - 0.5) * 0.12, y0 + j * chh + 0.03, z + 0.02); L.scene.add(jw);
  }
}
/** Messing-Waage */
function scale(L, x, y, z) {
  const g = new L.THREE.Group(); g.position.set(x, y, z); const br = mat(L, '#c9a24a', { metalness: 0.6, roughness: 0.35 });
  g.add(L.mesh(new L.THREE.CylinderGeometry(0.16, 0.2, 0.06, 20), br)); g.add(L.mesh(new L.THREE.CylinderGeometry(0.025, 0.025, 0.5, 8), br, { pos: [0, 0.28, 0] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(0.7, 0.03, 0.03), br, { pos: [0, 0.52, 0] }));
  for (const sx of [-0.33, 0.33]) { g.add(L.mesh(new L.THREE.CylinderGeometry(0.14, 0.1, 0.04, 20), br, { pos: [sx, 0.34, 0] })); g.add(L.mesh(new L.THREE.CylinderGeometry(0.005, 0.005, 0.18, 4), br, { pos: [sx, 0.43, 0] })); }
  L.scene.add(g); return g;
}
function register(L, x, y, z) {
  const g = new L.THREE.Group(); g.position.set(x, y, z); L.scene.add(g);
  g.add(L.mesh(new L.THREE.BoxGeometry(0.62, 0.3, 0.46), mat(L, '#8a2f2a', { metalness: 0.3, roughness: 0.5 }), { pos: [0, 0.15, 0] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(0.5, 0.26, 0.2), mat(L, '#c9a24a', { metalness: 0.5, roughness: 0.4 }), { pos: [0, 0.42, -0.08], rot: [-0.3, 0, 0] }));
  for (let i = 0; i < 4; i++) for (let j = 0; j < 3; j++) g.add(L.mesh(new L.THREE.CylinderGeometry(0.03, 0.03, 0.03, 8), mat(L, '#efe6d2'), { pos: [-0.15 + i * 0.1, 0.32, 0.06 + j * 0.06] }));
  const tag = plane(L, 0.4, 0.12, emissive(L, '#ffcf6a', 1.0), [0, 0.5, 0.03]); g.add(tag);
  return g;
}
/** Laden-Tresen: dunkles Holz mit Messingkante. Oberkante y = 1.06 */
function counter(L, x, z, w = 4.4, d = 0.9) {
  const g = new L.THREE.Group(); g.position.set(x, 0, z); L.scene.add(g);
  g.add(L.mesh(new L.THREE.BoxGeometry(w, 1.0, d), mat(L, '#6a4026'), { pos: [0, 0.5, 0] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(w + 0.1, 0.06, d + 0.1), mat(L, '#8a5a36', { roughness: 0.45 }), { pos: [0, 1.03, 0] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(w + 0.12, 0.03, 0.03), mat(L, '#c9a24a', { metalness: 0.6, roughness: 0.35 }), { pos: [0, 1.0, d / 2 + 0.06] }));
  for (let i = 0; i < 5; i++) g.add(L.mesh(new L.THREE.BoxGeometry(w / 5 - 0.12, 0.7, 0.02), mat(L, '#7a4c2e'), { pos: [-w / 2 + (i + 0.5) * w / 5, 0.5, d / 2 + 0.01] }));
  return g;
}

/** Wand-Details im Laden: Holzvertaefelung, Rohre, Uhr, Plakate, Tuer mit warmem Glas */
function shopDressing(L) {
  const wood = mat(L, '#3f2a1c');
  for (let i = 0; i < 12; i++) L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.85, 0.7, 0.04), mat(L, '#2c4a48'), { pos: [-5.2 + i * 0.95, 0.5, -0.46] }));
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(12, 0.08, 0.1), wood, { pos: [0, 0.92, -0.45] }));
  for (const y of [5.05, 5.25]) L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.06, 0.06, 12, 10), mat(L, '#7a6a5a', { metalness: 0.5, roughness: 0.4 }), { pos: [0, y, -0.25], rot: [0, 0, Math.PI / 2] }));
  // Uhr
  const clock = L.canvasTex(256, 256, (c) => { c.fillStyle = '#efe6d2'; c.beginPath(); c.arc(128, 128, 120, 0, 7); c.fill(); c.strokeStyle = '#3a2a1a'; c.lineWidth = 12; c.stroke(); c.lineWidth = 6;
    for (let i = 0; i < 12; i++) { const a = i / 12 * Math.PI * 2; c.beginPath(); c.moveTo(128 + Math.cos(a) * 95, 128 + Math.sin(a) * 95); c.lineTo(128 + Math.cos(a) * 108, 128 + Math.sin(a) * 108); c.stroke(); }
    c.lineWidth = 8; c.beginPath(); c.moveTo(128, 128); c.lineTo(128, 60); c.moveTo(128, 128); c.lineTo(178, 140); c.stroke(); });
  L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.38, 0.38, 0.06, 32), mat(L, '#ffffff', { map: clock }), { pos: [3.1, 4.6, -0.45], rot: [Math.PI / 2, 0, 0] }));
  // Plakate
  const post = (txt, sub, col) => L.canvasTex(300, 420, (c) => { c.fillStyle = col; c.fillRect(0, 0, 300, 420); c.strokeStyle = '#1a1410'; c.lineWidth = 8; c.strokeRect(10, 10, 280, 400);
    L.fitText(c, txt, 150, 120, 250, 64, '700 $px "Playfair Display"', '#1a1410'); L.fitText(c, sub, 150, 250, 250, 44, '700 $px Caveat', '#5a1a1a'); L.paintNoise(c, 300, 420, 5, 1.2); });
  L.scene.add(L.mesh(new L.THREE.PlaneGeometry(0.75, 1.05), mat(L, '#ffffff', { map: post('WORDS\nWANTED', 'top price for "love"', '#e8d6a8') }), { pos: [-4.4, 2.4, -0.44], shadow: false }));
  L.scene.add(L.mesh(new L.THREE.PlaneGeometry(0.75, 1.05), mat(L, '#ffffff', { map: post('NO REFUNDS', 'once sold, gone', '#d9b39a') }), { pos: [4.35, 2.2, -0.44], shadow: false }));
  // Tuer rechts mit warmem Glas
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.08, 2.6, 1.4), mat(L, '#4a2e1e'), { pos: [5.15, 1.3, 3.2] }));
  L.scene.add(L.mesh(new L.THREE.PlaneGeometry(1.0, 1.1), emissive(L, '#ffcf8a', 0.9), { pos: [5.1, 1.9, 3.2], rot: [0, -Math.PI / 2, 0], shadow: false }));
}
/** Wort-Laden innen (Nacht). Tresen z 1.4 (Vorderkante 1.85). Ladenbesitzer hinter dem Tresen z 0.55. */
function wordShop(L, { keeper = true, theo = true, theoAt = [1.25, 2.75], keeperAt = [-0.15, 0.55], keeperExpr = 'smirk', theoExpr = 'worried', light = 1, chair = true, counterJar = true, lamp = true, ledger = true, theoCfg = THEO, keeperCfg = KEEPER, refLight = false } = {}) {
  L.post.on = true; L.post.halftone = 0.12;
  L.newScene({ bg: '#0b0d1c', soft: true });
  nightLights(L, { moon: [3, 8, 9], shadowSize: 7 });
  L.fog('#141838', 0.03); L.bloom(0.6, 0.55, 0.9);
  L.grade({ tint: [0.95, 0.97, 1.08], vignette: 0.62, contrast: 1.1, grain: 0.045, sat: 1.1 });
  L.spriteTint('#ffffff', '#ffc98a'); if (refLight) L.spriteLight('#ffd6ac', '#4a5290', -0.6, 0.1, 0.8, '#c4c0f2'); else L.spriteLight('#ffd7a8', '#3a4580', -0.4);
  // Raum
  plane(L, 14, 22, mat(L, '#ffffff', { map: checker(L, '#9a8c74', '#2c2e40', [8, 13]), roughness: 0.5 }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  shopDressing(L);
  plane(L, 12, 6, mat(L, '#ffffff', { map: plaster(L, '#243556', [4, 2]) }), [0, 3, -0.55]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: plaster(L, '#1f2d4a', [6, 2]) }), [sx * 5.2, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(12, 0.9, 0.06), mat(L, '#1a3a3a'), { pos: [0, 0.45, -0.5] }));
  jarWall(L);
  // Neon-Schild + Preisliste an der Seitenwand
  const n1 = L.neonWord('FRESH WORDS', { color: '#ff6fb5', h: 0.42, strength: 1.6 }); n1.position.set(-4.6, 4.55, 0.4); L.scene.add(n1);
  const n2 = L.neonWord('cash paid', { color: '#8fd8ff', h: 0.3, font: 'Caveat', strength: 1.5 }); n2.position.set(-4.6, 4.1, 0.4); L.scene.add(n2);
  const price = L.canvasTex(512, 720, (c) => { c.fillStyle = '#1b1712'; c.fillRect(0, 0, 512, 720); c.strokeStyle = '#c9a24a'; c.lineWidth = 10; c.strokeRect(14, 14, 484, 692);
    L.fitText(c, 'TODAY\'S PRICES', 256, 80, 440, 52, '700 $px "Playfair Display"', '#f3e3b0');
    [['small words', '$'], ['days of the week', '$$'], ['manners', '$$'], ['songs', '$$$'], ['goodnight', '$$$$'], ['family words', '$$$$$']].forEach(([a, b], i) => {
      L.fitText(c, a, 40, 190 + i * 88, 300, 40, '700 $px Caveat', '#efe6d2', 'left'); L.fitText(c, b, 470, 190 + i * 88, 150, 40, '700 $px Fredoka', i === 5 ? '#ffd27a' : '#c9a24a', 'right'); }); });
  const pb = L.mesh(new L.THREE.PlaneGeometry(1.1, 1.55), mat(L, '#ffffff', { map: price }), { pos: [4.9, 2.6, 1.6], rot: [0, -Math.PI / 2, 0], shadow: false }); L.scene.add(pb);
  // Tresen & Requisiten
  counter(L, 0, 1.4);
  scale(L, -1.35, 1.06, 1.35); register(L, 1.55, 1.06, 1.3);
  const ledgerTex = L.canvasTex(512, 360, (c) => { c.fillStyle = '#b8ac90'; c.fillRect(0, 0, 512, 360); c.strokeStyle = 'rgba(80,110,170,0.35)'; c.lineWidth = 2; for (let y = 40; y < 360; y += 30) { c.beginPath(); c.moveTo(20, y); c.lineTo(492, y); c.stroke(); } c.fillStyle = '#6b4a35'; c.fillRect(250, 0, 12, 360); });
  if (ledger) L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.9, 0.04, 0.62), mat(L, '#ffffff', { map: ledgerTex }), { pos: [0.15, 1.08, 1.45], rot: [0, 0.15, 0] }));
  const jar = wordJar(L, null, '#ffd27a', 1.0); jar.position.set(-0.55, 1.06, 1.3); if (counterJar) L.scene.add(jar);
  // Namensglas: hellstes Glas oben in der Mitte (Fach 4/5)
  const nameJar = wordJar(L, 'Rosie', '#fff0c0', 0.85); nameJar.position.set(0.02, 3.68, -0.28); L.scene.add(nameJar);
  const ng = L.glow('#ffe6a0', 1.0, 0.9); ng.position.set(0.02, 3.9, -0.1); const nameGlow = ng;
  if (chair) barberChair(L, -3.0, 2.4);
  if (lamp) lampOver(L, 0.1, 3.3, 1.3, { power: 12 * light }); else L.pointLight('#ffc27a', 6 * light, [0.1, 3.0, 2.0], 8);
  L.pointLight('#7f8fff', 3, [-3.5, 3.5, 3.5], 9);           // kuehles Fuelllicht von links
  L.pointLight('#ffb070', 2.2, [0.5, 1.3, 3.6], 5);           // warmer Schein auf die Tresenfront
  L.pointLight('#ff9fd0', 1.6, [-4.4, 4.2, 1.0], 4);          // Neon-Schein
  const out = { jar };
  out.nameJar = nameJar; out.nameGlow = nameGlow;
  if (keeper) { out.keeper = L.place(L.makeChar({ ...keeperCfg, expr: keeperExpr }), keeperAt[0], keeperAt[1], 0); }
  if (theo) { out.theo = L.place(L.makeChar({ ...theoCfg, expr: theoExpr }), theoAt[0], theoAt[1], 0); out.theo.userData.lookAt = [keeperAt[0], 1.9, keeperAt[1]]; if (out.keeper) out.keeper.userData.lookAt = [theoAt[0], 1.9, theoAt[1]]; }
  return out;
}

/** Strasse am Suedufer bei Nacht: Laeden mit Neon-Woertern, Feuerleitern, nasse Strasse, Regen */
function southStreet(L, { rainOn = true } = {}) {
  L.post.on = true; L.post.halftone = 0.1;
  L.newScene({ bg: '#0b0e22', soft: true });
  nightLights(L, { moon: [-6, 10, 4], shadowSize: 16 });
  L.fog('#1a2452', 0.022); L.bloom(0.7, 0.6, 0.85);
  L.grade({ tint: [0.93, 0.97, 1.1], vignette: 0.6, contrast: 1.1, grain: 0.045, sat: 1.12 });
  L.spriteTint('#ffffff', '#ffc98a'); L.spriteLight('#ffd2a0', '#33407a', 0.3);
  L.backdrop('night', { z: -80, y: 26, w: 220, h: 70 });
  // nasse Strasse + Gehwege (Strasse laeuft in die Tiefe, -z)
  const road = mat(L, '#ffffff', { map: L.cobble([6, 30], '#3f4466'), roughness: 0.35, metalness: 0.1 });
  plane(L, 7, 80, road, [0, 0, -20], [-Math.PI / 2, 0, 0]);
  for (const sx of [-1, 1]) L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.6, 0.16, 80), mat(L, '#ffffff', { map: L.tiles([2, 40], '#6f7092') }), { pos: [sx * 4.8, 0.08, -20], shadow: false }));
  const PAL = ['#7a4a3a', '#5a4a6a', '#6a5040', '#3f5a6a', '#7a5a3a', '#4f4a5f'];
  const signs = ['WORDS', 'WE BUY WORDS', 'WORDS 24H', 'USED WORDS', 'WORDS', 'CASH 4 WORDS'];
  for (const sx of [-1, 1]) for (let i = 0; i < 7; i++) {
    const z = 2 - i * 5.2, k = i + (sx > 0 ? 3 : 0), h = 7 + ((i * 5 + (sx > 0 ? 2 : 0)) % 3) * 1.6;
    const b = new L.THREE.Group(); b.position.set(sx * 8.6, 0, z); b.rotation.y = -sx * Math.PI / 2; L.scene.add(b);
    b.add(L.mesh(new L.THREE.BoxGeometry(5, h, 4), mat(L, '#ffffff', { map: brick(L, PAL[k % PAL.length], [3, h / 1.6]) }), { pos: [0, h / 2, 0] }));
    // Schaufenster (leuchtend) + Markise
    b.add(L.mesh(new L.THREE.PlaneGeometry(3.4, 1.7), emissive(L, ['#ffcf8a', '#ffd9a8', '#ffc0a0'][k % 3], 1.1), { pos: [-0.3, 1.3, 2.02], shadow: false }));
    for (let q = 0; q < 6; q++) { const jw = wordJar(L, null, NEON[(k + q) % NEON.length], 0.55); jw.position.set(-1.7 + q * 0.55, 0.62, 2.25); b.add(jw); }
    b.add(L.mesh(new L.THREE.BoxGeometry(3.6, 0.08, 0.5), mat(L, '#3b2618'), { pos: [-0.3, 0.6, 2.25] }));
    const aw = L.makeAwning(3.8, [['#b8323a', '#e9dcc8'], ['#2f5d8a', '#e9dcc8'], ['#3f7a4f', '#e9dcc8']][k % 3], [-0.3, 2.75, 2.0]); aw.material.userData.outlineParameters = { visible: false }; b.add(aw);
    const sg = L.neonWord(signs[k % signs.length], { color: ['#ff6fb5', '#8fd8ff', '#ffd27a', '#b8a2ff'][k % 4], h: 0.5, strength: 1.7 }); sg.position.set(-0.3, 3.55, 2.15); b.add(sg);
    // Fenster oben (teils warm erleuchtet)
    for (let f = 0; f < 3; f++) for (let c = 0; c < 2; c++) { const lit = ((i + f + c + k) % 3) === 0; const wy = 4.6 + f * 1.6; if (wy > h - 0.6) continue;
      b.add(L.mesh(new L.THREE.PlaneGeometry(0.9, 1.1), lit ? emissive(L, '#ffc27a', 1.0) : mat(L, '#1a2246', { roughness: 0.2 }), { pos: [-1.2 + c * 2.0, wy, 2.02], shadow: false }));
      b.add(L.mesh(new L.THREE.BoxGeometry(1.1, 0.08, 0.16), mat(L, '#cfc6b8'), { pos: [-1.2 + c * 2.0, wy - 0.6, 2.05] })); }
    if (i % 2 === 0) { const fe = L.fireEscape(0, 3.0, 0, 2, 2.0); L.scene.remove(fe); fe.position.set(0.6, 3.0, 2.0); b.add(fe); }
  }
  // Laternen + Lichtreflexe auf der nassen Strasse
  for (const [x, z] of [[-3.6, 0.5], [3.6, -6], [-3.6, -12], [3.6, -18]]) { L.lamp(x, z, true); L.wetGlint(x * 0.6, z + 1.6, '#ffc977', 3.2, 0.7); }
  for (let i = 0; i < 6; i++) L.wetGlint(((i % 2) ? 1.5 : -1.5), 1 - i * 5.2, ['#ff6fb5', '#8fd8ff', '#ffd27a'][i % 3], 2.4, 0.5);
  L.bunting(-6, 6, 5.6, -8, ['#ff6fb5', '#ffd27a', '#8fd8ff', '#b8a2ff']);
  const rn = rainOn ? L.rain({ cz: -2, x: 7, z: 12, y: 10, color: '#a9c4ff' }) : () => {};
  return { rn };
}

// ------------------------------------------------------------ weitere Figuren
const CUSTOMER = { style: '2d', build: 'adult', body: 'egg', coat: '#8a5c3e', vest: '#d9c9a8', hairStyle: 'bald', hair: '#7a6a5a', mustache: true, mustacheColor: '#5a4a3a', skin: '#f2dcc4', expr: 'ahh', scale: 1.0 };
const BAKER = { style: '2d', build: 'adult', body: 'egg', coat: '#c96f5a', apron: '#f4efe4', hairStyle: 'bun', hair: '#6b3f22', skin: '#f6e0c8', blush: true, expr: 'stern', scale: 1.0 };
const GRUFF = { style: '2d', build: 'adult', body: 'egg', coat: '#4f6a8a', tie: '#8a2f2a', hairStyle: 'slick', hair: '#3a2a20', skin: '#f2dcc4', expr: 'stern', scale: 1.0 };
const LANDLORD = { style: '2d', build: 'adult', body: 'egg', coat: '#e9e4da', hairStyle: 'bald', hair: '#5a4a3a', stubble: true, skin: '#f0d2b8', expr: 'sneer', scale: 1.12 };
const OLDMAN = { style: '2d', build: 'adult', body: 'egg', coat: '#7a5a3a', knit: true, hairStyle: 'bald', hair: '#d8d4cc', glasses: '#3a3030', mustache: true, mustacheColor: '#e8e4dc', wrinkles: true, skin: '#f2dcc8', expr: 'smile', scale: 0.98 };
const OLDWOMAN = { style: '2d', build: 'adult', body: 'egg', coat: '#9a7ab8', scarf: '#e8d6a8', hairStyle: 'bun', hair: '#d8d4cc', glasses: '#3a3030', wrinkles: true, blush: true, skin: '#f4e0cc', expr: 'smile', scale: 0.95 };
const PORTER = { style: '2d', build: 'adult', body: 'egg', coat: '#7a2f3a', vest: '#d9b85a', hairStyle: 'slick', hair: '#2a2020', skin: '#f2dcc4', expr: 'smile', scale: 1.0 };
const PEOPLE = [
  { style: '2d', build: 'adult', body: 'egg', coat: '#5a7a6a', hairStyle: 'messy', hair: '#6b3f22', skin: '#f2dcc4', expr: 'blank' },
  { style: '2d', build: 'adult', body: 'egg', coat: '#a85a4a', hairStyle: 'bun', hair: '#2e2420', skin: '#f6e0c8', blush: true, expr: 'blank' },
  { style: '2d', build: 'adult', body: 'egg', coat: '#4f5d7a', tie: '#c9a24a', hairStyle: 'slick', hair: '#c98b3d', skin: '#f2dcc4', expr: 'blank' },
  { style: '2d', build: 'adult', body: 'egg', coat: '#7a6a9a', hairStyle: 'tufts', hair: '#3a3030', skin: '#e8c8a8', expr: 'blank' },
];

// ------------------------------------------------------------ Szenen-Grundlagen
function nightSet(L, { bg = '#0b0d1c', fogC = '#141838', fogD = 0.03, light = ['#ffd7a8', '#3a4580', -0.4], bloomS = 0.6, amb = 1, moon = [3, 8, 9], shadowSize = 8 } = {}) {
  L.post.on = true; L.post.halftone = 0.1;
  L.newScene({ bg, soft: true }); nightLights(L, { amb, moon, shadowSize });
  L.fog(fogC, fogD); L.bloom(bloomS, 0.55, 0.9);
  L.grade({ tint: [0.95, 0.97, 1.08], vignette: 0.62, contrast: 1.1, grain: 0.045, sat: 1.1 });
  L.spriteTint('#ffffff', '#ffc98a'); L.spriteLight(...light);
}
function daySet(L, { sky = { top: '#6fb6ec', bottom: '#fff0d8' }, light = ['#f2e8d8', '#9aa2c8', 0.35], sun = [-6, 12, 8], bloomS = 0.45, shadowSize = 10 } = {}) {
  L.post.on = true; L.post.halftone = 0.05;
  L.newScene({ soft: true }); L.sky(sky);
  const T = L.THREE; L.scene.add(new T.HemisphereLight('#dfeeff', '#a89070', 1.05)); L.scene.add(new T.AmbientLight('#fff2e0', 0.25));
  const d = new T.DirectionalLight('#fff0d8', 1.8); d.position.set(...sun); d.castShadow = true; d.shadow.mapSize.set(1024, 1024);
  Object.assign(d.shadow.camera, { left: -shadowSize, right: shadowSize, top: shadowSize, bottom: -shadowSize, near: 0.5, far: 60 }); d.shadow.bias = -0.0008; d.shadow.radius = 4; L.scene.add(d);
  L.bloom(bloomS * 0.8, 0.6, 1.05); L.grade({ vignette: 0.45, contrast: 1.06, sat: 1.12, grain: 0.035, tint: [1.02, 1.0, 0.97] });
  L.spriteTint('#ffffff', '#fff1c8'); L.spriteLight(...light);
}
const V = (L, a) => new L.THREE.Vector3(...a);
function noShadow(ch) { if (ch.userData.shadow) ch.userData.shadow.visible = false; return ch; }

// ------------------------------------------------------------ 2D-Gegenstaende zum Halten (auf die Figur gezeichnet)
const INK = '#1a1414';
function drawTongs(g, x, y, tx, ty) {
  const dx = tx - x, dy = ty - y, l = Math.hypot(dx, dy) || 1, nx = -dy / l, ny = dx / l;
  for (const [w, c] of [[15, INK], [8, '#dfe5ee']]) { g.strokeStyle = c; g.lineWidth = w; g.lineCap = 'round';
    for (const s of [-1, 1]) { g.beginPath(); g.moveTo(x + nx * s * 7, y + ny * s * 7); g.lineTo(x + dx * 0.55 + nx * s * 13, y + dy * 0.55 + ny * s * 13); g.lineTo(tx + nx * s * 4, ty + ny * s * 4); g.stroke(); } }
}
/** Zange, deren Spitze per aimTongs() auf einen Weltpunkt zielt */
function tongsHold() { const T = { dx: -150, dy: -60, tip: null }; T.fn = (g, [x, y]) => { const tx = x + T.dx, ty = y + T.dy; T.tip = [tx, ty]; drawTongs(g, x, y, tx, ty); }; return T; }
/** Weltpunkt (entlang des Kamerastrahls) auf die Ebene einer 2D-Figur projizieren → Canvas-Pixel */
function canvasPoint(L, ch, world) {
  const T = L.THREE; ch.updateMatrixWorld(true); const pl = ch.userData.plane;
  const n = new T.Vector3(0, 0, 1).applyQuaternion(pl.getWorldQuaternion(new T.Quaternion())), p0 = pl.getWorldPosition(new T.Vector3());
  const cam = L.camera.position, dir = world.clone().sub(cam), k = n.dot(p0.clone().sub(cam)) / n.dot(dir);
  const hit = cam.clone().add(dir.multiplyScalar(k)), loc = pl.worldToLocal(hit);
  return [loc.x * L.SPRITE.PX + L.SPRITE.W / 2, L.SPRITE.H / 2 - loc.y * L.SPRITE.PX];
}
function faceBillboard(L, ch) { const p = ch.getWorldPosition(new L.THREE.Vector3()); ch.rotation.y = Math.atan2(L.camera.position.x - p.x, L.camera.position.z - p.z); }
/** Haende-Zange: Ziel setzen, Figur posieren, Spitze in Weltkoordinaten zurueckgeben */
function aimTongs(L, ch, T, target, pose) {
  faceBillboard(L, ch); L.spritePose(ch, { ...pose, hold: T.fn });
  const hp = ch.userData.state.hands[1]; if (hp) { const tp = canvasPoint(L, ch, target); T.dx = tp[0] - hp[0]; T.dy = tp[1] - hp[1]; }
  L.spritePose(ch, { ...pose, hold: T.fn });
  return T.tip ? ch.userData.toWorld(T.tip[0], T.tip[1]) : null;
}
const hippo = (bounce = 0) => (g, [x, y]) => { g.save(); g.translate(x - 10, y - 46 - Math.abs(Math.sin(bounce)) * 30); g.rotate(Math.sin(bounce) * 0.15);
  g.lineWidth = 7; g.strokeStyle = INK; g.fillStyle = '#b9a2e8';
  for (const lx of [-40, -14, 14, 40]) { g.beginPath(); g.roundRect(lx - 11, 18, 22, 34, 8); g.fill(); g.stroke(); }
  g.beginPath(); g.ellipse(0, 4, 62, 40, 0, 0, 7); g.fill(); g.stroke();
  g.beginPath(); g.ellipse(-58, -18, 36, 30, -0.2, 0, 7); g.fill(); g.stroke();
  g.beginPath(); g.ellipse(-82, -10, 22, 18, 0, 0, 7); g.fill(); g.stroke();
  for (const ex of [-66, -44]) { g.fillStyle = '#b9a2e8'; g.beginPath(); g.ellipse(ex, -46, 9, 12, 0, 0, 7); g.fill(); g.stroke(); }
  g.fillStyle = INK; g.beginPath(); g.arc(-62, -24, 5, 0, 7); g.arc(-46, -24, 5, 0, 7); g.fill(); g.beginPath(); g.arc(-88, -12, 3, 0, 7); g.arc(-78, -12, 3, 0, 7); g.fill();
  g.fillStyle = 'rgba(255,255,255,0.35)'; g.beginPath(); g.ellipse(10, -14, 30, 12, -0.2, 0, 7); g.fill(); g.restore(); };
const cash = () => (g, [x, y]) => { g.save(); g.translate(x, y - 20); g.rotate(-0.2); g.lineWidth = 6; g.strokeStyle = INK;
  for (let k = 2; k >= 0; k--) { g.fillStyle = ['#5a9a5a', '#6aaa66', '#7aba74'][k]; g.beginPath(); g.roundRect(-58 + k * 4, -30 - k * 8, 116, 58, 6); g.fill(); g.stroke(); }
  g.fillStyle = '#e9d9a8'; g.fillRect(-10, -46, 20, 58); g.strokeRect(-10, -46, 20, 58); g.restore(); };
const smallJar = (text, color = '#f3efe0') => (g, [x, y]) => { g.save(); g.translate(x, y - 60);
  g.shadowColor = color; g.shadowBlur = 40; g.fillStyle = 'rgba(190,225,255,0.55)'; g.beginPath(); g.roundRect(-48, -50, 96, 110, 16); g.fill();
  g.font = '700 26px Fredoka'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillStyle = '#1a3a1a'; g.shadowBlur = 0; g.fillText(text, 0, 6);
  g.strokeStyle = INK; g.lineWidth = 7; g.beginPath(); g.roundRect(-50, -54, 100, 116, 18); g.stroke();
  g.fillStyle = '#9a7448'; g.beginPath(); g.roundRect(-36, -80, 72, 28, 6); g.fill(); g.stroke(); g.restore(); };

// ------------------------------------------------------------ 3D-Kleinkram
/** Sprechblase (leer oder mit Text) als Sprite */
function bubble(L, text = '', { h = 0.55, color = '#d6d6d2', ink = '#1a1414', size = 120 } = {}) {
  const tex = L.canvasTex(360, 300, (c) => { c.lineWidth = 12; c.strokeStyle = ink; c.fillStyle = color;
    c.beginPath(); c.ellipse(180, 125, 160, 105, 0, 0, 7); c.fill(); c.stroke(); c.beginPath(); c.moveTo(120, 212); c.lineTo(95, 290); c.lineTo(175, 224); c.closePath(); c.fill(); c.stroke();
    c.fillStyle = color; c.beginPath(); c.ellipse(180, 125, 150, 96, 0, 0, 7); c.fill();
    if (text) L.fitText(c, text, 180, 128, 260, size, '700 $px Fredoka', ink); });
  const sp = new L.THREE.Sprite(new L.THREE.SpriteMaterial({ map: tex, transparent: true, depthWrite: false, depthTest: false, fog: false })); sp.scale.set(h * 1.2, h, 1); sp.renderOrder = 9; L.scene.add(sp); return sp;
}
/** Musiknote als leuchtendes Sprite */
function noteSprite(L, color = '#ffe9b0', h = 0.3) {
  const tex = L.canvasTex(160, 200, (c) => { c.shadowColor = color; c.shadowBlur = 24; c.fillStyle = '#fffaf0'; c.strokeStyle = color; c.lineWidth = 8;
    c.beginPath(); c.ellipse(55, 150, 34, 24, -0.4, 0, 7); c.fill(); c.fillRect(80, 30, 12, 120); c.beginPath(); c.moveTo(86, 30); c.quadraticCurveTo(140, 50, 128, 100); c.stroke(); });
  const sp = new L.THREE.Sprite(new L.THREE.SpriteMaterial({ map: tex, color: new L.THREE.Color(1.4, 1.4, 1.4), transparent: true, depthWrite: false, fog: false })); sp.scale.set(h * 0.8, h, 1); sp.renderOrder = 7; L.scene.add(sp); return sp;
}
function cashBundle(L) { const g = new L.THREE.Group(); for (let k = 0; k < 3; k++) g.add(L.mesh(new L.THREE.BoxGeometry(0.34, 0.035, 0.17), mat(L, ['#5a9a5a', '#6aaa66', '#7aba74'][k]), { pos: [0, 0.02 + k * 0.036, 0] })); g.add(L.mesh(new L.THREE.BoxGeometry(0.06, 0.115, 0.175), mat(L, '#e9d9a8'), { pos: [0, 0.058, 0] })); L.scene.add(g); return g; }
function barberChair(L, x, z) {
  const g = new L.THREE.Group(); g.position.set(x, 0, z); L.scene.add(g); const red = mat(L, '#8a2f3a', { roughness: 0.5 }), chrome = mat(L, '#c8ccd4', { metalness: 0.7, roughness: 0.3 });
  g.add(L.mesh(new L.THREE.CylinderGeometry(0.32, 0.38, 0.08, 20), chrome, { pos: [0, 0.04, 0] })); g.add(L.mesh(new L.THREE.CylinderGeometry(0.07, 0.07, 0.36, 10), chrome, { pos: [0, 0.24, 0] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(0.8, 0.12, 0.62), red, { pos: [0, 0.44, 0.02] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(0.8, 1.05, 0.12), red, { pos: [0, 0.98, -0.3] }));
  for (const sx of [-0.45, 0.45]) g.add(L.mesh(new L.THREE.BoxGeometry(0.08, 0.06, 0.6), chrome, { pos: [sx, 0.72, 0.02] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(0.56, 0.06, 0.24), chrome, { pos: [0, 0.12, 0.42] }));
  return g;
}
function towerTex(L, base, lit = 0.35, seed = 1, cols = 6) {
  const r = L.rand(seed); const wins = [];
  const map = L.canvasTex(256, 512, (c) => { c.fillStyle = base; c.fillRect(0, 0, 256, 512); for (let y = 12; y < 500; y += 26) for (let x = 10; x < 246; x += 240 / cols) { const on = r() < lit; c.fillStyle = on ? '#ffd27a' : L.shade(base, -0.3); c.fillRect(x, y, 240 / cols - 10, 16); if (on) wins.push([x, y]); } L.paintNoise(c, 256, 512, seed, 0.6); });
  const emis = L.canvasTex(256, 512, (c) => { c.fillStyle = '#000'; c.fillRect(0, 0, 256, 512); c.fillStyle = '#ffb35a'; for (const [x, y] of wins) c.fillRect(x, y, 240 / cols - 10, 16); });
  return { map, emis };
}
const towerCache = new Map();
function towerBox(L, w, h, d, base, lit, seed, pos, glow = 1.4) {
  const key = base + lit + (seed % 3) + L.scene.uuid; if (!towerCache.has(key)) towerCache.set(key, towerTex(L, base, lit, seed % 3 + 1)); const T0 = towerCache.get(key);
  const T = { map: T0.map.clone(), emis: T0.emis.clone() }; for (const tx of [T.map, T.emis]) { tx.wrapS = tx.wrapT = L.THREE.RepeatWrapping; tx.repeat.set(Math.max(1, Math.round(w / 3)), Math.max(1, Math.round(h / 8))); tx.needsUpdate = true; }
  const m = new L.THREE.MeshStandardMaterial({ map: T.map, emissiveMap: T.emis, emissive: new L.THREE.Color('#ffb35a'), emissiveIntensity: glow, roughness: 0.7 }); m.userData.outlineParameters = { visible: false };
  const b = L.mesh(new L.THREE.BoxGeometry(w, h, d), m, { pos: [pos[0], h / 2 + (pos[1] || 0), pos[2]] }); L.scene.add(b); return b;
}

// ------------------------------------------------------------ Kulissen
/** Bushaltestelle am rechten Gehweg der Suedufer-Strasse (Wartehaus x 5.2, z -1.0; Automat x 4.3, z 1.25) */
function busStop(L) {
  const glass = mat(L, '#a9c8ff', { transparent: true, opacity: 0.18, roughness: 0.1, depthWrite: false, side: L.THREE.DoubleSide }), frame = mat(L, '#2a3040', { metalness: 0.5, roughness: 0.4 });
  const g = new L.THREE.Group(); g.position.set(5.2, 0.16, -1.0); L.scene.add(g);
  g.add(L.mesh(new L.THREE.PlaneGeometry(2.6, 2.2), glass, { pos: [0.85, 1.15, 0], rot: [0, -Math.PI / 2, 0], shadow: false }));
  for (const sz of [-1.3, 1.3]) { g.add(L.mesh(new L.THREE.PlaneGeometry(1.0, 2.2), glass, { pos: [0.35, 1.15, sz], shadow: false })); g.add(L.mesh(new L.THREE.BoxGeometry(0.06, 2.4, 0.06), frame, { pos: [-0.15, 1.2, sz] })); g.add(L.mesh(new L.THREE.BoxGeometry(0.06, 2.4, 0.06), frame, { pos: [0.85, 1.2, sz] })); }
  g.add(L.mesh(new L.THREE.BoxGeometry(1.3, 0.08, 2.8), frame, { pos: [0.35, 2.42, 0] }));
  g.add(L.mesh(new L.THREE.BoxGeometry(0.3, 0.06, 2.0), mat(L, '#6a4a35'), { pos: [0.65, 0.46, 0] }));
  const cal = L.canvasTex(300, 420, (c) => { c.fillStyle = '#efe6d2'; c.fillRect(0, 0, 300, 420); c.fillStyle = '#c8312f'; c.fillRect(0, 0, 300, 70); L.fitText(c, 'WHAT DAY IS IT?', 150, 36, 270, 40, '700 $px Fredoka', '#fff');
    const d = ['MON', 'TUE?', 'WED', '???', 'FRI', 'SAT?', 'SUN']; d.forEach((t, i) => { L.fitText(c, t, 150, 110 + i * 42, 250, 32, '700 $px Caveat', '#2a2a2a'); });
    c.strokeStyle = '#c8312f'; c.lineWidth = 6; c.beginPath(); c.moveTo(70, 150); c.lineTo(230, 130); c.stroke(); L.paintNoise(c, 300, 420, 4, 1); });
  g.add(L.mesh(new L.THREE.PlaneGeometry(0.75, 1.05), mat(L, '#ffffff', { map: cal }), { pos: [0.82, 1.5, -0.6], rot: [0, -Math.PI / 2, 0], shadow: false }));
  const sign = L.neonWord('BUS', { color: '#8fd8ff', h: 0.3 }); sign.position.set(-0.1, 2.75, 1.25); g.add(sign);
  // Fahrkartenautomat
  const m = new L.THREE.Group(); m.position.set(4.3, 0.16, 1.25); L.scene.add(m);
  m.add(L.mesh(new L.THREE.BoxGeometry(0.5, 1.6, 0.55), mat(L, '#c8a040', { metalness: 0.3, roughness: 0.5 }), { pos: [0, 0.8, 0] }));
  const scr = L.canvasTex(400, 300, (c) => { c.fillStyle = '#0d1a2a'; c.fillRect(0, 0, 400, 300); L.fitText(c, 'CITY BUS · 1 RIDE', 200, 50, 360, 36, '700 $px Fredoka', '#8fd8ff'); L.fitText(c, 'PRICE:', 200, 120, 360, 34, '700 $px Fredoka', '#e9e4da');
    c.strokeStyle = '#8fd8ff'; c.lineWidth = 4; c.strokeRect(16, 16, 368, 268); L.fitText(c, 'insert word', 200, 250, 360, 26, '700 $px Caveat', '#ffd27a'); });
  m.add(L.mesh(new L.THREE.PlaneGeometry(0.42, 0.32), emissive(L, '#ffffff', 1.0), { pos: [-0.28, 1.25, 0], rot: [0, -Math.PI / 2, 0], shadow: false }));
  m.children.at(-1).material = new L.THREE.MeshBasicMaterial({ map: scr }); m.children.at(-1).material.userData.outlineParameters = { visible: false };
  m.add(L.mesh(new L.THREE.BoxGeometry(0.04, 0.12, 0.25), mat(L, '#1a1414'), { pos: [-0.27, 0.85, 0] }));
  const price = L.neonWord('Tuesday', { color: '#ffd27a', h: 0.09, strength: 1.1, blur: 0.45 }); price.position.set(-0.31, 1.2, 0); m.add(price);
  return { machine: m };
}
/** Baeckerei innen (Abend): Theke mit Brotvitrine, Regale, Preisschild "please" */
function bakery(L) {
  nightSet(L, { bg: '#1a1420', fogC: '#2a2030', fogD: 0.02, light: ['#ffe2b8', '#6a5070', 0.3], amb: 0.7, bloomS: 0.5 });
  L.grade({ tint: [1.04, 0.99, 0.95], vignette: 0.55, contrast: 1.08, grain: 0.04, sat: 1.12 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: checker(L, '#d8c8a8', '#8a5a3a', [9, 13]), roughness: 0.6 }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 12, 6, mat(L, '#ffffff', { map: L.tiles([8, 4], '#e9dcc0') }), [0, 3, -0.55]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: plaster(L, '#c9a27a', [6, 2]) }), [sx * 5.2, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  const wood = mat(L, '#7a4a2a');
  for (let row = 0; row < 3; row++) { L.scene.add(L.mesh(new L.THREE.BoxGeometry(6, 0.08, 0.5), wood, { pos: [0, 1.4 + row * 0.75, -0.25] }));
    for (let i = 0; i < 8; i++) { const lf = L.loaf(0.55 + (i % 3) * 0.08, ['#d9964a', '#c98440', '#e0a860'][i % 3]); lf.position.set(-2.6 + i * 0.74, 1.44 + row * 0.75, -0.25); lf.rotation.y = (i % 2) * 0.4; L.scene.add(lf); } }
  const board = L.canvasTex(400, 260, (c) => { c.fillStyle = '#23302a'; c.fillRect(0, 0, 400, 260); c.strokeStyle = '#8a5a3b'; c.lineWidth = 16; c.strokeRect(0, 0, 400, 260);
    L.fitText(c, 'FRESH BREAD', 200, 70, 340, 52, '700 $px Caveat', '#efe6d2'); L.fitText(c, 'one loaf = "please"', 200, 160, 340, 40, '700 $px Caveat', '#ffd27a'); });
  L.scene.add(L.mesh(new L.THREE.PlaneGeometry(1.6, 1.04), mat(L, '#ffffff', { map: board }), { pos: [0, 4.0, -0.48], shadow: false }));
  // Theke mit Vitrine
  const ct = new L.THREE.Group(); ct.position.set(0, 0, 1.4); L.scene.add(ct);
  ct.add(L.mesh(new L.THREE.BoxGeometry(4.4, 0.9, 0.9), mat(L, '#e9dcc0'), { pos: [0, 0.45, 0] }));
  ct.add(L.mesh(new L.THREE.BoxGeometry(4.5, 0.06, 1.0), mat(L, '#8a5a36'), { pos: [0, 0.93, 0] }));
  ct.add(L.mesh(new L.THREE.BoxGeometry(4.3, 0.55, 0.02), mat(L, '#cfe6ff', { transparent: true, opacity: 0.2, depthWrite: false }), { pos: [0, 0.55, 0.46] }));
  for (let i = 0; i < 6; i++) { const lf = L.loaf(0.5, ['#d9964a', '#c98440'][i % 2]); lf.position.set(-1.8 + i * 0.72, 0.3, 0.1); ct.add(lf); }
  const tag = L.mesh(new L.THREE.BoxGeometry(0.5, 0.32, 0.03), mat(L, '#efe6d2'), { pos: [-0.2, 1.12, 0.3], rot: [-0.25, 0, 0] }); ct.add(tag);
  const pw = L.neonWord('please', { color: '#ff9fd0', h: 0.14, strength: 1.6 }); pw.position.set(-0.2, 1.14, 0.36); ct.add(pw);
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.5, 0.05, 0.3), mat(L, '#b08a4a'), { pos: [0.6, 0.98, 1.3] }));
  // Fenster mit Nacht dahinter
  L.windowFrame(-3.4, 2.2, -0.47, { night: true, w: 1.6, h: 1.8 });
  lampOver(L, -0.3, 3.4, 1.4, { power: 10, color: '#ffd09a', cone: 0.04 });
  L.pointLight('#ffb070', 3, [0, 1.6, 4], 7);
  const baker = L.place(L.makeChar(BAKER), 0.6, 0.6, 0);
  const cust = L.place(L.makeChar(GRUFF), -1.35, 2.55, 0);
  baker.userData.lookAt = [-1.35, 1.9, 2.55]; cust.userData.lookAt = [0.6, 1.9, 0.6];
  return { baker, cust };
}
/** Stadt von oben: Fluss teilt reiche (gold, Norden, -z) und arme (blau, Sueden, +z) Seite */
function riverCity(L) {
  L.post.on = true; L.post.halftone = 0.05; L.newScene({ soft: true }); L.sky({ top: '#1c2a6a', bottom: '#ff9a6a' });
  const T = L.THREE; L.scene.add(new T.HemisphereLight('#9fb0ff', '#3a2a48', 1.4)); L.scene.add(new T.AmbientLight('#5a6ab0', 0.6));
  const d = new T.DirectionalLight('#ffb080', 1.8); d.position.set(-20, 18, -30); L.scene.add(d);
  L.fog('#4a4a8a', 0.009); L.bloom(0.8, 0.7, 0.85); L.grade({ vignette: 0.55, contrast: 1.08, sat: 1.15, grain: 0.04 });
  plane(L, 400, 400, mat(L, '#2a3058'), [0, -0.05, 0], [-Math.PI / 2, 0, 0]);
  plane(L, 400, 18, mat(L, '#1a3a7a', { roughness: 0.15, metalness: 0.3, emissive: new L.THREE.Color('#3a6ad0'), emissiveIntensity: 0.55 }), [0, 0.02, 0], [-Math.PI / 2, 0, 0]);
  for (let i = 0; i < 40; i++) { const gl = L.wetGlint(-60 + i * 3, 0.5 + (i % 3) - 1, i % 2 ? '#ffd27a' : '#ff9fd0', 1.4, 0.6); gl.rotation.z = Math.PI / 2; }
  const r = L.rand(7);
  for (let i = 0; i < 70; i++) { const x = -70 + (i % 14) * 10 + r() * 3, z = -14 - Math.floor(i / 14) * 9 - r() * 3, h = 12 + r() * 26;
    towerBox(L, 4 + r() * 3, h, 4 + r() * 3, ['#e8c878', '#f0d898', '#d9b060'][i % 3], 0.6, i + 3, [x, 0, z], 2.0); }
  for (let i = 0; i < 120; i++) { const x = -70 + (i % 20) * 7 + r() * 2, z = 13 + Math.floor(i / 20) * 7 + r() * 2, h = 2 + r() * 4;
    towerBox(L, 3 + r() * 2, h, 3 + r() * 2, ['#2a3560', '#33355a', '#25305a'][i % 3], 0.12, i + 50, [x, 0, z], 0.6); }
  // Bruecke
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.6, 0.4, 18), mat(L, '#5a5a7a'), { pos: [6, 1.0, 0] }));
  for (const z of [-3, 3]) L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.8, 1.2, 0.8), mat(L, '#5a5a7a'), { pos: [6, 0.4, z] }));
  const nb = L.neonWord('NORTH', { color: '#ffd27a', h: 3.2, strength: 1.4 }); nb.position.set(-6, 22, -40); L.scene.add(nb);
}
/** Nordufer, Abenddaemmerung: Goldturm, Wort-Boutique, Lieferwagen voller Wortglaeser */
function northBank(L) {
  L.post.on = true; L.post.halftone = 0.05; L.newScene({ soft: true }); L.sky({ top: '#3a3a8a', bottom: '#ffb07a' });
  const T = L.THREE; L.scene.add(new T.HemisphereLight('#c8c8ff', '#6a4a48', 1.5)); L.scene.add(new T.AmbientLight('#7a6ab0', 0.5));
  const d = new T.DirectionalLight('#ffb880', 2.2); d.position.set(-8, 6, 6); d.castShadow = true; d.shadow.mapSize.set(1024, 1024); Object.assign(d.shadow.camera, { left: -10, right: 10, top: 10, bottom: -10, near: 0.5, far: 60 }); L.scene.add(d);
  L.fog('#6a5a8a', 0.012); L.bloom(0.7, 0.6, 0.88); L.grade({ vignette: 0.5, contrast: 1.06, sat: 1.15, grain: 0.04, tint: [1.04, 1.0, 0.96] });
  L.spriteTint('#ffffff', '#ffd0a0'); L.spriteLight('#ffe0b8', '#6a5a8a', -0.3);
  plane(L, 80, 60, mat(L, '#ffffff', { map: L.tiles([40, 30], '#b8a888') }), [0, 0, 0], [-Math.PI / 2, 0, 0]);
  towerBox(L, 8, 40, 6, '#e8c878', 0.5, 11, [0, 0, -6], 0.8);
  towerBox(L, 6, 28, 6, '#f0d898', 0.4, 12, [-9, 0, -9], 0.7); towerBox(L, 6, 34, 6, '#d9b060', 0.45, 13, [9, 0, -10], 0.7);
  // Boutique-Front
  L.scene.add(L.mesh(new L.THREE.PlaneGeometry(4.4, 2.2), emissive(L, '#ffd9a0', 0.75), { pos: [0, 1.4, -2.98], shadow: false }));
  for (let q = 0; q < 7; q++) { const jw = wordJar(L, ['love', 'forever', 'darling', 'wonder', 'magic', 'joy', 'bliss'][q], NEON[q % NEON.length], 0.6); jw.position.set(-1.8 + q * 0.6, 0.55, -2.8); L.scene.add(jw); }
  const bs = L.neonWord('WORD BOUTIQUE', { color: '#ffd27a', h: 0.45, font: 'Playfair Display', strength: 1.6 }); bs.position.set(0, 2.95, -2.85); L.scene.add(bs);
  const carpet = plane(L, 1.6, 5, mat(L, '#9a1f2a'), [0, 0.01, -0.3], [-Math.PI / 2, 0, 0]);
  // Lieferwagen (rechts) mit offener Ladeflaeche voller Glaeser
  const van = new L.THREE.Group(); van.position.set(3.2, 0, 1.0); van.rotation.y = -0.35; L.scene.add(van);
  van.add(L.mesh(new L.THREE.BoxGeometry(1.8, 1.9, 3.2), mat(L, '#f2efe6', { roughness: 0.5 }), { pos: [0, 1.25, 0] }));
  van.add(L.mesh(new L.THREE.BoxGeometry(1.8, 1.3, 1.1), mat(L, '#f2efe6', { roughness: 0.5 }), { pos: [0, 0.95, -2.1] }));
  van.add(L.mesh(new L.THREE.BoxGeometry(1.6, 0.6, 0.05), mat(L, '#1a2246', { roughness: 0.1 }), { pos: [0, 1.3, -2.66] }));
  for (const [x, z] of [[-0.9, -1.8], [0.9, -1.8], [-0.9, 1.0], [0.9, 1.0]]) van.add(L.mesh(new L.THREE.CylinderGeometry(0.34, 0.34, 0.24, 18), mat(L, '#1a1a1a'), { pos: [x, 0.34, z], rot: [0, 0, Math.PI / 2] }));
  van.add(L.mesh(new L.THREE.PlaneGeometry(1.6, 1.5), mat(L, '#3a2a20'), { pos: [0, 1.3, 1.61], shadow: false }));
  for (let q = 0; q < 8; q++) { const jw = wordJar(L, null, NEON[q % NEON.length], 0.5); jw.position.set(-0.6 + (q % 4) * 0.4, 0.4 + Math.floor(q / 4) * 0.42, 1.5); van.add(jw); }
  const vl = L.neonWord('WORDS · BULK', { color: '#c8312f', h: 0.32, core: '#ffffff', strength: 1.0, blur: 0.3 }); vl.position.set(-0.92, 1.6, 0); van.add(vl);
  const porter = L.place(L.makeChar(PORTER), 1.4, 1.9, 0); porter.userData.lookAt = [0, 1.5, -2.5];
  return { porter };
}
/** Penthouse-Terrasse am Tag: Fruehstueckstisch, Glasgelaender, Skyline */
function penthouse(L) {
  daySet(L, { sky: { top: '#5fa8e8', bottom: '#ffe8c8' }, light: ['#fff2dc', '#b8a8c8', 0.4] });
  plane(L, 30, 20, mat(L, '#ffffff', { map: L.tiles([12, 8], '#efe6d6') }), [0, 0, 2], [-Math.PI / 2, 0, 0]);
  const r = L.rand(3);
  for (let i = 0; i < 26; i++) { const x = -40 + i * 3.2 + r() * 1.5, z = -30 - r() * 20; const h = 8 + r() * 22; L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.6, h, 2.6), mat(L, ['#f0e0c8', '#e8d0b0', '#d8e4f0', '#f4d8c8'][i % 4]), { pos: [x, h / 2 - 6, z], shadow: false })); }
  const glass = mat(L, '#cfe6ff', { transparent: true, opacity: 0.18, roughness: 0.05, depthWrite: false });
  for (let i = 0; i < 6; i++) L.scene.add(L.mesh(new L.THREE.PlaneGeometry(1.95, 1.1), glass, { pos: [-5 + i * 2, 0.55, -2.4], shadow: false }));
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(12, 0.06, 0.08), mat(L, '#d4aa3a', { metalness: 0.7, roughness: 0.3 }), { pos: [0, 1.12, -2.4] }));
  for (const x of [-3.4, 3.4]) { L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.35, 0.28, 0.6, 16), mat(L, '#e9e2d0'), { pos: [x, 0.3, -1.6] })); for (let k = 0; k < 6; k++) L.scene.add(L.mesh(new L.THREE.ConeGeometry(0.12, 1.2, 6), mat(L, '#3f9a4a'), { pos: [x + Math.cos(k) * 0.25, 1.0, -1.6 + Math.sin(k) * 0.25], rot: [Math.cos(k) * 0.6, 0, Math.sin(k) * 0.6] })); }
  // Tisch
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.4, 0.06, 1.0), mat(L, '#ffffff'), { pos: [0, 0.82, 0.6] }));
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.42, 0.5, 1.02), mat(L, '#f6f2ea'), { pos: [0, 0.58, 0.6] }));
  for (const x of [-0.7, 0.2, 0.8]) L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.2, 0.2, 0.02, 20), mat(L, '#ffffff', { roughness: 0.3 }), { pos: [x, 0.86, 0.75] }));
  for (const x of [-0.7, 0.85]) L.scene.add(L.mesh(new L.THREE.TorusGeometry(0.08, 0.04, 8, 16, Math.PI), mat(L, '#d99a4a'), { pos: [x, 0.9, 0.75], rot: [-Math.PI / 2, 0, 0] }));
  L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.06, 0.05, 0.22, 12), mat(L, '#ffa63a', { transparent: true, opacity: 0.85 }), { pos: [0.3, 0.96, 0.85] }));
  L.mug(-0.25, 0.85, 0.85, '#ffffff');
  // Zaehltafel
  const board = new L.THREE.Group(); board.position.set(1.95, 0, 0.1); L.scene.add(board);
  board.add(L.mesh(new L.THREE.BoxGeometry(0.06, 1.8, 0.06), mat(L, '#d4aa3a', { metalness: 0.6, roughness: 0.3 }), { pos: [0, 0.9, 0] }));
  let cv; const tex = L.canvasTex(400, 260, (c) => { cv = c; });
  const draw = (n) => { const c = cv; c.fillStyle = '#1a1410'; c.fillRect(0, 0, 400, 260); c.strokeStyle = '#d4aa3a'; c.lineWidth = 10; c.strokeRect(6, 6, 388, 248);
    L.fitText(c, '"MAGNIFICENT"', 200, 60, 360, 40, '700 $px Fredoka', '#ffd27a'); L.fitText(c, 'said today:', 200, 112, 360, 30, '700 $px Caveat', '#e9e4da');
    L.fitText(c, String(n).padStart(3, '0'), 200, 190, 360, 90, '700 $px Fredoka', '#ffffff'); tex.needsUpdate = true; };
  draw(0);
  board.add(L.mesh(new L.THREE.PlaneGeometry(0.95, 0.62), new L.THREE.MeshBasicMaterial({ map: tex }), { pos: [0, 1.95, 0.04], shadow: false }));
  const rich = L.place(L.makeChar({ ...RICH }), 0, -0.05, 0);
  return { rich, draw };
}
/** Kueche am Suedufer: Familie isst schweigend */
function kitchen(L) {
  nightSet(L, { bg: '#0d1020', light: ['#ffd9a8', '#3a4a80', 0.2], amb: 0.8 });
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.planks([7, 11], '#6a4a35') }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 12, 6, mat(L, '#ffffff', { map: L.wallpaper('#3f5a6a', '#46636f', [8, 3]) }), [0, 3, -0.55]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: L.wallpaper('#3a5262', '#405a68', [12, 3]) }), [sx * 5.2, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  L.windowFrame(-2.6, 2.4, -0.47, { night: true, w: 1.4, h: 1.5 });
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.4, 0.9, 0.55), mat(L, '#d9c8a8'), { pos: [3.0, 0.45, -0.25] }));
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.4, 0.7, 0.4), mat(L, '#c9b898'), { pos: [3.0, 2.6, -0.3] }));
  // Uhr (Sekundenzeiger animiert)
  const clockG = new L.THREE.Group(); clockG.position.set(0.2, 3.4, -0.45); L.scene.add(clockG);
  clockG.add(L.mesh(new L.THREE.CylinderGeometry(0.3, 0.3, 0.05, 28), mat(L, '#efe6d2'), { rot: [Math.PI / 2, 0, 0] }));
  const hand = L.mesh(new L.THREE.BoxGeometry(0.02, 0.24, 0.01), mat(L, '#c8312f'), { pos: [0, 0.1, 0.04] }); const hp = new L.THREE.Group(); hp.position.z = 0.03; hp.add(hand); hand.position.set(0, 0.1, 0); clockG.add(hp);
  // Tisch mit Tellern
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(3.2, 0.06, 1.2), mat(L, '#e9e2d0'), { pos: [0, 0.8, 1.1] }));
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(3.22, 0.36, 1.22), mat(L, '#d8cdb8'), { pos: [0, 0.62, 1.1] }));
  for (let i = 0; i < 4; i++) { const x = -1.15 + i * 0.77; L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.2, 0.2, 0.02, 18), mat(L, '#ffffff', { roughness: 0.3 }), { pos: [x, 0.84, 0.85] })); L.scene.add(L.mesh(new L.THREE.SphereGeometry(0.1, 10, 8), mat(L, '#c98a4a'), { pos: [x, 0.87, 0.85], scale: [1, 0.4, 1] })); }
  L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.09, 0.08, 0.3, 12), mat(L, '#cfe6ff', { transparent: true, opacity: 0.35 }), { pos: [0.55, 0.98, 1.45] }));
  lampOver(L, 0, 3.0, 1.0, { power: 7, color: '#ffd09a', cone: 0.05 });
  const fam = [[PEOPLE[2], -1.15, 'adult'], [PEOPLE[1], -0.38, 'adult'], [{ ...GIRL, coat: '#5a8a6a', hairStyle: 'messy', hair: '#3a2a20', ribbon: null }, 0.39, 'kid'], [{ ...GIRL, coat: '#c96f5a' }, 1.16, 'kid']]
    .map(([c, x, b]) => noShadow(L.place(L.makeChar({ ...c, expr: 'blank', scale: b === 'kid' ? 0.85 : 0.95 }), x, 0.3, 0, b === 'kid' ? 0.38 : 0)));
  return { fam, hand: hp };
}
/** Park bei Nacht: Bank, Laterne, Baeume, Gluehwuermchen. Bank z 0, Sitzhoehe 0.45 */
function park(L) {
  nightSet(L, { bg: '#0b1024', fogC: '#16204a', fogD: 0.035, light: ['#ffd9a8', '#33407a', 0.5] });
  L.backdrop('night', { z: -60, y: 20, w: 160, h: 50 });
  plane(L, 80, 60, mat(L, '#24402e'), [0, 0, 0], [-Math.PI / 2, 0, 0]);
  plane(L, 2.2, 40, mat(L, '#ffffff', { map: L.cobble([2, 30], '#6a6a7a') }), [0, 0.01, 4], [-Math.PI / 2, 0, Math.PI / 2]);
  for (const [x, z, s] of [[-3.5, -3, 1.6], [3.2, -4, 1.8], [-6, -8, 2.0], [5.5, -9, 2.2], [0.5, -10, 2.4], [-2, -14, 2.6]]) L.tree(x, z, s, '#2f5a3a');
  for (let i = 0; i < 6; i++) L.scene.add(L.mesh(new L.THREE.SphereGeometry(0.5, 12, 10), mat(L, '#2f5a3a'), { pos: [-3 + i * 1.2, 0.3, -1.6], scale: [1, 0.7, 0.8] }));
  // Bank
  const wood = mat(L, '#7a4a2a'), iron = mat(L, '#1d1b22', { metalness: 0.5, roughness: 0.4 });
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.2, 0.08, 0.5), wood, { pos: [0, 0.44, 0.02] }));
  for (const y of [0.7, 0.95]) L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.2, 0.12, 0.05), wood, { pos: [0, y, -0.3] }));
  for (const x of [-1.05, 1.05]) { L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.06, 0.44, 0.5), iron, { pos: [x, 0.22, 0.02] })); L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.06, 0.7, 0.06), iron, { pos: [x, 0.75, -0.3] })); }
  L.lamp(2.7, -1.2, true);
  const flies = []; const r = L.rand(5);
  for (let i = 0; i < 14; i++) { const f = L.glow('#ffe680', 0.12, 1.4); const b = [(r() - 0.5) * 6, 0.6 + r() * 2, -1 - r() * 3]; f.position.set(...b); flies.push([f, b, r() * 6]); }
  const man = L.place(L.makeChar(OLDMAN), -0.45, 0.05, 0), wom = L.place(L.makeChar(OLDWOMAN), 0.45, 0.05, 0);
  man.userData.lookAt = [0.45, 1.3, 0.05]; wom.userData.lookAt = [-0.45, 1.3, 0.05];
  return { man, wom, flies };
}
/** Hausflur mit Wohnungstuer, Vermieter im Tuerrahmen */
function hallwayDoor(L) {
  nightSet(L, { bg: '#100c14', fogC: '#1a1420', fogD: 0.03, light: ['#ffe0a8', '#4a3a5a', 0.2], amb: 1.15 });
  plane(L, 8, 16, mat(L, '#ffffff', { map: L.planks([4, 8], '#5a3a28') }), [0, 0, 6.5], [-Math.PI / 2, 0, 0]);
  const wp = (rep) => mat(L, '#ffffff', { map: L.wallpaper('#6a5a3a', '#74643f', rep) });
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.6, 4, 0.2), wp([2, 3]), { pos: [-1.9, 2, -0.6] })); L.scene.add(L.mesh(new L.THREE.BoxGeometry(2.6, 4, 0.2), wp([2, 3]), { pos: [1.9, 2, -0.6] }));
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(1.2, 1.5, 0.2), wp([1, 1]), { pos: [0, 3.25, -0.6] }));
  for (const sx of [-1, 1]) plane(L, 16, 4, wp([12, 3]), [sx * 3.2, 2, 6.5], [0, -sx * Math.PI / 2, 0]);
  const trim = mat(L, '#3a2418'); for (const x of [-0.63, 0.63]) L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.1, 2.55, 0.26), trim, { pos: [x, 1.27, -0.55] })); L.scene.add(L.mesh(new L.THREE.BoxGeometry(1.36, 0.1, 0.26), trim, { pos: [0, 2.52, -0.55] }));
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(3, 3, 0.1), mat(L, '#2a1a14'), { pos: [0, 1.5, -2.6] }));
  const door = L.mesh(new L.THREE.BoxGeometry(1.15, 2.45, 0.08), mat(L, '#6a3a24'), { pos: [0.55, 1.23, -1.1], rot: [0, 1.3, 0] }); L.scene.add(door);
  L.pointLight('#ffb070', 3, [0, 2.0, -1.8], 4);                       // Licht aus der Wohnung
  const num = L.canvasTex(128, 64, (c) => { c.fillStyle = '#c9a24a'; c.fillRect(0, 0, 128, 64); L.fitText(c, '4B', 64, 34, 110, 44, '700 $px Fredoka', '#2a1a10'); });
  L.scene.add(L.mesh(new L.THREE.PlaneGeometry(0.3, 0.15), mat(L, '#ffffff', { map: num }), { pos: [0, 2.3, -0.44], shadow: false }));
  const bulb = L.pointLight('#ffd9a0', 9, [0.4, 3.4, 1.6], 8); L.scene.add(L.mesh(new L.THREE.SphereGeometry(0.08, 10, 8), emissive(L, '#ffe0a0', 1.6), { pos: [0.4, 3.5, 1.4], shadow: false }));
  const land = L.place(L.makeChar(LANDLORD), 0, -0.2, 0);
  const theo = L.place(L.makeChar({ ...THEO, expr: 'worried' }), 0.95, 1.05, 0); theo.userData.lookAt = [0, 1.9, -0.2]; land.userData.lookAt = [0.95, 1.6, 1.05];
  return { land, theo, bulb };
}
/** Krankenzimmer. Bett: Kopfteil z -0.45, Matratze Oberkante 0.6, Decke bis y 0.95. Tochter sitzt bei z 0.05. */
function hospitalRoom(L, { night = true, girlExpr = 'sad', theoAt = [1.3, 0.75], theoExpr = 'worried' } = {}) {
  if (night) nightSet(L, { bg: '#0b1020', light: ['#ffd9b0', '#3a4a80', -0.3], amb: 0.9 }); else daySet(L);
  plane(L, 14, 22, mat(L, '#ffffff', { map: L.tiles([9, 15], '#b8c4c8'), roughness: 0.4 }), [0, 0, 9.5], [-Math.PI / 2, 0, 0]);
  plane(L, 12, 6, mat(L, '#ffffff', { map: plaster(L, '#4a6a7a', [4, 2]) }), [0, 3, -0.55]);
  for (const sx of [-1, 1]) plane(L, 22, 6, mat(L, '#ffffff', { map: plaster(L, '#42606e', [6, 2]) }), [sx * 5.2, 3, 9.5], [0, -sx * Math.PI / 2, 0]);
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(12, 0.12, 0.06), mat(L, '#8aa0a8'), { pos: [0, 1.0, -0.5] }));
  L.windowFrame(2.6, 2.4, -0.47, { night, w: 1.8, h: 1.6 });
  // Bett
  const bed = new L.THREE.Group(); L.scene.add(bed); const metal = mat(L, '#c8ccd4', { metalness: 0.6, roughness: 0.35 });
  bed.add(L.mesh(new L.THREE.BoxGeometry(1.2, 0.3, 2.1), metal, { pos: [0, 0.4, 0.6] }));
  bed.add(L.mesh(new L.THREE.BoxGeometry(1.1, 0.12, 2.0), mat(L, '#f4f2ee'), { pos: [0, 0.6, 0.6] }));
  bed.add(L.mesh(new L.THREE.BoxGeometry(1.2, 1.1, 0.08), metal, { pos: [0, 0.75, -0.45] }));
  bed.add(L.mesh(new L.THREE.BoxGeometry(0.8, 0.18, 0.35), mat(L, '#ffffff'), { pos: [0, 0.74, -0.25] }));
  bed.add(L.mesh(new L.THREE.BoxGeometry(1.16, 0.3, 1.5), mat(L, '#8fb8d8'), { pos: [0, 0.8, 0.85] }));
  bed.add(L.mesh(new L.THREE.BoxGeometry(1.2, 0.5, 0.06), metal, { pos: [0, 0.65, 1.62] }));
  for (const [x, z] of [[-0.55, -0.4], [0.55, -0.4], [-0.55, 1.6], [0.55, 1.6]]) bed.add(L.mesh(new L.THREE.CylinderGeometry(0.03, 0.03, 0.3, 8), metal, { pos: [x, 0.15, z] }));
  // Nachttisch, Lampe, Monitor, Infusion
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.6, 0.7, 0.5), mat(L, '#d8d0c0'), { pos: [-1.15, 0.35, -0.1] }));
  L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.05, 0.08, 0.35, 10), mat(L, '#c9a24a'), { pos: [-1.3, 0.88, -0.2] }));
  L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.08, 0.16, 0.16, 16, 1, true), mat(L, '#efe2c0', { side: L.THREE.DoubleSide }), { pos: [-1.3, 1.1, -0.2] }));
  const lampL = L.pointLight('#ffc98a', 1.8, [-0.9, 1.45, 0.5], 5);
  const mon = L.canvasTex(256, 160, (c) => { c.fillStyle = '#061410'; c.fillRect(0, 0, 256, 160); c.strokeStyle = '#3fff9a'; c.lineWidth = 4; c.beginPath(); for (let x = 0; x < 256; x += 4) { const p = x % 64; c.lineTo(x, 90 - (p > 28 && p < 36 ? (p - 28) * 12 : p >= 36 && p < 40 ? -40 : 0)); } c.stroke(); L.fitText(c, '72', 220, 30, 60, 30, '700 $px Fredoka', '#3fff9a'); });
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.5, 0.34, 0.12), mat(L, '#3a3f48'), { pos: [-1.25, 1.75, -0.35] }));
  L.scene.add(L.mesh(new L.THREE.PlaneGeometry(0.42, 0.26), new L.THREE.MeshBasicMaterial({ map: mon }), { pos: [-1.25, 1.75, -0.28], shadow: false }));
  L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.02, 0.02, 2.0, 8), metal, { pos: [-0.95, 1.0, 0.9] })); L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.16, 0.24, 0.06), mat(L, '#d8eef8', { transparent: true, opacity: 0.7 }), { pos: [-0.95, 1.9, 0.9] }));
  const pic = L.canvasTex(300, 220, (c) => { c.fillStyle = '#fff6e8'; c.fillRect(0, 0, 300, 220); c.fillStyle = '#7ab0e0'; c.fillRect(20, 20, 260, 180); c.fillStyle = '#b9a2e8'; c.beginPath(); c.ellipse(150, 140, 70, 40, 0, 0, 7); c.fill(); c.fillStyle = '#5a8ad0'; c.fillRect(20, 170, 260, 30); });
  L.scene.add(L.mesh(new L.THREE.PlaneGeometry(0.7, 0.52), mat(L, '#ffffff', { map: pic }), { pos: [-0.2, 2.2, -0.46], shadow: false }));
  if (night) lampOver(L, 0.2, 3.6, 1.4, { power: 3, color: '#d8e8ff', cone: 0 });
  const girl = noShadow(L.place(L.makeChar({ ...GIRL, expr: girlExpr }), 0, 0.05, 0, 0.55));
  const theo = L.place(L.makeChar({ ...THEO, expr: theoExpr }), theoAt[0], theoAt[1], 0);
  theo.userData.lookAt = [0, 1.4, 0.05]; girl.userData.lookAt = [theoAt[0], 1.8, theoAt[1]];
  return { girl, theo, lampL };
}
/** Krankenhausflur: Nacht (OP-Tuer) oder Tag (Sonne durch Fenster). Flur entlang -z, Waende x ±1.8 */
function corridor(L, { night = true } = {}) {
  if (night) nightSet(L, { bg: '#0a0e18', fogC: '#121a2a', fogD: 0.05, light: ['#e8f0ff', '#3a4a70', 0], amb: 0.8 });
  else daySet(L, { sky: { top: '#bfe0ff', bottom: '#fff4e0' }, light: ['#f2e6d2', '#b0a090', 0.5], sun: [-8, 8, -2] });
  if (!night) { L.fog('#f4e6d0', 0.012); L.bloom(0.45, 0.7, 1.05); L.grade({ vignette: 0.45, contrast: 1.06, sat: 1.1, grain: 0.03, tint: [1.03, 1.0, 0.96] }); }
  plane(L, 3.6, 40, mat(L, '#ffffff', { map: L.tiles([3, 32], night ? '#9aa8a0' : '#e8e2d4'), roughness: 0.25, metalness: 0.05 }), [0, 0, -5], [-Math.PI / 2, 0, 0]);
  plane(L, 3.6, 40, mat(L, night ? '#8a9a94' : '#fbf8f2'), [0, 3.2, -5], [Math.PI / 2, 0, 0]);
  for (const sx of [-1, 1]) { plane(L, 40, 3.2, mat(L, '#ffffff', { map: plaster(L, night ? '#6a8a80' : '#dfe8e0', [13, 1]) }), [sx * 1.8, 1.6, -5], [0, -sx * Math.PI / 2, 0]);
    L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.06, 0.1, 30), mat(L, night ? '#4a6a60' : '#a8c0b8'), { pos: [sx * 1.76, 1.0, -10] })); }
  for (let i = 0; i < 6; i++) L.scene.add(L.mesh(new L.THREE.PlaneGeometry(1.0, 0.4), emissive(L, night ? '#d8e8ff' : '#ffffff', night ? 1.1 : 1.3), { pos: [0, 3.18, 3 - i * 4], rot: [Math.PI / 2, 0, 0], shadow: false }));
  if (night) { for (let i = 0; i < 4; i++) L.pointLight('#d8e8ff', 3, [0, 2.9, 2 - i * 4.5], 6); }
  else { for (let i = 0; i < 5; i++) { L.scene.add(L.mesh(new L.THREE.PlaneGeometry(1.6, 1.8), emissive(L, '#fff6e0', 1.15), { pos: [-1.78, 1.7, 1 - i * 3.6], rot: [0, Math.PI / 2, 0], shadow: false }));
      L.lightCone([-1.6, 2.6, 0.6 - i * 3.6], { r: 1.4, h: 2.6, color: '#fff0c8', opacity: 0.03 }); } L.pointLight('#fff0d0', 2, [0, 2.6, 2], 9); }
  // Tueren / Baenke
  for (let i = 0; i < 3; i++) L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.06, 2.2, 1.0), mat(L, night ? '#5a7a8a' : '#9ab8c8'), { pos: [1.77, 1.1, -1.5 - i * 4.2] }));
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.4, 0.45, 1.6), mat(L, night ? '#3a5a6a' : '#6a9ab0'), { pos: [1.55, 0.22, -4.5] }));
  // OP-Tuer am Ende
  const endZ = -13;
  plane(L, 3.6, 3.2, mat(L, night ? '#5a7a70' : '#dfe8e0'), [0, 1.6, endZ]);
  for (const sx of [-1, 1]) { L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.9, 2.2, 0.08), mat(L, night ? '#7a9aa0' : '#b8d0d8'), { pos: [sx * 0.47, 1.1, endZ + 0.05] }));
    L.scene.add(L.mesh(new L.THREE.CircleGeometry(0.16, 20), emissive(L, '#ffe0c0', 0.8), { pos: [sx * 0.47, 1.6, endZ + 0.1], shadow: false })); }
  const sg = L.neonWord('SURGERY', { color: '#ff4b4b', h: 0.32, strength: night ? 1.8 : 1.0 }); sg.position.set(0, 2.6, endZ + 0.2); L.scene.add(sg);
  if (night) L.pointLight('#ff4b4b', 2.5, [0, 2.5, endZ + 1], 5);
}
/** Kassenbuch-Nahaufnahme (weicher Stil) mit nach und nach erscheinenden SOLD-Stempeln */
function ledgerBook(L) {
  nightSet(L, { bg: '#140e0a', fogD: 0.0, light: ['#ffffff', '#ffffff', 0] });
  L.grade({ tint: [1.05, 1.0, 0.92], vignette: 0.6, contrast: 1.08, grain: 0.045 });
  plane(L, 20, 20, mat(L, '#ffffff', { map: L.planks([5, 5], '#5a3a26') }), [0, 0, 0], [-Math.PI / 2, 0, 0]);
  L.pointLight('#ffd9a0', 5, [0.5, 2.0, 0.8], 6);
  const rows = ['broccoli', 'the hippo song', 'goodnight', 'sweet dreams', "I'm proud of you", 'once upon a time', "you're my favorite", 'love you, kiddo'];
  let cv; const tex = L.canvasTex(720, 1000, (c) => { cv = c; });
  const draw = (n) => { const c = cv; c.fillStyle = '#f1e6cc'; c.fillRect(0, 0, 720, 1000); c.strokeStyle = 'rgba(80,110,170,0.3)'; c.lineWidth = 2; for (let y = 200; y < 1000; y += 92) { c.beginPath(); c.moveTo(40, y); c.lineTo(680, y); c.stroke(); }
    L.fitText(c, 'WORD ACCOUNT', 360, 70, 600, 64, '700 $px "Playfair Display"', '#2a2a2a'); L.fitText(c, 'THEO', 360, 135, 600, 44, '400 $px monospace', '#3a3a3a');
    rows.forEach((t, i) => { const y = 245 + i * 92; L.fitText(c, t, 60, y, 380, 46, '700 $px Caveat', '#2a2a3a', 'left');
      if (i < n) { c.save(); c.translate(560, y); c.rotate(-0.1 + (i % 3) * 0.06); c.strokeStyle = '#c8312f'; c.lineWidth = 6; c.strokeRect(-80, -28, 160, 56); L.fitText(c, 'SOLD', 0, 3, 150, 46, '700 $px Fredoka', '#c8312f'); c.restore(); } });
    L.paintNoise(c, 720, 1000, 3, 0.8); tex.needsUpdate = true; };
  draw(1);
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(1.44, 0.04, 2.0), mat(L, '#ffffff', { map: tex }), { pos: [0, 0.02, 0], rot: [0, 0.05, 0] }));
  L.scene.add(L.mesh(new L.THREE.CylinderGeometry(0.03, 0.03, 0.9, 10), mat(L, '#2a2a2a'), { pos: [0.95, 0.04, 0.3], rot: [Math.PI / 2, 0, 0.5] }));
  return { draw, n: rows.length };
}

// ------------------------------------------------------------ Hilfen fuer Animationen
/** schwebendes Wort: von a nach b ueber [t0, t0+d], blendet ein/aus */
function flyWord(L, sp, a, b, t, t0, d, { fade = true, arc = 0.3 } = {}) {
  const k = L.clamp((t - t0) / d); const e = L.ease(k);
  sp.position.set(L.lerp(a[0], b[0], e), L.lerp(a[1], b[1], e) + Math.sin(k * Math.PI) * arc, L.lerp(a[2], b[2], e));
  sp.material.opacity = fade ? Math.min(1, k * 6, (1 - k) * 6 + (k >= 1 ? 0 : 0)) : 1; sp.visible = t >= t0 && (k < 1 || !fade);
}
const MOUTH = 95;   // Mund unter Kopfmitte (Canvas-px)
/** Kamerafahrt mit Abstandsfaktor k (Hochformat braucht mehr Abstand); setzt FOC = Abstand Kamera→Blickziel fuer die Tiefenschaerfe */
let FOC = 5;
function cam(L, u, o, k = 1) {
  const lookTo = o.lookTo || o.look;
  const pull = (p, look) => look.map((l, i) => l + (p[i] - l) * k);
  L.camMove(u, { ...o, from: pull(o.from, o.look), to: pull(o.to || o.from, lookTo) });
  const kk = (o.e || L.ease)(u); const lk = o.look.map((l, i) => L.lerp(l, lookTo[i], kk));
  FOC = L.camera.position.distanceTo(V(L, lk)); return FOC;
}

// ------------------------------------------------------------ Shots
export const shots = {
  // 1 · He sold his last word for a stack of cash.
  hook_counter(L, dur) {
    const S = wordShop(L, { keeperAt: [1.35, 0.72], theoAt: [2.72, 1.42], keeperExpr: 'smirk', theoExpr: 'ahh' });
    const T = tongsHold(); const word = L.glow('#fff2c8', 0.55, 2.2); const core = L.glow('#ffffff', 0.22, 2.0);
    const money = cashBundle(L);
    return (t) => { const u = t / dur;
      cam(L, u, { from: [0.7, 1.95, 6.2], to: [1.1, 1.9, 5.3], look: [2.15, 1.75, 1.1], fov: 42 }, 1.6);
      L.spritePose(S.theo, { t });
      const mouth = S.theo.userData.headWorld(-20, MOUTH); mouth.z += 0.02;
      const pull = L.easeOut(L.clamp((u - 0.35) / 0.5));
      const target = mouth.clone().lerp(V(L, [2.0, 2.15, 1.1]), pull * 0.55);
      const tip = aimTongs(L, S.keeper, T, target, { t, arms: [[0.14, 0], [1.7, -0.3]] });
      if (tip) { word.position.copy(tip); core.position.copy(tip); }
      word.material.opacity = core.material.opacity = L.clamp(u * 4);
      if (u > 0.4 && S.theo.userData.parts.expr !== 'blank') { S.theo.userData.parts.expr = 'blank'; S.theo.userData.setExpr('blank'); }
      money.position.set(L.lerp(0.9, 1.75, L.ease((u - 0.2) / 0.6)), 1.06, 1.68);
      L.dof(FOC, 0.0018, 0.009); };
  },
  // 2 · You see, in this town, words are money.
  jar_money(L, dur) {
    const S = wordShop(L, { theo: false, keeperAt: [-0.6, 0.6] });
    const j = wordJar(L, 'hello', '#ffd27a', 0.5); j.position.set(-1.68, 1.42, 1.35); L.scene.add(j);
    const m = cashBundle(L); m.scale.setScalar(0.6); m.position.set(-1.02, 1.42, 1.35);
    return (t) => { const u = t / dur; L.spritePose(S.keeper, { t });
      cam(L, u, { from: [-0.6, 1.65, 3.2], to: [-0.95, 1.6, 2.75], look: [-1.35, 1.5, 1.35], fov: 40 }, 1.3); L.dof(FOC, 0.004, 0.012); };
  },
  // 3 · Little shops with silver tongs line every street.
  street_wide(L, dur) {
    const S = southStreet(L);
    const walkers = [[PEOPLE[0], 4.7, -13, -7.6], [PEOPLE[1], 5.3, -15, -9.8], [PEOPLE[3], -4.9, -10, -14]].map(([c, x, z0, z1]) => ({ ch: L.place(L.makeChar({ ...c, expr: 'blank' }), x, z0, 0, 0.16), x, z0, z1 }));
    return (t) => { const u = t / dur; S.rn(t);
      for (const w of walkers) { L.moveTo(w.ch, w.x, L.lerp(w.z0, w.z1, u)); L.spritePose(w.ch, { t: t + w.x, walk: 1 }); }
      cam(L, u, { from: [-1.6, 2.6, 6.5], to: [-0.6, 2.2, 3.6], look: [5.2, 2.6, -8], lookTo: [5.4, 2.4, -10], fov: 52 }, 1.0); L.dof(FOC, 0.0012, 0.007); };
  },
  // 4 · Open wide, and they'll pluck a word right off your tongue.
  pluck(L, dur) {
    const S = wordShop(L, { theo: false, keeperAt: [-2.12, 2.45], keeperExpr: 'smirk' });
    const cust = L.place(L.makeChar(CUSTOMER), -3.0, 2.42, 0, 0.06); cust.userData.lookAt = [-2.2, 1.9, 2.5];
    S.keeper.userData.lookAt = [-3.0, 1.4, 2.42];
    const T = tongsHold(); const word = L.neonWord('pickle', { color: '#9dffcf', h: 0.16, strength: 1.6 }); L.scene.add(word);
    return (t) => { const u = t / dur;
      cam(L, u, { from: [-2.2, 1.75, 5.6], to: [-2.45, 1.7, 4.7], look: [-2.6, 1.4, 2.4], fov: 40 }, 2.2);
      L.spritePose(cust, { t, sit: 1, arms: [[0.3, 0.2], [0.3, 0.2]] });
      const mouth = cust.userData.headWorld(-10, MOUTH); mouth.z += 0.02;
      const pull = L.ease(L.clamp((u - 0.3) / 0.55));
      const target = mouth.clone().add(V(L, [0.42 * pull, 0.18 * pull, 0.05]));
      const tip = aimTongs(L, S.keeper, T, target, { t, arms: [[0.14, 0], [1.75, -0.2]] });
      if (tip) word.position.copy(tip).add(V(L, [0.03, 0, 0.03]));
      word.scale.set(0.16 * word.userData.aspect * (0.3 + 0.7 * pull), 0.16 * (0.3 + 0.7 * pull), 1);
      L.dof(FOC, 0.0026, 0.01); };
  },
  // 5a · Once it's sold …
  jar_close(L, dur) {
    const S = wordShop(L, { theo: false, keeper: false, counterJar: false }); L.bloom(0.35, 0.5, 0.95);
    const j = wordJar(L, null, '#9dffcf', 1.0); j.position.set(-0.55, 1.06, 1.3); L.scene.add(j); const lid = j.children[3]; const ring = j.children[2];
    const word = L.neonWord('pickle', { color: '#9dffcf', h: 0.15, strength: 1.6 }); L.scene.add(word);
    return (t) => { const u = t / dur;
      flyWord(L, word, [-1.3, 1.95, 1.6], [-0.55, 1.32, 1.3], t, 0, dur * 0.55, { fade: false, arc: 0.12 });
      const c = L.ease((u - 0.55) / 0.35); lid.position.y = 0.56 + (1 - c) * 0.45; ring.position.y = 0.5 + (1 - c) * 0.45; lid.rotation.z = (1 - c) * 0.6;
      cam(L, u, { from: [-0.3, 1.75, 2.75], to: [-0.4, 1.7, 2.5], look: [-0.55, 1.4, 1.3], fov: 40 }, 1.6); L.dof(FOC, 0.005, 0.014); };
  },
  // 5b · … you can never say it again.
  customer_mute(L, dur) {
    const S = wordShop(L, { theo: false, keeperAt: [-1.9, 2.0] });
    const cust = L.place(L.makeChar({ ...CUSTOMER, expr: 'talk' }), -3.0, 2.42, 0, 0.06);
    const b = bubble(L, '. . .', { h: 0.45, size: 110 });
    return (t) => { const u = t / dur;
      const e = Math.floor(t * 7) % 2 ? 'talk' : 'gasp'; if (cust.userData.parts.expr !== e) { cust.userData.parts.expr = e; cust.userData.setExpr(e); }
      L.spritePose(cust, { t, sit: 1, sweat: u > 0.3, arms: [[0.5 + Math.sin(t * 9) * 0.15, -1.2], [0.5 - Math.sin(t * 9) * 0.15, -1.2]] });
      const hw = cust.userData.headWorld(120, -150); b.position.copy(hw).add(V(L, [0.1, 0.1, 0.05])); b.material.opacity = L.clamp(u * 5);
      cam(L, u, { from: [-2.8, 1.65, 4.3], to: [-2.9, 1.62, 3.9], look: [-3.0, 1.55, 2.42], fov: 40 }, 2.6); L.dof(FOC, 0.004, 0.012); };
  },
  // 6a · A bus ticket costs "Tuesday,"
  bus_machine(L, dur) {
    const S = southStreet(L); busStop(L); L.bloom(0.35, 0.5, 0.95);
    return (t) => { const u = t / dur; S.rn(t);
      cam(L, u, { from: [3.25, 1.5, 1.0], to: [3.55, 1.45, 1.15], look: [4.05, 1.38, 1.25], fov: 40 }, 1.3); L.dof(FOC, 0.006, 0.014); };
  },
  // 6b · so half the town has no idea what day it is.
  bus_confused(L, dur) {
    const S = southStreet(L); busStop(L);
    const ppl = [[PEOPLE[0], -1.75], [PEOPLE[1], -1.0], [PEOPLE[2], -0.25]].map(([c, z]) => { const ch = L.place(L.makeChar({ ...c, expr: 'blank', scale: 0.95 }), 5.35, z, 0, 0.16); ch.userData.lookAt = [6, 1.6, -1.6]; return ch; });
    const qs = ppl.map(() => bubble(L, '?', { h: 0.5, size: 190 }));
    return (t) => { const u = t / dur; S.rn(t);
      ppl.forEach((p, i) => { L.spritePose(p, { t: t + i, arms: i === 2 ? [[0.14, 0], [0.4, -2.3]] : null }); const k = L.clamp((u - 0.12 - i * 0.12) * 6);
        if (k > 0 && p.userData.parts.expr !== 'worried') { p.userData.parts.expr = 'worried'; p.userData.setExpr('worried'); }
        qs[i].position.copy(p.userData.headWorld(0, -300)); qs[i].material.opacity = k; qs[i].scale.set(0.6 * (0.6 + 0.4 * k), 0.5 * (0.6 + 0.4 * k), 1); });
      cam(L, u, { from: [1.6, 2.0, 1.6], to: [2.2, 1.95, 1.0], look: [5.4, 2.0, -1.0], fov: 46 }, 2.0); L.dof(FOC, 0.002, 0.009); };
  },
  // 7 · Bread costs "please," so nobody here is polite anymore.
  bakery(L, dur) {
    const S = bakery(L);
    const m = cashBundle(L); m.visible = false;
    return (t) => { const u = t / dur;
      const slap = u > 0.35; const ar = slap ? [[0.14, 0], [1.2 - L.clamp((u - 0.35) * 8) * 0.25, -0.6]] : [[0.14, 0], [1.6, -0.4]];
      L.spritePose(S.cust, { t, arms: ar, hold: slap ? null : cash() });
      if (slap) { m.visible = true; m.position.set(-0.85, 0.965, 1.62); }
      L.spritePose(S.baker, { t, arms: [[0.55, -2.4], [0.55, -2.4]] });
      if (u > 0.5 && S.baker.userData.parts.expr !== 'sneer') { S.baker.userData.parts.expr = 'sneer'; S.baker.userData.setExpr('stern'); }
      cam(L, u, { from: [-1.9, 1.95, 6.2], to: [-1.2, 1.9, 5.2], look: [0.0, 1.6, 1.4], fov: 46 }, 1.5); L.dof(FOC, 0.0018, 0.009); };
  },
  // 8 · A river splits the city in two.
  river_aerial(L, dur) {
    riverCity(L);
    return (t) => cam(L, t / dur, { from: [8, 78, 36], to: [6, 60, 28], look: [0, 0, -3], lookTo: [0, 0, -1], fov: 50 }, 1.0);
  },
  // 9 · On the north bank, the rich buy up everybody's words.
  north_bank(L, dur) {
    const S = northBank(L);
    return (t) => { const u = t / dur; L.spritePose(S.porter, { t, arms: [[0.3, -1.6], [0.3, -1.6]], hold: smallJar('love', '#ff9fd0') });
      cam(L, u, { from: [-1.6, 2.2, 12.0], to: [-1.0, 2.8, 10.4], look: [1.6, 1.8, 0.5], lookTo: [0.6, 8.0, -5], fov: 56 }, 1.0); L.dof(FOC, 0.0012, 0.007); };
  },
  // 10 · So one guy up there says "magnificent" four hundred times before breakfast.
  rich_breakfast(L, dur) {
    const S = penthouse(L);
    const words = Array.from({ length: 9 }, () => { const w = L.neonWord('magnificent!', { color: '#ffc83a', h: 0.26, strength: 1.6 }); L.scene.add(w); return w; });
    let last = -1;
    return (t) => { const u = t / dur;
      const talk = Math.floor(t * 6) % 2 ? 'talk' : 'beam'; if (S.rich.userData.parts.expr !== talk) { S.rich.userData.parts.expr = talk; S.rich.userData.setExpr(talk); }
      L.spritePose(S.rich, { t, sit: 1, arms: [[1.1 + Math.sin(t * 5) * 0.2, -0.6], [1.1 - Math.sin(t * 5) * 0.2, -0.6]] });
      const mouth = S.rich.userData.headWorld(0, MOUTH);
      words.forEach((w, i) => { const t0 = i * dur / 10; const a = [mouth.x, mouth.y, mouth.z + 0.1]; const b = [mouth.x + (i % 2 ? 1 : -1) * (0.8 + (i % 3) * 0.3), mouth.y + 0.9 + (i % 4) * 0.2, mouth.z + 0.3]; flyWord(L, w, a, b, t, t0, dur * 0.42, { arc: 0.1 }); });
      const n = Math.round(400 * L.easeIn(L.clamp(u * 1.02))); if (n !== last) { last = n; S.draw(n); }
      cam(L, u, { from: [0.9, 1.9, 4.6], to: [0.8, 1.85, 3.9], look: [0.8, 1.75, 0.0], fov: 46 }, 1.4); L.dof(FOC, 0.0018, 0.009); };
  },
  // 11 · On the south bank, families eat dinner in total silence.
  silent_dinner(L, dur) {
    const S = kitchen(L);
    const b = bubble(L, '', { h: 0.4 });
    return (t) => { const u = t / dur; S.hand.rotation.z = -Math.floor(t * 1.0) * Math.PI / 30;
      S.fam.forEach((f, i) => L.spritePose(f, { t: t + i * 1.7, sit: 1, arms: [[0.4, -1.4 + Math.sin(t * 2 + i) * 0.15], [0.4, -1.4 + Math.cos(t * 2 + i) * 0.15]], face: Math.sin(t * 0.9 + i * 2) * 0.4 }));
      b.position.copy(S.fam[3].userData.headWorld(130, -230)); b.material.opacity = L.clamp((u - 0.4) * 5);
      cam(L, u, { from: [0.5, 1.6, 4.6], to: [0.3, 1.55, 3.9], look: [0, 1.25, 0.4], fov: 46 }, 1.7); L.dof(FOC, 0.002, 0.01); };
  },
  // 12 · Old couples just point, because they sold "I love you" years ago.
  bench_couple(L, dur) {
    const S = park(L);
    return (t) => { const u = t / dur;
      const ph = u < 0.35 ? 0 : u < 0.7 ? 1 : 2;
      const armR = ph === 0 ? [0.14, 0] : ph === 1 ? [1.55, -0.1] : [0.6, -2.2];
      L.spritePose(S.man, { t, sit: 1, arms: [[0.3, 0.1], armR] });
      L.spritePose(S.wom, { t: t + 2, sit: 1, arms: [[0.3, 0.1], [0.3, 0.1]] });
      if (ph === 2 && S.wom.userData.parts.expr !== 'sad') { S.wom.userData.parts.expr = 'sad'; S.wom.userData.setExpr('sad'); }
      S.flies.forEach(([f, b, ph0]) => f.position.set(b[0] + Math.sin(t * 0.8 + ph0) * 0.3, b[1] + Math.sin(t * 1.3 + ph0) * 0.2, b[2]));
      cam(L, u, { from: [-1.3, 1.45, 4.4], to: [-0.6, 1.4, 3.8], look: [0, 1.0, 0.0], fov: 44 }, 1.7); L.dof(FOC, 0.002, 0.01); };
  },
  // 13 · And the more a word means to you, the more it pays.
  price_board(L, dur) {
    const S = wordShop(L, { theo: false, keeperAt: [3.9, 0.9] }); S.keeper.userData.lookAt = [4.9, 2.2, 1.6];
    const g = L.glow('#ffd27a', 0.6, 0.8); g.position.set(4.8, 2.03, 1.95); L.pointLight('#ffd9a0', 4, [4.0, 2.8, 2.2], 4);
    return (t) => { const u = t / dur; L.spritePose(S.keeper, { t, arms: [[0.14, 0], [2.1, -0.3]] }); g.material.opacity = 0.5 + 0.5 * Math.sin(t * 6);
      cam(L, u, { from: [2.0, 3.0, 4.6], to: [2.3, 2.4, 4.3], look: [4.4, 2.6, 1.3], lookTo: [4.4, 2.0, 1.3], fov: 46 }, 1.5); L.dof(FOC, 0.0022, 0.01); };
  },
  // 14 · Theo only sold cheap words, like "broccoli," to pay the rent.
  rent_door(L, dur) {
    const S = hallwayDoor(L);
    return (t) => { const u = t / dur;
      L.spritePose(S.theo, { t, arms: [[1.45, -0.15], [0.14, 0]], hold: smallJar('broccoli', '#c8f0b0'), holdHand: 0 });
      L.spritePose(S.land, { t, arms: [[0.6, -2.3], [0.6, -2.3]] });
      S.bulb.intensity = 6 * (0.85 + 0.15 * Math.sin(t * 23) * Math.sin(t * 7));
      cam(L, u, { from: [-0.6, 1.95, 4.7], to: [-0.2, 1.9, 3.9], look: [0.7, 1.6, 0.4], fov: 44 }, 1.5); L.dof(FOC, 0.0018, 0.009); };
  },
  // 15 · Then his little girl gets sick.
  hospital_wide(L, dur) {
    const S = hospitalRoom(L, { girlExpr: 'sad' });
    return (t) => { const u = t / dur; L.spritePose(S.girl, { t, arms: [[0.2, 0], [0.4, -1.4]], hold: hippo() }); L.spritePose(S.theo, { t });
      cam(L, u, { from: [0.9, 2.5, 5.6], to: [0.7, 2.3, 4.8], look: [0.2, 1.3, 0.3], fov: 46 }, 1.15); L.dof(FOC, 0.0016, 0.008); };
  },
  // 16 · From her hospital bed, she asks for one thing every night.
  girl_ask(L, dur) {
    const S = hospitalRoom(L, { girlExpr: 'worried' });
    return (t) => { const u = t / dur; L.spritePose(S.girl, { t, arms: [[0.3, -0.6], [0.9, -1.2]], hold: hippo(Math.sin(t * 2) * 0.3) }); L.spritePose(S.theo, { t });
      cam(L, u, { from: [0.25, 1.62, 2.65], to: [0.15, 1.6, 2.3], look: [0, 1.45, 0.05], fov: 40 }, 1.7); L.dof(FOC, 0.004, 0.012); };
  },
  // 17 · The silly song about a hippo who's scared of puddles.
  hippo_song(L, dur) {
    const S = hospitalRoom(L, { girlExpr: 'happy', theoExpr: 'sing' });
    const notes = Array.from({ length: 5 }, (_, i) => noteSprite(L, NEON[i % NEON.length], 0.22));
    return (t) => { const u = t / dur;
      L.spritePose(S.theo, { t, arms: [[1.6 + Math.sin(t * 6) * 0.25, -0.4], [1.6 - Math.sin(t * 6) * 0.25, -0.4]] });
      L.spritePose(S.girl, { t, laugh: 1, arms: [[0.2, 0], [0.9, -1.0]], hold: hippo(t * 7) });
      const m = S.theo.userData.headWorld(0, MOUTH);
      notes.forEach((n, i) => flyWord(L, n, [m.x, m.y, m.z + 0.1], [m.x - 0.5 - i * 0.25, m.y + 0.5 + (i % 2) * 0.3, m.z + 0.2], t, i * dur / 6, dur * 0.45, { arc: 0.15 }));
      cam(L, u, { from: [0.4, 1.9, 4.2], to: [0.55, 1.85, 3.6], look: [0.6, 1.5, 0.4], fov: 44 }, 1.6); L.dof(FOC, 0.002, 0.01); };
  },
  // 18 · But her medicine costs a fortune.
  medicine_bill(L, dur) {
    const S = hospitalRoom(L, { girlExpr: 'sleep', theoAt: [-1.95, 1.3] }); L.bloom(0.35, 0.5, 0.95);
    const bill = L.canvasTex(400, 560, (c) => { c.fillStyle = '#f6f2e8'; c.fillRect(0, 0, 400, 560); L.fitText(c, 'ST. MERCY HOSPITAL', 200, 50, 360, 30, '700 $px Fredoka', '#2a4a6a');
      ['medicine (1 week)', 'night nurse', 'pillow fee', 'hippo cleaning'].forEach((a, i) => { L.fitText(c, a, 30, 130 + i * 50, 260, 30, '700 $px Caveat', '#2a2a2a', 'left'); L.fitText(c, ['2,400', '900', '120', '80'][i], 370, 130 + i * 50, 120, 30, '700 $px monospace', '#2a2a2a', 'right'); });
      c.fillStyle = '#2a2a2a'; c.fillRect(30, 350, 340, 4); L.fitText(c, 'TOTAL', 30, 410, 160, 40, '700 $px Fredoka', '#c8312f', 'left'); L.fitText(c, '9,000 WORDS', 370, 410, 220, 44, '700 $px Fredoka', '#c8312f', 'right'); L.paintNoise(c, 400, 560, 2, 0.6); });
    L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.36, 0.005, 0.5), mat(L, '#ffffff', { map: bill }), { pos: [-1.05, 0.71, 0.0], rot: [0, 0.2, 0] }));
    S.theo.userData.lookAt = [-1.1, 0.7, 0];
    return (t) => { const u = t / dur; L.spritePose(S.theo, { t, sweat: true }); L.spritePose(S.girl, { t });
      cam(L, u, { from: [-0.75, 1.45, 0.75], to: [-0.9, 1.3, 0.55], look: [-1.05, 0.72, 0.0], fov: 40 }, 1.4); L.dof(FOC, 0.006, 0.014); };
  },
  // 19 · So Theo sells the hippo song. Every word of it.
  sell_song(L, dur) {
    const S = wordShop(L, { theoAt: [1.0, 2.7], keeperAt: [-0.6, 0.7], theoExpr: 'ahh', counterJar: false, ledger: false });
    const big = wordJar(L, null, '#b8a2ff', 1.5); big.position.set(0.1, 1.06, 1.35); L.scene.add(big);
    const lab = L.neonWord('HIPPO SONG', { color: '#b8a2ff', h: 0.12, strength: 1.4 }); lab.position.set(0.1, 1.15, 1.72); L.scene.add(lab);
    const ws = ['hippo', 'puddle', 'splash', 'la la', 'tiny', 'boots', 'brave', 'jump', 'giggle', 'oops'].map((w, i) => { const s = L.neonWord(w, { color: NEON[i % NEON.length], h: 0.2, strength: 1.6 }); s.material.depthTest = false; s.renderOrder = 9; L.scene.add(s); return s; });
    return (t) => { const u = t / dur; L.spritePose(S.theo, { t }); L.spritePose(S.keeper, { t, arms: [[0.14, 0], [0.8, -0.5]] });
      const m = S.theo.userData.headWorld(-20, MOUTH);
      ws.forEach((w, i) => flyWord(L, w, [m.x - 0.15, m.y - 0.05, m.z + 0.25], [0.1, 1.55, 1.35], t, i * dur / 13, dur * 0.4, { arc: 0.55 }));
      cam(L, u, { from: [-0.9, 2.0, 5.6], to: [-0.6, 1.95, 4.9], look: [0.55, 1.6, 1.9], fov: 46 }, 1.6); L.dof(FOC, 0.0018, 0.009); };
  },
  // 20 · "Goodnight" buys a week of pills.
  scale_goodnight(L, dur) {
    const S = wordShop(L, { theo: false, keeper: false });
    const sc = L.scene.children.find((c) => c.isGroup && Math.abs(c.position.x + 1.35) < 0.01 && Math.abs(c.position.y - 1.06) < 0.01);
    const beam = sc.children[2]; const panL = sc.children[3], panR = sc.children[5];
    const j = wordJar(L, 'goodnight', '#8fd8ff', 0.42); L.scene.add(j);
    const box = new L.THREE.Group(); box.add(L.mesh(new L.THREE.BoxGeometry(0.22, 0.12, 0.14), mat(L, '#efe6d2'))); const lb = L.canvasTex(220, 120, (c) => { c.fillStyle = '#efe6d2'; c.fillRect(0, 0, 220, 120); c.fillStyle = '#c8312f'; c.fillRect(0, 0, 220, 30); L.fitText(c, '7 DAYS', 110, 76, 200, 50, '700 $px Fredoka', '#2a2a2a'); });
    box.add(L.mesh(new L.THREE.PlaneGeometry(0.22, 0.12), mat(L, '#ffffff', { map: lb }), { pos: [0, 0, 0.071], shadow: false })); L.scene.add(box);
    return (t) => { const u = t / dur; const tilt = Math.sin(L.clamp(u * 1.3) * Math.PI * 2.5) * 0.18 * (1 - L.clamp(u * 1.3));
      beam.rotation.z = tilt; for (const [p, s] of [[panL, -1], [panR, 1]]) p.position.y = 0.34 + s * Math.sin(tilt) * 0.33;
      j.position.set(-1.35 - 0.33, 1.06 + panL.position.y + 0.02, 1.35); box.position.set(-1.35 + 0.33, 1.06 + panR.position.y + 0.08, 1.35);
      cam(L, u, { from: [-1.05, 1.68, 2.55], to: [-1.2, 1.62, 2.3], look: [-1.35, 1.45, 1.35], fov: 40 }, 1.75); L.dof(FOC, 0.005, 0.014); };
  },
  // 21 · Soon he's paying in whole sentences.
  ledger_stamps(L, dur) {
    const S = ledgerBook(L); let last = 1;
    return (t) => { const u = t / dur; const n = Math.min(S.n - 1, 1 + Math.floor(u * 1.15 * (S.n - 1))); if (n !== last) { last = n; S.draw(n); }
      cam(L, u, { from: [0.15, 2.4, 0.9], to: [0.1, 2.0, 0.6], look: [0.05, 0, -0.05], lookTo: [0.05, 0, 0.15], fov: 42, e: L.easeOut }, 1.0); L.dof(FOC, 0.003, 0.01); };
  },
  // 22 · Until all he can say is "okay," "sorry," and "umbrella."
  bus_rain(L, dur) {
    const S = southStreet(L); busStop(L);
    const theo = L.place(L.makeChar({ ...THEO, expr: 'sad' }), 5.3, -1.0, 0, 0.16);
    const ws = ['okay', 'sorry', 'umbrella'].map((w) => { const s = L.neonWord(w, { color: '#d8e4ff', h: 0.15, strength: 1.15, blur: 0.6 }); s.material.depthTest = false; s.renderOrder = 9; L.scene.add(s); return s; });
    return (t) => { const u = t / dur; S.rn(t); L.spritePose(theo, { t });
      const h = theo.userData.headWorld(0, -260);
      ws.forEach((w, i) => { const k = L.clamp((u - 0.15 - i * 0.18) * 5); w.position.set(h.x - 0.6, h.y - Math.abs(i - 1) * 0.12 + Math.sin(t * 2 + i) * 0.03, h.z + (i - 1) * 0.5); w.material.opacity = k; });
      cam(L, u, { from: [2.3, 2.3, 0.6], to: [2.9, 2.25, 0.1], look: [5.3, 2.3, -1.0], fov: 46 }, 2.1); L.dof(FOC, 0.0024, 0.01); };
  },
  // 23 · And one word he swore he'd never sell.
  theo_heart(L, dur) {
    const S = hospitalRoom(L, { girlExpr: 'sleep', theoExpr: 'sad', theoAt: [1.15, 0.85] });
    const gl = L.glow('#ffe6a0', 0.5, 1.6);
    return (t) => { const u = t / dur; L.spritePose(S.theo, { t, arms: [[0.14, 0], [0.5, -2.6]] }); L.spritePose(S.girl, { t, hold: hippo() });
      const c = S.theo.userData.toWorld(450, 760); gl.position.copy(c).add(V(L, [0, 0, 0.08])); gl.material.opacity = 0.5 + 0.5 * L.ease(u); gl.scale.setScalar(0.4 + 0.25 * Math.sin(t * 4) ** 2);
      cam(L, u, { from: [1.55, 1.95, 3.1], to: [1.45, 1.92, 2.75], look: [1.15, 1.75, 0.85], fov: 40 }, 2.0); L.dof(FOC, 0.004, 0.012); };
  },
  // 24 · Then she needs surgery.
  surgery_door(L, dur) {
    corridor(L, { night: true });
    const theo = L.place(L.makeChar({ ...THEO, expr: 'worried' }), 0.35, 0.4, 0);
    return (t) => { const u = t / dur; L.spritePose(theo, { t, sweat: true });
      cam(L, u, { from: [-0.4, 1.2, 4.2], to: [-0.3, 1.25, 3.6], look: [0.1, 1.8, -6], fov: 50 }, 1.2); L.dof(FOC, 0.0016, 0.008); };
  },
  // 25 · The shopkeeper holds that last word up to the light and goes pale.
  keeper_light(L, dur) {
    const S = wordShop(L, { keeperAt: [-0.1, 0.62], theoAt: [1.45, 2.7], theoExpr: 'sad' });
    const T = tongsHold(); const word = L.glow('#fff2c8', 0.5, 2.2); const core = L.glow('#ffffff', 0.22, 2.0);
    return (t) => { const u = t / dur;
      cam(L, u, { from: [0.9, 1.6, 4.4], to: [0.7, 1.65, 3.7], look: [0.0, 2.25, 0.8], fov: 48 }, 1.6);
      const lift = L.ease(L.clamp(u / 0.45));
      const target = V(L, [0.78 - 0.15 * lift, 1.75 + 1.0 * lift, 1.0]);
      const tip = aimTongs(L, S.keeper, T, target, { t, arms: [[0.14, 0], [1.6 + lift * 0.9, -0.5]] });
      if (tip) { word.position.copy(tip); core.position.copy(tip); }
      const e = u < 0.45 ? 'smirk' : u < 0.7 ? 'blank' : 'gasp'; if (S.keeper.userData.parts.expr !== e) { S.keeper.userData.parts.expr = e; S.keeper.userData.setExpr(e); }
      if (u > 0.7 && !S.keeper.userData.pale) { S.keeper.userData.pale = true; S.keeper.userData.cfg.skin = '#f4f6f8'; S.keeper.userData.redraw(); }
      L.spritePose(S.theo, { t });
      L.dof(FOC, 0.002, 0.01); };
  },
  // 26 · "Not this one, pal. You'll never get it back."
  keeper_warn(L, dur) {
    const S = wordShop(L, { keeperAt: [-0.1, 0.62], theoAt: [1.45, 2.7], keeperExpr: 'stern' });
    S.keeper.userData.cfg.skin = '#f4f6f8'; S.keeper.userData.redraw();
    const glint = L.glow('#ffffff', 0.25, 2.0);
    return (t) => { const u = t / dur;
      const e = Math.floor(t * 6.5) % 2 && u < 0.85 ? 'talk' : 'stern'; if (S.keeper.userData.parts.expr !== e) { S.keeper.userData.parts.expr = e; S.keeper.userData.setExpr(e); }
      L.spritePose(S.keeper, { t, arms: [[0.14, 0], [0.4, -0.3]] });
      glint.position.copy(S.keeper.userData.headWorld(-60, -15)).add(V(L, [0, 0, 0.06])); glint.material.opacity = Math.max(0, 1 - Math.abs(u - 0.15) * 6);
      cam(L, u, { from: [0.25, 2.05, 2.65], to: [0.15, 2.0, 2.3], look: [-0.1, 1.95, 0.62], fov: 40 }, 2.2); L.dof(FOC, 0.004, 0.012); };
  },
  // 27 · Theo opens wide anyway.
  theo_open(L, dur) {
    const S = wordShop(L, { keeper: false, theoAt: [1.25, 2.75], theoExpr: 'ahh' });
    const tg = new L.THREE.Group(); const chrome = mat(L, '#dfe5ee', { metalness: 0.7, roughness: 0.25 });
    for (const s of [-1, 1]) tg.add(L.mesh(new L.THREE.BoxGeometry(0.7, 0.025, 0.025), chrome, { pos: [0.35, s * 0.03, 0], rot: [0, 0, s * 0.04] })); L.scene.add(tg);
    return (t) => { const u = t / dur; L.spritePose(S.theo, { t, arms: [[0.14, 0], [0.14, 0]] });
      const m = S.theo.userData.headWorld(0, MOUTH); const k = L.ease(L.clamp(u / 0.8));
      tg.position.set(m.x - 0.7 - (1 - k) * 0.9, m.y + 0.02, m.z + 0.12); tg.rotation.y = 0.12;
      cam(L, u, { from: [1.05, 2.05, 4.5], to: [1.15, 2.0, 4.05], look: [1.25, 1.95, 2.75], fov: 38 }, 2.3); L.dof(FOC, 0.004, 0.012); };
  },
  // 28 · And the surgery is paid in full.
  flash_window(L, dur) {
    const S = southStreet(L);
    return (t) => { const u = t / dur; S.rn(t); const fl = L.easeIn(L.clamp((u - 0.45) / 0.55)); L.bloom(0.7 + 1.6 * fl, 0.7, 0.85 - 0.4 * fl);
      cam(L, u, { from: [2.6, 1.6, 2.6], to: [6.15, 1.35, 1.75], look: [6.6, 1.3, 1.7], fov: 46, e: L.easeIn }, 1.0); };
  },
  // 29a · Two weeks later, she runs down the hallway …
  hallway_run(L, dur) {
    corridor(L, { night: false });
    const theo = L.place(L.makeChar({ ...THEO, expr: 'happy' }), 0.75, 2.0, 0);
    const girl = L.place(L.makeChar({ ...GIRL, expr: 'beam' }), -0.15, -7, 0);
    return (t) => { const u = t / dur; const z = L.lerp(-7, 1.0, Math.min(1, u * 1.05)); L.moveTo(girl, -0.15, z);
      L.spritePose(girl, { t, walk: z < 0.95 ? 1 : 0, arms: [[2.4, 0.2], [2.4, 0.2]], hold: hippo(t * 9) });
      L.spritePose(theo, { t, sit: 1, arms: [[1.5, 0.4], [1.5, 0.4]] });
      cam(L, u, { from: [0.35, 1.35, 5.4], to: [0.3, 1.3, 4.8], look: [0.0, 1.0, -2], fov: 48 }, 1.0); L.dof(FOC, 0.0016, 0.008); };
  },
  // 29b · … and jumps into his arms.
  hug(L, dur) {
    corridor(L, { night: false });
    const theo = L.place(L.makeChar({ ...THEO, expr: 'happy' }), 0.3, 1.0, 0);
    const girl = noShadow(L.place(L.makeChar({ ...GIRL, expr: 'happy' }), 0.18, 1.14, 0, 0.75));
    return (t) => { const u = t / dur; const j = Math.sin(Math.min(1, u * 2.5) * Math.PI) * 0.12; girl.position.y = 0.75 + j;
      L.spritePose(theo, { t, arms: [[0.75, -1.0], [0.75, -1.0]] }); L.spritePose(girl, { t, laugh: 1, arms: [[2.2, 0.5], [2.2, 0.5]], hold: hippo() });
      cam(L, u, { from: [0.6, 1.95, 3.9], to: [0.5, 1.95, 3.4], look: [0.25, 1.75, 1.0], fov: 44 }, 1.6); L.dof(FOC, 0.0026, 0.01); };
  },
  // 30 · "Daddy, sing me the hippo song!"
  girl_beam(L, dur) {
    corridor(L, { night: false });
    const theo = L.place(L.makeChar({ ...THEO, expr: 'smile' }), 0.3, 1.0, 0);
    const girl = noShadow(L.place(L.makeChar({ ...GIRL, expr: 'beam' }), 0.18, 1.14, 0, 0.75));
    return (t) => { const u = t / dur; const e = Math.floor(t * 7) % 2 && u < 0.85 ? 'talk' : 'beam'; if (girl.userData.parts.expr !== e) { girl.userData.parts.expr = e; girl.userData.setExpr(e); }
      L.spritePose(theo, { t, arms: [[0.75, -1.0], [0.75, -1.0]] }); L.spritePose(girl, { t, arms: [[0.6, -1.0], [1.6, -1.0]], hold: hippo(Math.sin(t * 5) * 0.4) });
      cam(L, u, { from: [0.05, 2.05, 2.75], to: [0.1, 2.02, 2.45], look: [0.18, 1.95, 1.14], fov: 40 }, 2.4); L.dof(FOC, 0.004, 0.012); };
  },
  // 31 · Theo opens his mouth, and all that comes out is "sorry."
  theo_sorry(L, dur) {
    corridor(L, { night: false });
    const theo = L.place(L.makeChar({ ...THEO, expr: 'gasp' }), 0.3, 1.0, 0);
    const w = L.neonWord('sorry', { color: '#3f6dff', h: 0.2, strength: 1.35, blur: 0.8 }); L.scene.add(w);
    return (t) => { const u = t / dur; L.spritePose(theo, { t, arms: [[0.75, -1.65], [0.75, -1.65]] });
      if (u > 0.55 && theo.userData.parts.expr !== 'cry') { theo.userData.parts.expr = 'cry'; theo.userData.setExpr('cry'); }
      const m = theo.userData.headWorld(0, MOUTH); const k = L.clamp((u - 0.25) / 0.6);
      w.position.set(m.x + 0.36 * L.ease(k), m.y + 0.02 + 0.22 * k, m.z + 0.2); w.material.opacity = Math.min(1, k * 4) * (1 - L.clamp((u - 0.9) * 8)); w.scale.set(0.2 * w.userData.aspect * (0.5 + 0.5 * k), 0.2 * (0.5 + 0.5 * k), 1);
      cam(L, u, { from: [0.35, 2.05, 2.6], to: [0.32, 2.03, 2.25], look: [0.3, 1.98, 1.0], fov: 40 }, 2.5); L.dof(FOC, 0.004, 0.012); };
  },
  // 32 · The word he swore he'd never sell?
  shelf_push(L, dur) {
    const S = wordShop(L, { keeper: false, theo: false, light: 0.6, lamp: false });
    return (t) => { const u = t / dur; S.nameGlow.material.opacity = 1 - 0.75 * L.ease(u); S.nameJar.children[4].material.opacity = 1 - 0.7 * L.ease(u); cam(L, u, { from: [1.6, 3.0, 7.4], to: [0.35, 3.95, 1.7], look: [0.02, 3.5, -0.3], lookTo: [0.02, 3.9, -0.3], fov: 46 }, 1.0); L.dof(FOC, 0.002, 0.01); };
  },
  // 33a · Her name.
  name_jar(L, dur) {
    const S = wordShop(L, { keeper: false, theo: false, light: 0.6, lamp: false }); S.nameGlow.material.opacity = 0.1; S.nameJar.children[4].material.opacity = 0.2; S.nameJar.children[5].visible = false; L.bloom(0.35, 0.5, 1.0);
    const nm = L.neonWord('Rosie', { color: '#ffb84a', h: 0.17, strength: 1.3, blur: 0.7 }); nm.position.set(0.02, 3.9, -0.08); L.scene.add(nm);
    return (t) => { const u = t / dur; cam(L, u, { from: [0.06, 3.95, 1.05], to: [0.04, 3.93, 0.8], look: [0.02, 3.9, -0.28], fov: 40 }, 1.3); L.dof(FOC, 0.006, 0.014); };
  },
  // 33b · Schlussbild
  final_hug(L, dur) {
    corridor(L, { night: false });
    const theo = L.place(L.makeChar({ ...THEO, expr: 'sad' }), 0.3, 1.0, 0);
    const girl = noShadow(L.place(L.makeChar({ ...GIRL, expr: 'happy' }), 0.18, 1.14, 0, 0.75));
    return (t) => { const u = t / dur; L.spritePose(theo, { t, arms: [[0.75, -1.0], [0.75, -1.0]] }); L.spritePose(girl, { t, arms: [[2.2, 0.5], [2.2, 0.5]], hold: hippo() });
      cam(L, u, { from: [0.4, 1.9, 3.0], to: [0.5, 2.0, 4.6], look: [0.25, 1.75, 1.0], fov: 44 }, 1.5); L.dof(FOC, 0.0024, 0.01); };
  },
  // ---------------- Stil-Test: Figuren im Vorlage-Zeichenstil (noch nicht im Video)
  test_shop(L, dur) {
    const S = wordShop(L, { theoCfg: THEO_R, keeperCfg: KEEPER_R, refLight: true, keeperAt: [-0.35, 0.62], theoAt: [1.0, 2.55], theoExpr: 'worried', keeperExpr: 'smirk' });
    return (t) => { const u = t / dur; L.spritePose(S.keeper, { t, arms: [[0.14, 0], [0.9, -0.7]] }); L.spritePose(S.theo, { t });
      L.dof(cam(L, u, { from: [0.2, 1.8, 6.0], to: [0.3, 1.78, 5.6], look: [0.35, 1.55, 1.6], fov: 46 }, 1.35), 0.0018, 0.009); };
  },
  test_close(L, dur) {
    const S = wordShop(L, { theoCfg: THEO_R, keeperCfg: KEEPER_R, refLight: true, keeperAt: [-0.35, 0.62], theoAt: [1.0, 2.55], theoExpr: 'worried' });
    return (t) => { const u = t / dur; L.spritePose(S.theo, { t }); L.spritePose(S.keeper, { t });
      L.dof(cam(L, u, { from: [1.1, 2.0, 3.6], to: [1.1, 2.0, 3.5], look: [1.0, 1.95, 2.55], fov: 40 }, 2.4), 0.003, 0.011); };
  },
  test_day(L, dur) {
    corridor(L, { night: false }); L.spriteLight('#fff3e6', '#a8a0b8', 0.7, 0.1, 0.8, '#c8d4ff');
    const theo = L.place(L.makeChar({ ...THEO_R, expr: 'smile' }), 0.45, 1.0, 0);
    const girl = L.place(L.makeChar({ ...GIRL_R, expr: 'beam' }), -0.45, 1.15, 0); girl.userData.lookAt = [0.45, 1.8, 1.0]; theo.userData.lookAt = [-0.45, 1.2, 1.15];
    return (t) => { const u = t / dur; L.spritePose(theo, { t, arms: [[0.14, 0], [0.4, -0.2]] }); L.spritePose(girl, { t, arms: [[0.3, -0.6], [1.5, -0.8]], hold: hippo() });
      L.dof(cam(L, u, { from: [0.1, 1.5, 4.6], to: [0.1, 1.5, 4.4], look: [0.0, 1.3, 1.0], fov: 46 }, 1.3), 0.0016, 0.008); };
  },
};
