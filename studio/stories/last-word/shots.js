// "He Sold His Last Word" – Stil nach Vorlagen-Analyse: weiche, bemalte 3D-Kulissen OHNE Konturen,
// gezeichnete 2D-Figuren mit Szenenlicht, Neon-Woerter, Tiefenunschaerfe, Nebel, Bloom.
// Abstaende: Figur ↔ Objekt >= 0,6 (Laufwege), bei Nahkontakt (Hand am Tresen) >= 0,1.

// ------------------------------------------------------------ Figuren (eigene Figuren)
const THEO = { style: '2d', build: 'adult', body: 'egg', coat: '#2f6f73', knit: true, scarf: '#c8312f', hairStyle: 'messy', hair: '#1e1a1c', skin: '#f4e3cf', stubble: true, expr: 'worried', scale: 1.0 };
const GIRL = { style: '2d', build: 'kid', body: 'egg', coat: '#8a63c9', hairStyle: 'pigtails', hair: '#5a3524', ribbon: '#ffd21f', skin: '#f8e6d4', blush: true, expr: 'smile', scale: 0.92 };
const KEEPER = { style: '2d', build: 'adult', body: 'egg', coat: '#3a3550', apron: '#e9e2d0', hairStyle: 'slick', hair: '#2a2630', glasses: '#d8c27a', skin: '#efe3d6', expr: 'smirk', scale: 1.02 };
const RICH = { style: '2d', build: 'adult', body: 'egg', coat: '#d9a53a', robe: '#f6e6a8', hairStyle: 'bald', hair: '#5a4030', shades: true, mustache: true, mustacheColor: '#3b2a1a', skin: '#f6dcc4', expr: 'beam', scale: 1.05 };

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
function jarWall(L, { cols = 9, rows = 6, x0 = -3.85, y0 = 0.35, cw = 0.86, chh = 0.66, z = -0.3, seed = 3, empty = 0.12 } = {}) {
  const r = L.rand(seed), wood = mat(L, '#3b2618'), inner = mat(L, '#1a1420');
  const W = cols * cw, H = rows * chh;
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(W + 0.12, H + 0.12, 0.08), inner, { pos: [x0 + W / 2, y0 + H / 2, z - 0.22] }));
  for (let i = 0; i <= cols; i++) L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.06, H + 0.1, 0.5), wood, { pos: [x0 + i * cw, y0 + H / 2, z] }));
  for (let j = 0; j <= rows; j++) L.scene.add(L.mesh(new L.THREE.BoxGeometry(W + 0.1, 0.06, 0.5), wood, { pos: [x0 + W / 2, y0 + j * chh, z] }));
  let k = 0;
  for (let j = 0; j < rows; j++) for (let i = 0; i < cols; i++) {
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
function wordShop(L, { keeper = true, theo = true, theoAt = [1.25, 2.75], keeperExpr = 'smirk', theoExpr = 'worried', light = 1 } = {}) {
  L.post.on = true; L.post.halftone = 0.12;
  L.newScene({ bg: '#0b0d1c', soft: true });
  nightLights(L, { moon: [3, 8, 9], shadowSize: 7 });
  L.fog('#141838', 0.03); L.bloom(0.6, 0.55, 0.9);
  L.grade({ tint: [0.95, 0.97, 1.08], vignette: 0.62, contrast: 1.1, grain: 0.045, sat: 1.1 });
  L.spriteTint('#ffffff', '#ffc98a'); L.spriteLight('#ffd7a8', '#3a4580', -0.4);
  // Raum
  plane(L, 12, 10, mat(L, '#ffffff', { map: checker(L, '#9a8c74', '#2c2e40', [7, 6]), roughness: 0.5 }), [0, 0, 3.5], [-Math.PI / 2, 0, 0]);
  shopDressing(L);
  plane(L, 12, 6, mat(L, '#ffffff', { map: plaster(L, '#243556', [4, 2]) }), [0, 3, -0.55]);
  for (const sx of [-1, 1]) plane(L, 10, 6, mat(L, '#ffffff', { map: plaster(L, '#1f2d4a', [3, 2]) }), [sx * 5.2, 3, 3.5], [0, -sx * Math.PI / 2, 0]);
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
  const ledgerTex = L.canvasTex(512, 360, (c) => { c.fillStyle = '#efe4c8'; c.fillRect(0, 0, 512, 360); c.strokeStyle = 'rgba(80,110,170,0.35)'; c.lineWidth = 2; for (let y = 40; y < 360; y += 30) { c.beginPath(); c.moveTo(20, y); c.lineTo(492, y); c.stroke(); } c.fillStyle = '#6b4a35'; c.fillRect(250, 0, 12, 360); });
  L.scene.add(L.mesh(new L.THREE.BoxGeometry(0.9, 0.04, 0.62), mat(L, '#ffffff', { map: ledgerTex }), { pos: [0.15, 1.08, 1.45], rot: [0, 0.15, 0] }));
  const jar = wordJar(L, null, '#ffd27a', 1.0); jar.position.set(-0.55, 1.06, 1.3); L.scene.add(jar);
  lampOver(L, 0.1, 3.3, 1.3, { power: 12 * light });
  L.pointLight('#7f8fff', 3, [-3.5, 3.5, 3.5], 9);           // kuehles Fuelllicht von links
  L.pointLight('#ffb070', 2.2, [0.5, 1.3, 3.6], 5);           // warmer Schein auf die Tresenfront
  L.pointLight('#ff9fd0', 1.6, [-4.4, 4.2, 1.0], 4);          // Neon-Schein
  const out = { jar };
  if (keeper) { out.keeper = L.place(L.makeChar({ ...KEEPER, expr: keeperExpr }), -0.15, 0.55, 0); }
  if (theo) { out.theo = L.place(L.makeChar({ ...THEO, expr: theoExpr }), theoAt[0], theoAt[1], 0); out.theo.userData.lookAt = [-0.15, 1.9, 0.55]; if (out.keeper) out.keeper.userData.lookAt = [theoAt[0], 1.9, theoAt[1]]; }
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

// ------------------------------------------------------------ Shots
export const shots = {
  proto_shop(L, dur) {
    const S = wordShop(L);
    return (t) => { const u = t / dur;
      L.spritePose(S.keeper, { t, arms: [[0.14, 0], [0.9, -0.6]] }); L.spritePose(S.theo, { t });
      L.camMove(u, { from: [-1.4, 2.3, 9.6], to: [-1.0, 2.2, 8.6], look: [0.2, 1.9, 1.0], fov: 50 }); L.dof(7.6, 0.0016, 0.008); };
  },
  proto_street(L, dur) {
    const S = southStreet(L);
    const theo = L.place(L.makeChar({ ...THEO, expr: 'worried' }), 4.4, -2.2, 0); theo.userData.lookAt = [6, 1.5, -2];
    return (t) => { S.rn(t); L.spritePose(theo, { t });
      L.camMove(t / dur, { from: [-1.2, 2.0, 5.0], to: [-0.9, 1.9, 4.2], look: [5.2, 2.6, -7], fov: 52 }); L.dof(8.5, 0.0014, 0.008); };
  },
};
