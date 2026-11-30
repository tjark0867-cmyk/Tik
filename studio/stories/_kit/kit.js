// Gemeinsame Bausteine fuer Storys im Vorlage-Stil (weiche Kulissen, 2D-Figuren mit Szenenlicht).
export const V = (L, a) => new L.THREE.Vector3(...a);
export function mat(L, color, o = {}) { const m = new L.THREE.MeshStandardMaterial({ color, roughness: 0.8, metalness: 0, ...o }); m.userData.outlineParameters = { visible: false }; return m; }
export function emissive(L, color, k = 1.4) { const m = new L.THREE.MeshBasicMaterial({ color: new L.THREE.Color(color).multiplyScalar(k) }); m.userData.outlineParameters = { visible: false }; return m; }
export function plane(L, w, h, material, pos, rot = [0, 0, 0], parent = null) { const m = L.mesh(new L.THREE.PlaneGeometry(w, h), material, { pos, rot, shadow: false }); (parent || L.scene).add(m); return m; }
export function box(L, w, h, d, material, pos, rot = [0, 0, 0], parent = null) { const m = L.mesh(new L.THREE.BoxGeometry(w, h, d), typeof material === 'string' ? mat(L, material) : material, { pos, rot }); (parent || L.scene).add(m); return m; }
export function cylinder(L, rt, rb, h, material, pos, rot = [0, 0, 0], seg = 20, parent = null) { const m = L.mesh(new L.THREE.CylinderGeometry(rt, rb, h, seg), typeof material === 'string' ? mat(L, material) : material, { pos, rot }); (parent || L.scene).add(m); return m; }
export function noShadow(ch) { if (ch.userData.shadow) ch.userData.shadow.visible = false; return ch; }
export function tex(L, w, h, draw, repeat = null) { return L.canvasTex(w, h, (c, W, H) => { draw(c, W, H); }, repeat ? { repeat } : {}); }

// ---------------------------------------------------------------- Texturen
export function checker(L, a = '#d8d0bd', b = '#26283a', repeat = [6, 6]) {
  return L.canvasTex(256, 256, (g, w, h) => { for (let y = 0; y < 4; y++) for (let x = 0; x < 4; x++) { g.fillStyle = (x + y) % 2 ? a : b; g.fillRect(x * 64, y * 64, 64, 64); } L.paintNoise(g, w, h, 13, 0.8); }, { repeat });
}
export function brick(L, base = '#7a4a3a', repeat = [4, 4]) {
  return L.canvasTex(256, 256, (g, w, h) => { g.fillStyle = L.shade(base, -0.25); g.fillRect(0, 0, w, h); const r = L.rand(9);
    for (let y = 0; y < 16; y++) for (let x = -1; x < 5; x++) { g.fillStyle = L.shade(base, (r() - 0.5) * 0.16); g.fillRect(x * 64 + (y % 2) * 32 + 2, y * 16 + 2, 60, 13); } L.paintNoise(g, w, h, 17, 1); }, { repeat });
}
export function plaster(L, base = '#2a3550', repeat = [3, 2]) { return L.canvasTex(256, 256, (g, w, h) => { g.fillStyle = base; g.fillRect(0, 0, w, h); L.paintNoise(g, w, h, 21, 1.6); }, { repeat }); }
export function marble(L, a = '#e8e2d6', b = '#b8ac98', repeat = [6, 6]) {
  return L.canvasTex(256, 256, (g, w, h) => { for (let y = 0; y < 2; y++) for (let x = 0; x < 2; x++) { g.fillStyle = (x + y) % 2 ? a : b; g.fillRect(x * 128, y * 128, 128, 128); }
    const r = L.rand(5); g.strokeStyle = 'rgba(90,80,70,0.18)'; g.lineWidth = 2; for (let i = 0; i < 14; i++) { g.beginPath(); g.moveTo(r() * w, r() * h); g.bezierCurveTo(r() * w, r() * h, r() * w, r() * h, r() * w, r() * h); g.stroke(); } L.paintNoise(g, w, h, 6, 0.6); }, { repeat });
}
export function wallpaperDamask(L, base = '#6a2a2a', repeat = [6, 3]) {
  return L.canvasTex(128, 128, (g, w, h) => { g.fillStyle = base; g.fillRect(0, 0, w, h); g.fillStyle = L.shade(base, 0.08);
    for (const [x, y] of [[32, 32], [96, 96]]) { g.beginPath(); g.ellipse(x, y, 14, 22, 0, 0, 7); g.fill(); g.beginPath(); g.ellipse(x, y - 26, 6, 8, 0, 0, 7); g.fill(); } L.paintNoise(g, w, h, 8, 0.6); }, { repeat });
}

// ---------------------------------------------------------------- Licht
export function nightLights(L, { amb = 1, moon = [-4, 9, 6], shadowSize = 10, hemi = '#8f9cff', ground = '#2a2148', moonColor = '#a9b8ff' } = {}) {
  const T = L.THREE;
  L.scene.add(new T.HemisphereLight(hemi, ground, 1.5 * amb)); L.scene.add(new T.AmbientLight('#4a5aa8', 0.9 * amb));
  const d = new T.DirectionalLight(moonColor, 1.5 * amb); d.position.set(...moon); d.castShadow = true; d.shadow.mapSize.set(1024, 1024);
  Object.assign(d.shadow.camera, { left: -shadowSize, right: shadowSize, top: shadowSize, bottom: -shadowSize, near: 0.5, far: 80 }); d.shadow.bias = -0.0008; d.shadow.radius = 4; L.scene.add(d);
}
/** Nacht-Szene: blaue Nacht, warme Lampen, Figuren warm/kuehl beleuchtet */
export function nightSet(L, { bg = '#0b0d1c', fogC = '#141838', fogD = 0.03, amb = 1, moon = [3, 8, 9], shadowSize = 8, bloomS = 0.6, key = '#ffd6ac', fill = '#c4c0f2', floor = '#4a5290', side = -0.6, tint = [0.95, 0.97, 1.08] } = {}) {
  L.post.on = true; L.post.halftone = 0.08;
  L.newScene({ bg, soft: true }); nightLights(L, { amb, moon, shadowSize });
  L.fog(fogC, fogD); L.bloom(bloomS, 0.55, 0.9);
  L.grade({ tint, vignette: 0.6, contrast: 1.1, grain: 0.045, sat: 1.1 });
  L.spriteTint('#ffffff', null); L.spriteLight(key, floor, side, 0.1, 0.8, fill);
}
/** Warmes Innen-/Abendlicht (1920er-Paris: goldbraun) */
export function warmSet(L, { bg = '#1a120c', fogC = '#2a1c14', fogD = 0.025, amb = 0.85, key = '#ffdcb0', fill = '#d8c4e8', floor = '#6a4a40', side = -0.5, bloomS = 0.5 } = {}) {
  nightSet(L, { bg, fogC, fogD, amb, key, fill, floor, side, bloomS, tint: [1.05, 1.0, 0.92] });
  L.grade({ tint: [1.06, 1.0, 0.9], vignette: 0.6, contrast: 1.08, grain: 0.045, sat: 1.05 });
}
export function daySet(L, { sky = { top: '#6fb6ec', bottom: '#fff0d8' }, key = '#fff0dc', fill = '#d0d8ff', floor = '#a8a0b8', side = 0.5, sun = [-6, 12, 8], bloomS = 0.4, shadowSize = 12 } = {}) {
  L.post.on = true; L.post.halftone = 0.04;
  L.newScene({ soft: true }); L.sky(sky);
  const T = L.THREE; L.scene.add(new T.HemisphereLight('#dfeeff', '#a89070', 1.05)); L.scene.add(new T.AmbientLight('#fff2e0', 0.25));
  const d = new T.DirectionalLight('#fff0d8', 1.8); d.position.set(...sun); d.castShadow = true; d.shadow.mapSize.set(1024, 1024);
  Object.assign(d.shadow.camera, { left: -shadowSize, right: shadowSize, top: shadowSize, bottom: -shadowSize, near: 0.5, far: 80 }); d.shadow.bias = -0.0008; d.shadow.radius = 4; L.scene.add(d);
  L.bloom(bloomS, 0.6, 1.05); L.grade({ vignette: 0.45, contrast: 1.06, sat: 1.1, grain: 0.035, tint: [1.03, 1.0, 0.95] });
  L.spriteTint('#ffffff', null); L.spriteLight(key, floor, side, 0.1, 0.8, fill);
}
export function lampOver(L, x, y, z, { power = 9, color = '#ffc27a', cone = 0.05, shade = '#2a3a36' } = {}) {
  L.hangLamp(x, y, z, { power, color, shade, cone: false });
  if (cone) L.lightCone([x, y - 0.12, z], { r: 1.3, h: y - 0.15, color, opacity: cone });
}

// ---------------------------------------------------------------- Kamera
/** Kamerafahrt mit Abstandsfaktor k (Hochformat). Gibt den Fokusabstand zurueck. */
export function cam(L, u, o, k = 1) {
  const lookTo = o.lookTo || o.look;
  const pull = (p, look) => look.map((l, i) => l + (p[i] - l) * k);
  L.camMove(u, { ...o, from: pull(o.from, o.look), to: pull(o.to || o.from, lookTo) });
  const kk = (o.e || L.ease)(u); const lk = o.look.map((l, i) => L.lerp(l, lookTo[i], kk));
  return L.camera.position.distanceTo(V(L, lk));
}

// ---------------------------------------------------------------- 2D-Elemente
export function bubble(L, text = '', { h = 0.55, color = '#d6d6d2', ink = '#1a1414', size = 120, font = 'Fredoka' } = {}) {
  const t = L.canvasTex(360, 300, (c) => { c.lineWidth = 12; c.strokeStyle = ink; c.fillStyle = color;
    c.beginPath(); c.ellipse(180, 125, 160, 105, 0, 0, 7); c.fill(); c.stroke(); c.beginPath(); c.moveTo(120, 212); c.lineTo(95, 290); c.lineTo(175, 224); c.closePath(); c.fill(); c.stroke();
    c.fillStyle = color; c.beginPath(); c.ellipse(180, 125, 150, 96, 0, 0, 7); c.fill();
    if (text) L.fitText(c, text, 180, 128, 260, size, `700 $px ${font}`, ink); });
  const sp = new L.THREE.Sprite(new L.THREE.SpriteMaterial({ map: t, transparent: true, depthWrite: false, depthTest: false, fog: false })); sp.scale.set(h * 1.2, h, 1); sp.renderOrder = 9; L.scene.add(sp); return sp;
}
/** Bild-Tafel (Canvas) als flache Ebene */
export function card(L, w, h, draw, { px = 512, lit = false, pos = [0, 0, 0], rot = [0, 0, 0], parent = null, double = false } = {}) {
  const ph = Math.round(px * h / w);
  const t = L.canvasTex(px, ph, (c) => draw(c, px, ph));
  const m = lit ? new L.THREE.MeshBasicMaterial({ map: t, side: double ? L.THREE.DoubleSide : L.THREE.FrontSide }) : new L.THREE.MeshStandardMaterial({ map: t, roughness: 0.85, side: double ? L.THREE.DoubleSide : L.THREE.FrontSide });
  m.userData.outlineParameters = { visible: false };
  const mesh = L.mesh(new L.THREE.PlaneGeometry(w, h), m, { pos, rot, shadow: false }); (parent || L.scene).add(mesh); mesh.userData.tex = t; mesh.userData.canvas = t.image; return mesh;
}
/** Sprite, das per Canvas gezeichnet wird (immer zur Kamera) */
export function spriteCard(L, w, h, draw, { px = 512, depthTest = true, strength = 1 } = {}) {
  const ph = Math.round(px * h / w); const t = L.canvasTex(px, ph, (c) => draw(c, px, ph));
  const sp = new L.THREE.Sprite(new L.THREE.SpriteMaterial({ map: t, transparent: true, depthWrite: false, depthTest, fog: false, color: new L.THREE.Color(strength, strength, strength) }));
  sp.scale.set(w, h, 1); sp.renderOrder = 8; L.scene.add(sp); return sp;
}
