// City view prototype: one Victoria 2 province, drawn as a town you can float over.
'use strict';
(async () => {
const $ = id => document.getElementById(id), T3 = THREE, clamp = (v, a, b) => Math.max(a, Math.min(b, v)), mix = (a, b, k) => a + (b - a) * k;
const phone = matchMedia('(pointer:coarse)').matches || innerWidth < 700, calm = matchMedia('(prefers-reduced-motion:reduce)').matches;
const nf = new Intl.NumberFormat('en-GB'), sleep = () => new Promise(r => setTimeout(r)), bar = p => $('bar').style.width = p + '%';

/* ---------- what the game would hand over ---------- */
const STARTS = [
  {name: 'HPM in 1836', pop: 141032, rail: 0, nav: 1, fort: 1, fac: []},
  {name: 'HPM in 1861', pop: 200916, rail: 2, nav: 3, fort: 1, fac: [['Fertilizer factory', 1], ['Clipper shipyard', 1], ['Distillery', 1]]},
  {name: 'DoD in 1836', pop: 501600, rail: 0, nav: 1, fort: 1, fac: [['Small arms factory', 2], ['Ammunition factory', 2], ['Glassworks', 2]]}
];
const MORE = ['Textile mill', 'Ironworks', 'Brewery', 'Furniture factory', 'Machine works', 'Cannery', 'Paper mill', 'Steamer shipyard'];
// Townspeople against the year the real city had that many (census, 1801 to 1930)
const CENSUS = [[80000, 1770], [100975, 1801], [120819, 1840], [155143, 1860], [181291, 1870], [234850, 1880], [312859, 1890], [378235, 1901], [462161, 1911], [561344, 1921], [617069, 1930], [700000, 1937]];
const table = (v, a, b) => { for (let i = 1; i < CENSUS.length; i++) if (v <= CENSUS[i][a] || i === CENSUS.length - 1) { const p = CENSUS[i - 1], q = CENSUS[i]; return p[b] + (q[b] - p[b]) * clamp((v - p[a]) / (q[a] - p[a]), 0, 1); } };
const yearOf = pop => table(pop, 0, 1), popOf = y => table(y, 1, 0);
const S = {pop: 141032, rail: 0, nav: 1, fort: 1, fac: [], sky: 0, names: true};

/* ---------- loading ---------- */
const get = async u => { const r = await fetch(u); if (!r.ok) throw Error(u + ' ' + r.status); return r; };
const img = async (u, max) => { const b = await createImageBitmap(await (await get(u)).blob(), {imageOrientation: 'none', premultiplyAlpha: 'none', colorSpaceConversion: 'none'}); return max && b.width > max ? createImageBitmap(b, {resizeWidth: max, resizeHeight: max, resizeQuality: 'high'}) : b; };
let C, D = {}, pics;
try {
  C = await (await get('city.json')).json(); bar(6);
  const r = await get('data.json'), rd = r.body.getReader(), ps = []; let n = 0; const size = 6.1e6;
  for (;;) { const {done, value} = await rd.read(); if (done) break; ps.push(value); n += value.length; bar(6 + 50 * Math.min(1, n / size)); }
  const s = JSON.parse(await new Blob(ps).text()); let b; if (Uint8Array.fromBase64) b = Uint8Array.fromBase64(s).buffer; else { const t = atob(s), o = new Uint8Array(t.length); for (let i = 0; i < t.length; i++) o[i] = t.charCodeAt(i); b = o.buffer; }
  const T = {i2: Int16Array, i4: Int32Array, u1: Uint8Array, u2: Uint16Array, u4: Uint32Array}; for (const k in C.dir) { const [t, o, m] = C.dir[k]; D[k] = new T[t](b, o, m); }
  pics = await Promise.all([img('land.webp'), img('town.webp', phone ? 2048 : 0), img('mask.webp'), img('far.webp')]); bar(62);
} catch (e) { $('ltext').textContent = 'The city data could not be loaded. Reload the page to try again.'; console.error(e); return; }
const [OX, OY] = C.o, NB = D.h.length;

/* ---------- colours ---------- */
const lin = Array.from({length: 256}, (_, i) => { const c = i / 255; return Math.round(255 * (c < .04045 ? c / 12.92 : ((c + .055) / 1.055) ** 2.4)); });
const hex = h => [1, 3, 5].map(i => lin[parseInt(h.slice(i, i + 2), 16)]), pal = s => s.split(' ').map(h => hex('#' + h));
const W = {plaster: pal('d9b069 e3cb98 c98b66 d9cfb8 cfb592 b9bfae d6a083 e6d6b4'), red: pal('96594a 8c5443 a26c53 84503f 9a6550'), mid: pal('c2a472 96594a d4c6ac a26c53 c6ad86'), conc: pal('cbc3b2 bdb5a6 d3cbbb'), wood: pal('6e4b35 5b4131 84603f'), other: pal('b8ac98 c3b8a2')};
const R = {tile: pal('b9684c a65a43 c27a58 ad6650 c98563 9d5a47 b87355'), slate: pal('62605f 6b6764 585a5e'), cem: pal('83766d 786c62'), felt: pal('5f5d5a 686560'), copper: pal('6ea28c 639681'), thatch: pal('97825a 8b774f a38d63'), none: pal('7d756b 86796c')};
const seed = b => (b * 2654435761 >>> 8) & 255;
function skin(b, area) {
  const s = seed(b), y = D.birth[b], w = D.wl[b], r = D.rf[b], pk = (p, k = 0) => p[(s >> k) % p.length]; let wall;
  if (w === 1 || w === 0) wall = y < 1855 ? pk(W.plaster) : y < 1900 ? (s & 64 ? pk(W.plaster) : pk(W.red)) : pk(s % 3 ? W.red : W.mid);
  else wall = pk(w === 5 ? W.wood : w === 4 ? W.plaster : w === 2 || w === 3 || w === 6 ? W.conc : W.other);
  return [wall, pk(r === 5 ? R.tile : r === 3 || r === 10 ? R.slate : r === 4 ? R.cem : r === 1 || r === 2 ? R.felt : r === 6 ? R.copper : r === 7 ? R.thatch : y < 1880 ? R.tile : R.none, 2)];
}

/* ---------- scene ---------- */
const canvas = $('map'); let ren;
try { ren = new T3.WebGLRenderer({canvas, antialias: true, powerPreference: 'high-performance'}); } catch (e) { $('ltext').textContent = 'This needs a browser with 3D graphics (WebGL) turned on.'; return; }
ren.setPixelRatio(Math.min(devicePixelRatio || 1, phone ? 1.75 : 1.6)); ren.shadowMap.enabled = true; ren.shadowMap.type = T3.PCFSoftShadowMap; ren.shadowMap.autoUpdate = false;
const scene = new T3.Scene(), cam = new T3.PerspectiveCamera(42, 1, 1, 30000); scene.fog = new T3.Fog(0xffffff, 2500, 9500);
const hemi = new T3.HemisphereLight(0xffffff, 0xb9a88f, 1.5), sun = new T3.DirectionalLight(0xffffff, 2.5), SUN = new T3.Vector3(0, 1, 0);
sun.castShadow = true; sun.shadow.mapSize.set(phone ? 1536 : 3072, phone ? 1536 : 3072); sun.shadow.bias = -.0005; sun.shadow.normalBias = .8; scene.add(hemi, sun, sun.target);
const U = {uY: {value: 1836}, uF: {value: 1}, uN: {value: 0}, uT: {value: 0}, uSun: {value: SUN}, uSunC: {value: new T3.Color()}, uTop: {value: new T3.Color()}, uLow: {value: new T3.Color()}};
const LIFE = `attribute vec4 life; uniform float uY, uF;
float alive(){ float g = smoothstep(0., 1., (uY - life.x) / 2.2 + .15) * (1. - smoothstep(0., 1., (uY - life.y) / 1.2)); if (life.z > .5 && life.z < 1.5) g *= 1. - uF; if (life.z > 1.5) g *= uF; return g; }`;
const GROW = 'float up = alive(); transformed.y *= up; if (up < .004) transformed = vec3(0., -900., 0.);';
let keyN = 0;
function living(m, extra) { const key = 'living' + keyN++; m.customProgramCacheKey = () => key; m.onBeforeCompile = s => { Object.assign(s.uniforms, U); s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\n' + LIFE).replace('#include <begin_vertex>', '#include <begin_vertex>\n' + GROW); if (extra) extra(s); }; return m; }
const mat = living(new T3.MeshLambertMaterial({vertexColors: true, side: T3.DoubleSide, shadowSide: T3.DoubleSide}), s => {
  s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute vec4 info; varying vec4 vI; varying vec3 vP, vM;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvI = info; vP = position * .05; vM = normal;');
  s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>
uniform float uN; varying vec4 vI; varying vec3 vP, vM; float lit = 0.;
float hs(vec2 p){ return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
float bx(vec2 f, vec2 a, vec2 b, vec2 w){ vec2 q = clamp((f - a) / w + .5, 0., 1.) * clamp((b - f) / w + .5, 0., 1.); return q.x * q.y; }`).replace('#include <color_fragment>', `#include <color_fragment>
vec3 nn = normalize(vM);
if (abs(nn.y) < .35) {
  diffuseColor.rgb *= mix(.66, 1., smoothstep(0., 7., vP.y)); float st = floor(vI.y + .5);
  if (st > .5) {
    float sp = st < 1.5 ? 2.3 : 4.2, sh = max(2., floor(vI.x + .5) * .1);
    vec2 g = vec2(dot(vP.xz, normalize(vec2(nn.z, -nn.x) + 1e-5)) / sp, vP.y / sh), f = fract(g), w = max(fwidth(g), vec2(1e-4)), id = floor(g);
    float on = step((id.y + .86) * sh, vI.w * .5), k = 1. - smoothstep(.3, .75, max(w.x, w.y));
    vec2 a = st < 1.5 ? vec2(.28, .27) : vec2(.15, .25), b = st < 1.5 ? vec2(.72, .84) : vec2(.85, .82);
    float fr = bx(f, a, b, w), pn = bx(f, a + vec2(.045, .035), b - vec2(.045, .035), w); pn *= 1. - bx(f, vec2(.475, 0.), vec2(.525, 1.), w); pn *= 1. - bx(f, vec2(0., .61), vec2(1., .65), w);
    float h = hs(id + floor(vI.z + .5)), area = (b.x - a.x) * (b.y - a.y); vec3 gl = mix(vec3(.045, .055, .065), vec3(.15, .18, .2), h * h), wh = vec3(.72, .69, .62);
    diffuseColor.rgb = mix(diffuseColor.rgb, mix(wh, gl, pn), fr * on * k); diffuseColor.rgb = mix(diffuseColor.rgb, mix(diffuseColor.rgb, gl, area * .55), on * (1. - k));
    lit = on * mix(area * .3, pn * step(.5, h) * (.5 + .5 * fract(h * 7.)), k);
  }
}`).replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\ntotalEmissiveRadiance += vec3(1., .58, .2) * lit * uN * 1.25;');
});
const shade = living(new T3.MeshDepthMaterial({depthPacking: T3.RGBADepthPacking, side: T3.DoubleSide}));

/* ---------- building blocks ---------- */
const ringArea = r => { let a = 0; for (let i = 0, j = r.length - 1; i < r.length; j = i++) a += r[j][0] * r[i][1] - r[i][0] * r[j][1]; return a / 2; };
const ALWAYS = [1700, 9999, 0, 0];
class Pile { // 1 unit = 5 cm, y up, z south
  constructor(n = 4096) { this.n = this.m = 0; this.p = new Int16Array(n * 4); this.q = new Int8Array(n * 4); this.c = new Uint8Array(n * 4); this.f = new Uint8Array(n * 4); this.l = new Int16Array(n * 4); this.x = new Uint32Array(n * 2); this.life = ALWAYS; }
  room(v, i) { if ((this.n + v) * 4 > this.p.length) for (const k of ['p', 'q', 'c', 'f', 'l']) { const o = this[k], a = new o.constructor(Math.max(o.length * 2, (this.n + v) * 4)); a.set(o); this[k] = a; } if (this.m + i > this.x.length) { const a = new Uint32Array(Math.max(this.x.length * 2, this.m + i)); a.set(this.x); this.x = a; } }
  v(x, y, z, a, b, d, c, f) { const i = this.n++ * 4; this.p[i] = x; this.p[i + 1] = y; this.p[i + 2] = z; this.q[i] = a; this.q[i + 1] = b; this.q[i + 2] = d; this.c[i] = c[0]; this.c[i + 1] = c[1]; this.c[i + 2] = c[2]; this.c[i + 3] = 255; for (let k = 0; k < 4; k++) { this.f[i + k] = f[k]; this.l[i + k] = this.life[k]; } }
  tri(a, b, c) { this.x[this.m++] = a; this.x[this.m++] = b; this.x[this.m++] = c; }
  quad(a, b, c, d, col, f = [0, 0, 0, 0]) { const ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = d[0] - a[0], vy = d[1] - a[1], vz = d[2] - a[2]; let nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx; const L = Math.hypot(nx, ny, nz) || 1; nx *= 127 / L; ny *= 127 / L; nz *= 127 / L; this.room(4, 6); const s = this.n; for (const q of [a, b, c, d]) this.v(q[0] * 20, q[2] * 20, -q[1] * 20, nx, nz, -ny, col, f); this.tri(s, s + 1, s + 2); this.tri(s, s + 2, s + 3); }
  walls(r, z0, z1, col, f) { for (let i = 0, n = r.length; i < n; i++) { const a = r[i], b = r[(i + 1) % n]; this.quad([a[0], a[1], z0], [b[0], b[1], z0], [b[0], b[1], z1], [a[0], a[1], z1], col, f); } }
  loft(a, z0, b, z1, col, f) { for (let i = 0, n = a.length; i < n; i++) { const j = (i + 1) % n; this.quad([...a[i], z0], [...a[j], z0], [...b[j], z1], [...b[i], z1], col, f); } }
  cap(rings, z, col) { const fl = [], ho = []; rings.forEach((r, i) => { if (i) ho.push(fl.length / 2); for (const p of r) fl.push(p[0], p[1]); }); const t = earcut(fl, ho.length ? ho : null); this.room(fl.length / 2, t.length); const s = this.n, f = [0, 0, 0, 0]; for (let i = 0; i < fl.length; i += 2) this.v(fl[i] * 20, z * 20, -fl[i + 1] * 20, 0, 127, 0, col, f); for (const i of t) this.x[this.m++] = s + i; }
  block(rings, z0, z1, col, roof, f) { rings.forEach((r, i) => { const a = ringArea(r); this.walls((a > 0) === (i === 0) ? r : r.slice().reverse(), z0, z1, col, f); }); this.cap(rings, z1, roof); }
  geo() { const g = new T3.BufferGeometry(), n = this.n * 4, A = (a, k) => new T3.BufferAttribute(a.slice(0, n), 4, k); g.setAttribute('position', A(this.p)); g.setAttribute('normal', A(this.q, true)); g.setAttribute('color', A(this.c, true)); g.setAttribute('info', A(this.f)); g.setAttribute('life', A(this.l)); g.setIndex(new T3.BufferAttribute(this.x.slice(0, this.m), 1)); let r2 = 0; for (let i = 0; i < n; i += 4) r2 = Math.max(r2, this.p[i] ** 2 + this.p[i + 1] ** 2 + this.p[i + 2] ** 2); g.boundingSphere = new T3.Sphere(new T3.Vector3(), Math.sqrt(r2) + 5); return g; }
  mesh(x, y) { if (!this.m) return null; const m = new T3.Mesh(this.geo(), mat); m.customDepthMaterial = shade; m.scale.setScalar(.05); m.position.set(x - OX, 0, OY - y); m.castShadow = m.receiveShadow = true; scene.add(m); return m; }
}
const inset = (r, d) => { const n = r.length, o = [], e = r.map((p, i) => { const q = r[(i + 1) % n], L = Math.hypot(q[0] - p[0], q[1] - p[1]) || 1e-6; return [(q[0] - p[0]) / L, (q[1] - p[1]) / L]; });
  for (let i = 0; i < n; i++) { const a = e[(i + n - 1) % n], b = e[i], k = 1 + a[0] * b[0] + a[1] * b[1]; if (k < .25) return null; o.push([r[i][0] - (a[1] + b[1]) / k * d, r[i][1] + (a[0] + b[0]) / k * d]); }
  for (let i = 0; i < n; i++) { const p = o[i], q = o[(i + 1) % n]; if ((q[0] - p[0]) * e[i][0] + (q[1] - p[1]) * e[i][1] < -.05) return null; } return o; };
function gable(P, r, eave, rise, wall, roof, f) { // four corners, ridge along the longer side
  const L = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]); if (L(r[0], r[1]) < L(r[1], r[2])) r = [r[1], r[2], r[3], r[0]]; const m = (a, b) => [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, eave + rise], p = m(r[1], r[2]), q = m(r[3], r[0]), t = eave + rise, N = [0, 0, 0, 0];
  P.walls(r, 0, eave, wall, f); P.quad([...r[0], eave], [...r[1], eave], p, q, roof, N); P.quad([...r[2], eave], [...r[3], eave], q, p, roof, N); P.quad([...r[1], eave], [...r[2], eave], p, p, wall, N); P.quad([...r[3], eave], [...r[0], eave], q, q, wall, N);
}
function pitched(P, rings, eave, rise, w, wall, roof, f) {
  const r = rings[0].filter((p, i, a) => { const q = a[(i + 1) % a.length]; return Math.hypot(p[0] - q[0], p[1] - q[1]) > .35; });
  if (rings.length === 1 && r.length === 4) return gable(P, r, eave, rise, wall, roof, f);
  if (rings.length === 1 && r.length > 2) for (const k of [.47, .36, .22]) { const o = inset(r, w * k); if (!o) continue; P.walls(r, 0, eave, wall, f); P.loft(r, eave, o, eave + rise, roof); P.cap([o], eave + rise, roof); return; }
  if (rings.length > 1) { const o = inset(r, 3.5), h = rings.slice(1).map(q => inset(q, 3.5)); if (o && h.every(Boolean)) { P.walls(r, 0, eave, wall, f); rings.slice(1).forEach((q, i) => { P.walls(q, 0, eave, wall, f); P.loft(q, eave, h[i], eave + rise * .7, roof); }); P.loft(r, eave, o, eave + rise * .7, roof); P.cap([o, ...h], eave + rise * .7, roof); return; } }
  P.block(rings, 0, eave + rise * .5, wall, roof, f);
}
const around = (x, y, r, n, a = 0) => Array.from({length: n}, (_, i) => [x + Math.cos(a + i / n * 2 * Math.PI) * r, y + Math.sin(a + i / n * 2 * Math.PI) * r]);
const stacks = []; // chimneys that smoke: x, y, top, birth, size
const SKIP = new Set();
function house(P, b, cx, cy) {
  const rs = []; let area = 0, per = 0; for (let r = D.fr[b]; r < D.fr[b + 1]; r++) { const a = []; for (let i = D.fs[r]; i < D.fs[r + 1]; i++) a.push([D.fx[2 * i] / 20, D.fx[2 * i + 1] / 20]); const q = ringArea(a); area += q; a.forEach((p, i) => { const u = a[(i + 1) % a.length]; per += Math.hypot(p[0] - u[0], p[1] - u[1]); }); if (q > 0) rs.push([a]); else if (rs.length) rs[rs.length - 1].push(a); }
  if (!rs.length) return; const [wall, roof] = skin(b, area), u = D.use[b], works = u >= 210 && u < 224;
  P.life = [D.birth[b], D.death[b], D.flag[b] & 2 ? 1 : 0, 0];
  const c0 = rs[0][0].reduce((s, p) => [s[0] + p[0] / rs[0][0].length, s[1] + p[1] / rs[0][0].length], [0, 0]), gx = cx + c0[0], gy = cy + c0[1];
  const h = D.h[b] / 10, m = D.h5[b] / 10, code = D.rf[b], slope = (h - m) / .4, flat = slope < 1.6 || code === 1 || code === 20 || m < 1.5, bw = 2 * area / per, rise = clamp(slope, 0, Math.min(9, bw * 1.1, Math.max(1.6, m * .75))), eave = flat ? h : Math.max(2.1, m - rise * .5), fl = D.fl[b] || Math.max(1, Math.round(m / 3.3)), sh = clamp(eave / Math.max(1, Math.min(fl, Math.round(eave / 2.4))), 2.5, 6.5), st = area < 45 && !(D.flag[b] & 4) || eave < 2.2 ? 0 : works ? 2 : 1, f = [Math.round(sh * 10), st, seed(b), Math.min(255, Math.round((eave + .4) * 2))];
  if (works && area > 500 && seed(b) % 3 === 0) { const t = 24 + seed(b) % 14; P.loft(around(...c0, 1.9, 8), 0, around(...c0, 1.2, 8), t, W.red[1]); stacks.push([gx, gy, t, D.birth[b], 1]); }
  if (D.mi[b] >= 0) { const k = D.mi[b], v0 = D.mo[2 * k] * 3, t0 = D.mo[2 * k + 1] * 3, t1 = D.mo[2 * k + 3] * 3, V = D.mv; P.room(t1 - t0, t1 - t0);
    for (let i = t0; i < t1; i += 3) { const a = v0 + D.mt[i] * 3, d = v0 + D.mt[i + 1] * 3, e = v0 + D.mt[i + 2] * 3, ux = V[d] - V[a], uy = V[d + 1] - V[a + 1], uz = V[d + 2] - V[a + 2], wx = V[e] - V[a], wy = V[e + 1] - V[a + 1], wz = V[e + 2] - V[a + 2]; let nx = uy * wz - uz * wy, ny = uz * wx - ux * wz, nz = ux * wy - uy * wx; const L = Math.hypot(nx, ny, nz) || 1, s = P.n, hi = Math.min(V[a + 2], V[d + 2], V[e + 2]) / 20 > 34, col = nz / L > .3 ? roof : hi ? R.copper[0] : wall; nx *= 127 / L; ny *= 127 / L; nz *= 127 / L; for (const q of [a, d, e]) P.v(V[q], V[q + 2], -V[q + 1], nx, nz, -ny, col, f); P.tri(s, s + 1, s + 2); } return; }
  for (const q of rs) if (flat) P.block(q, 0, h, wall, roof, f); else pitched(P, q, eave, rise, bw, wall, roof, f);
}
for (let c = 0; c < C.ch.length; c++) {
  const P = new Pile(20000), cx = C.x0 + (C.ch[c][0] + .5) * C.cs, cy = C.y0 + (C.ch[c][1] + .5) * C.cs;
  for (let b = C.st[c]; b < C.st[c + 1]; b++) { const a = D.fs[D.fr[b]], gx = cx + D.fx[2 * a] / 20, gy = cy + D.fx[2 * a + 1] / 20; if (Math.hypot(gx - 2637, gy - 1861) < 32 && D.birth[b] > 1890) continue; house(P, b, cx, cy); }
  P.mesh(cx, cy); bar(62 + 30 * (c + 1) / C.ch.length); if (c % 3 === 0) await sleep();
}

/* ---------- towers the roof model left out ---------- */
{
  const P = new Pile(), [ox, oy] = [2300, 1100], stone = W.conc[2], brick = W.red[1], cu = R.copper, gold = hex('#d9a93a');
  const tower = (x, y, half, z0, z1, top, col, roof, life, a = .785, n = 4) => { x -= ox; y -= oy; P.life = life; const q = around(x, y, half * (n === 4 ? 1.414 : 1), n, a); P.walls(q, z0, z1, col, [35, n === 4 ? 1 : 0, 7, Math.min(255, z1 * 2)]); const w = q.map(p => [x + (p[0] - x) * 1.12, y + (p[1] - y) * 1.12]); P.loft(w, z1, around(x, y, half * .55, n, a), z1 + (top - z1) * .22, roof); P.loft(around(x, y, half * .5, n, a), z1 + (top - z1) * .22, around(x, y, .12, n, a), top, roof); };
  const A = [1700, 9999, 0, 0];
  { const x = 2984 - ox, y = 543 - oy; P.life = A; P.walls(around(x, y, 7.4, 4, .6), 0, 44, brick, [45, 1, 3, 88]); // Vor Frelsers Kirke and its outside staircase
    let r = 5.6, z = 44; for (let i = 0; i < 22; i++) { const r2 = r * .9, a = i * .28; P.loft(around(x, y, r * 1.18, 8, a), z, around(x, y, r * 1.18, 8, a), z + .5, gold); P.loft(around(x, y, r, 8, a), z + .5, around(x, y, r2, 8, a), z + 2, i % 2 ? hex('#3b3a38') : hex('#4a4845')); r = r2; z += 1.95; } P.loft(around(x, y, 1.1, 6), z, around(x, y, .1, 6), z + 3.4, gold); }
  { const x = 2343 - ox, y = 790 - oy; P.life = A; P.walls(around(x, y, 4.6, 4, .6), 16, 31, brick, [0, 0, 0, 0]); let r = 3, z = 31; for (let i = 0; i < 18; i++) { const a = i * .42; P.loft(around(x, y, r, 4, a), z, around(x, y, r * .88, 4, a + .42), z + 1.4, cu[i % 2]); r *= .88; z += 1.4; } } // Børsen
  tower(1474, 1247, 4.6, 0, 42, 78, brick, cu[0], A); tower(2150, 1126, 5.2, 0, 42, 46, brick, R.slate[0], [1700, 1908, 0, 0]); tower(2150, 1126, 5.2, 0, 44, 90, brick, cu[0], [1909, 9999, 0, 0]);
  tower(2561, 482, 4.4, 0, 36, 68, stone, cu[1], A); tower(2300, 918, 2.4, 20, 27, 42, brick, cu[0], A); tower(866, 283, 3.4, 0, 30, 52, brick, cu[0], [1909, 9999, 0, 0]); tower(1890, 2651, 4, 0, 32, 54, brick, cu[1], [1912, 9999, 0, 0]); tower(3686, -317, 3, 0, 24, 42, brick, R.slate[0], [1899, 9999, 0, 0]);
  { const x = 2637 - ox, y = 1861 - oy; P.life = [1894, 9999, 0, 0]; P.block([around(x, y, 25, 12)], 0, 19, stone, stone, [60, 1, 5, 38]); P.walls(around(x, y, 17, 24), 19, 38, stone, [90, 1, 9, 76]); P.cap([around(x, y, 17.5, 24)], 38, stone); let r = 16.4, z = 38; for (let i = 1; i <= 8; i++) { const t = i / 8 * 1.45, r2 = 16.4 * Math.cos(t), z2 = 38 + 20 * Math.sin(t); P.loft(around(x, y, r, 24), z, around(x, y, r2, 24), z2, cu[0]); r = r2; z = z2; } P.walls(around(x, y, 2.6, 8), z, z + 8, stone); P.loft(around(x, y, 3, 8), z + 8, around(x, y, .1, 8), z + 20, gold); } // Marmorkirken
  P.mesh(ox, oy);
}

/* ---------- ground, moat, earthworks, sky ---------- */
const tex = (b, srgb) => { const t = new T3.Texture(b); t.flipY = false; if (srgb) t.colorSpace = T3.SRGBColorSpace; t.anisotropy = 8; t.wrapS = t.wrapT = T3.ClampToEdgeWrapping; t.needsUpdate = true; return t; };
const NOISE = `float hh(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); } float ns(vec2 p){ vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(hh(i), hh(i + vec2(1, 0)), f.x), mix(hh(i + vec2(0, 1)), hh(i + vec2(1, 1)), f.x), f.y); }`;
const WATER = `
  float wet = smoothstep(.03, .085, c.b - c.r);
  if (wet > .01) { vec2 w = vW.xz; float fade = 1. - smoothstep(600., 3500., length(vW - cameraPosition)); vec3 n = normalize(vec3((ns(w * .16 + uT * .5) - ns(w * .16 + vec2(4.1, 0.) + uT * .4)) * .22 * fade + .0001, 1., (ns(w.yx * .19 - uT * .45) - ns(w.yx * .19 + vec2(3.3, 0.) - uT * .5)) * .22 * fade));
    vec3 v = normalize(cameraPosition - vW), r = reflect(-v, n); float fr = .04 + .8 * pow(1. - max(v.y, 0.), 4.); float gl = min(pow(max(dot(r, uSun), 0.), 160.) * .9, .55) * fade;
    wetAdd = wet * (mix(uLow, uTop, clamp(r.y * 1.4, 0., 1.)) * fr + uSunC * gl); c = mix(c, c * (1. - fr), wet); }`;
function sheet(maps, x0, y0, sz, order, far) {
  const g = new T3.PlaneGeometry(1, 1); g.rotateX(-Math.PI / 2); const m = new T3.MeshLambertMaterial({map: maps[0], depthWrite: !far}); m.customProgramCacheKey = () => far ? 'far' : 'near';
  m.onBeforeCompile = s => { Object.assign(s.uniforms, U, {uTown: {value: maps[1]}, uMask: {value: maps[2]}});
    s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vW;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvW = (modelMatrix * vec4(position, 1.)).xyz;');
    s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>\nvarying vec3 vW; uniform float uT, uY, uF; uniform vec3 uSun, uSunC, uTop, uLow; uniform sampler2D uTown, uMask; vec3 wetAdd = vec3(0.);\n${NOISE}`).replace('#include <map_fragment>', (far ? `vec2 q = (vW.xz + 10000.) / 20000.; vec3 c = texture2D(map, clamp(q, .002, .998)).rgb; if (max(abs(vW.x), abs(vW.z)) < 3399.5) discard;` : `
  vec2 q = vMapUv; q.y = 1. - q.y; vec3 c = texture2D(map, q).rgb, k = texture2D(uMask, q).rgb; float yr = 1740. + k.r * 255.;
  float t = smoothstep(-2., 2., uY - yr) * step(yr, 1990.) * (1. - smoothstep(.15, .6, k.g * uF)); vec3 tw = texture2D(uTown, q).rgb; tw *= .9 + .2 * ns(vW.xz * .8); c *= .92 + .16 * ns(vW.xz * .35);
  c = mix(c, tw, t); c = mix(c, vec3(.1, .2, .19), smoothstep(.3, .7, k.b) * smoothstep(.3, .9, uF));`) + WATER + '\n  diffuseColor.rgb = c;').replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\ntotalEmissiveRadiance += wetAdd;'); };
  const o = new T3.Mesh(g, m); o.scale.set(sz, 1, sz); o.position.set(x0 + (far ? 0 : sz / 2) - (far ? 0 : OX), 0, far ? 0 : OY - y0 - sz / 2); o.renderOrder = order; o.receiveShadow = !far; scene.add(o); return o;
}
sheet([tex(pics[3], true)], 0, 0, 44000, -30, true);
sheet([tex(pics[0], true), tex(pics[1], true), tex(pics[2])], C.x0, C.y0, C.sz, -20, false);
function earth(v, t) { const g = new T3.BufferGeometry(), n = v.length / 3, p = new Float32Array(v.length), c = new Float32Array(v.length); for (let i = 0; i < n; i++) { p[3 * i] = v[3 * i] / 8; p[3 * i + 1] = v[3 * i + 2] / 100 - .05; p[3 * i + 2] = -v[3 * i + 1] / 8; const top = clamp(v[3 * i + 2] / 800, 0, 1), k = .85 + .3 * ((Math.sin(i * 12.9) * 43758.5) % 1 + 1) % 1 * .5; c[3 * i] = mix(.2, .3, top) * k; c[3 * i + 1] = mix(.27, .36, top) * k; c[3 * i + 2] = mix(.1, .14, top) * k; } g.setAttribute('position', new T3.BufferAttribute(p, 3)); g.setAttribute('color', new T3.BufferAttribute(c, 3)); g.setIndex(new T3.BufferAttribute(t, 1)); g.computeVertexNormals(); const m = new T3.Mesh(g, new T3.MeshLambertMaterial({vertexColors: true})); m.castShadow = m.receiveShadow = true; scene.add(m); return m; }
const walls = earth(D.ev, D.et); earth(D.cv, D.ct);
const dome = new T3.Mesh(new T3.SphereGeometry(1, 32, 20), new T3.ShaderMaterial({uniforms: {...U}, side: T3.BackSide, depthWrite: false, depthTest: false, fog: false, vertexShader: 'varying vec3 d; void main(){ d = position; gl_Position = projectionMatrix * vec4(mat3(viewMatrix) * position * 100., 1.); }', fragmentShader: `varying vec3 d; uniform vec3 uTop, uLow, uSun, uSunC; uniform float uT, uN; ${NOISE}
  void main(){ vec3 v = normalize(d); float h = max(v.y, 0.); vec3 c = mix(uLow, uTop, pow(smoothstep(0., .42, h), .7)); float s = max(dot(v, uSun), 0.); c += uSunC * (pow(s, 900.) * 3. * (1. - uN) + pow(s, 9.) * .22);
  vec2 p = v.xz / (h + .16) * 1.5 + uT * .004; float n = ns(p) * .5 + ns(p * 2.3) * .28 + ns(p * 5.1) * .15 + ns(p * 11.) * .07; float cl = smoothstep(.5, .78, n) * smoothstep(.01, .12, h); c = mix(c, mix(uLow * 1.08 + uSunC * .12, vec3(.1, .12, .2), uN * .8), cl * .62);
  float st = step(.9975, hh(floor(v.xz / (h + .3) * 220.))) * uN * smoothstep(.1, .4, h); c += st * .7; gl_FragColor = vec4(c, 1.); #include <colorspace_fragment>
  }`.replace('#include <colorspace_fragment>', '\n#include <colorspace_fragment>\n')})); dome.frustumCulled = false; dome.renderOrder = -50; scene.add(dome);

/* ---------- trees ---------- */
{
  const crown = new T3.IcosahedronGeometry(1, phone ? 0 : 1), trunk = new T3.CylinderGeometry(.1, .14, 1, 5, 1, true).toNonIndexed(), p = [], n = [], c = [];
  for (const [g, f, top] of [[crown, y => .64 + y * .36, true], [trunk, y => (y + .5) * .4, false]]) { const a = g.attributes.position; for (let i = 0; i < a.count; i++) { const x = a.getX(i), y = a.getY(i), z = a.getZ(i), L = Math.hypot(x, top ? y : 0, z) || 1, w = top ? 1 + .06 * Math.sin(x * 7 + z * 5) * Math.cos(y * 6) : 1; p.push(x * w, f(y), z * w); n.push(x / L, top ? y / L : 0, z / L); const k = top ? .66 + .34 * (y + 1) / 2 : .5; c.push(k, k, k); } }
  const g = new T3.BufferGeometry(); g.setAttribute('position', new T3.Float32BufferAttribute(p, 3)); g.setAttribute('normal', new T3.Float32BufferAttribute(n, 3)); g.setAttribute('color', new T3.Float32BufferAttribute(c, 3));
  const N = D.tr.length / 7, im = new T3.InstancedMesh(g, living(new T3.MeshLambertMaterial({vertexColors: true})), N), mx = new T3.Matrix4(), life = new Float32Array(N * 4), gr = ['#77904f', '#85a05c', '#68854a', '#92a45e', '#728d55'].map(h => new T3.Color(h));
  for (let i = 0; i < N; i++) { const t = D.tr.subarray(7 * i, 7 * i + 7), h = t[2] / 10, r = t[3] / 10; mx.makeScale(r, h, r); mx.setPosition(t[0] / 8, t[6] === 2 ? 8.4 : 0, -t[1] / 8); im.setMatrixAt(i, mx); im.setColorAt(i, gr[i % 5]); life.set([t[4], t[5], t[6], 0], 4 * i); }
  g.setAttribute('life', new T3.InstancedBufferAttribute(life, 4)); im.customDepthMaterial = living(new T3.MeshDepthMaterial({depthPacking: T3.RGBADepthPacking})); im.castShadow = true; im.frustumCulled = false; scene.add(im);
}

/* ---------- windmills on the bastions ---------- */
const mills = [];
{
  const B = new Pile(), SA = new Pile(), N = [0, 0, 0, 0]; B.loft(around(0, 0, 4.8, 8), 0, around(0, 0, 2.9, 8), 13, hex('#54463a')); B.walls(around(0, 0, 5.4, 8), 3.4, 3.7, hex('#8d7c62')); B.loft(around(0, 0, 3.3, 8), 13, around(0, 0, .8, 8), 16.4, hex('#7a5a3c'));
  for (let i = 0; i < 4; i++) { const a = i * Math.PI / 2, c = Math.cos(a), s = Math.sin(a), q = (u, v) => [u * c - v * s, 0, u * s + v * c]; for (const sgn of [1, -1]) { const k = sgn > 0 ? [q(1.2, .1), q(10.5, .1), q(10.5, 1.9), q(1.2, 1.9)] : [q(1.2, 1.9), q(10.5, 1.9), q(10.5, .1), q(1.2, .1)]; SA.quad(...k, hex('#e9dfc6'), N); } SA.quad(q(0, -.15), q(10.8, -.15), q(10.8, .15), q(0, .15), hex('#5a4630'), N); }
  const bg = B.geo(), sg = SA.geo(); C.mills.forEach((m, i) => { if (i % 3 === 2) return; const g = new T3.Group(), b = new T3.Mesh(bg, mat), s = new T3.Mesh(sg, mat); b.customDepthMaterial = s.customDepthMaterial = shade; b.castShadow = s.castShadow = true; b.scale.setScalar(.05); s.scale.setScalar(.05); s.position.set(0, 14, 3.9); g.add(b, s); g.rotation.y = .5 + i * .13 - Math.PI / 2; g.position.set(m[0] - OX, 8.6, OY - m[1]); g.userData.s = s; scene.add(g); mills.push(g); });
}

/* ---------- smoke ---------- */
const puffTex = (() => { const c = document.createElement('canvas'); c.width = c.height = 64; const x = c.getContext('2d'), g = x.createRadialGradient(32, 32, 2, 32, 32, 31); g.addColorStop(0, 'rgba(255,255,255,.9)'); g.addColorStop(.5, 'rgba(255,255,255,.38)'); g.addColorStop(1, 'rgba(255,255,255,0)'); x.fillStyle = g; x.fillRect(0, 0, 64, 64); return new T3.CanvasTexture(c); })();
const smokeMat = new T3.ShaderMaterial({uniforms: {...U, map: {value: puffTex}, uH: {value: 800}}, transparent: true, depthWrite: false, vertexShader: `attribute vec4 a; attribute float birth; uniform float uT, uH, uY; varying float o; varying float g;
  void main(){ float t = fract(a.x + uT * .05 * a.y); vec3 p = position + vec3(t * 62. + sin(a.x * 40.) * 5. * t, 50. * t * (1.4 - t * .6), -t * 24. + cos(a.x * 50.) * 5. * t) * a.z; vec4 m = modelViewMatrix * vec4(p, 1.); gl_Position = projectionMatrix * m; gl_PointSize = min(260., (3. + 26. * t) * a.z * uH / -m.z); o = smoothstep(0., .06, t) * (1. - t) * (1. - t) * step(birth, uY) * a.w; g = .5 + .35 * t; if (o < .002) gl_Position = vec4(2., 2., 2., 1.); }`, fragmentShader: 'uniform sampler2D map; uniform vec3 uLow; uniform float uN; varying float o, g; void main(){ float k = texture2D(map, gl_PointCoord).a; gl_FragColor = vec4(mix(vec3(.2, .18, .17), uLow, g) * (1. - uN * .5), k * o * .75);\n#include <colorspace_fragment>\n}'});
function smoke(list, n = 16) { const p = [], a = [], b = []; for (const [x, y, z, yr, s] of list) for (let i = 0; i < n; i++) { p.push(x - OX, z, OY - y); a.push((i + (x % 7) / 7) / n, .9 + (y % 5) * .06, s, 1); b.push(yr); } const g = new T3.BufferGeometry(); g.setAttribute('position', new T3.Float32BufferAttribute(p, 3)); g.setAttribute('a', new T3.Float32BufferAttribute(a, 4)); g.setAttribute('birth', new T3.Float32BufferAttribute(b, 1)); const m = new T3.Points(g, smokeMat); m.frustumCulled = false; m.renderOrder = 40; scene.add(m); return m; }
smoke(stacks, 12);

/* ---------- factories ---------- */
const facs = C.sites.slice(0, 8).map(s => ({s, mesh: null, puff: null, key: ''}));
function works() {
  facs.forEach((o, i) => { // shipyards go to the site on the shore
    const f = S.fac[i], key = f ? f.join() : ''; if (key === o.key) return; o.key = key; for (const k of ['mesh', 'puff']) if (o[k]) { scene.remove(o[k]); o[k].geometry.dispose(); o[k] = null; } if (!f) return;
    const P = new Pile(2000), [x, y, a] = o.s, L = clamp(f[1], 1, 4), c = Math.cos(a), s = Math.sin(a), t = (u, v) => [u * c - v * s, u * s + v * c], red = W.red[(i * 2) % 5], N = [0, 0, 0, 0], chim = [];
    P.block([[t(-52, -40), t(52, -40), t(52, 40), t(-52, 40)]], 0, .12, hex('#8d8069'), hex('#9a8b72'), N);
    for (let k = 0; k < L + 1; k++) { const u0 = -46 + k * 23, v0 = -30, v1 = 14; for (let j = 0; j < 4; j++) { const p0 = v0 + j * 11, p1 = p0 + 11, A = t(u0, p0), B = t(u0 + 21, p0), E = t(u0 + 21, p1), F = t(u0, p1); P.walls([A, B, E, F], 0, 7.5, red, [75, 2, i * 9 + j, 15]); P.quad([...A, 7.5], [...B, 7.5], [...B, 12], [...A, 12], hex('#9fb0b0'), N); P.quad([...B, 12], [...A, 12], [...A, 7.5], [...B, 7.5], hex('#9fb0b0'), N); P.quad([...A, 12], [...B, 12], [...E, 7.5], [...F, 7.5], R.slate[j % 3], N); } }
    const off = [t(-46, 22), t(-14, 22), t(-14, 33), t(-46, 33)]; gable(P, off, 11, 5, W.red[(i + 2) % 5], R.tile[i % 5], [36, 1, i * 31, 23]);
    for (let k = 0; k < L; k++) { const q = t(2 + k * 15, 27), h = 34 + (k * 7 + i * 5) % 12; P.loft(around(...q, 2.5, 10), 0, around(...q, 1.5, 10), h, W.red[3]); P.walls(around(...q, 1.9, 10), h - 1.6, h, W.red[0]); chim.push([x + q[0], y + q[1], h, 1700, 1.5]); }
    o.mesh = P.mesh(x, y); o.puff = smoke(chim, 22); });
  dirty = true;
}

/* ---------- railway ---------- */
const LINES = [[[1215, 425], [1262, 235], [1215, -60], [1060, -290], [800, -450], [450, -590], [0, -700], [-350, -740], [-900, -735], [-1500, -735], [-3600, -700]], [[2440, 2735], [2640, 2850], [2780, 3050], [2765, 3500], [2660, 3950], [2500, 4450], [2150, 5100], [1500, 7000]]].map(l => new T3.CatmullRomCurve3(l.map(p => new T3.Vector3(p[0] - OX, 0, OY - p[1])), false, 'centripetal'));
const tracks = LINES.map((c, k) => {
  const g = new T3.Group(), n = 260, strip = (off, w, y, col) => { const p = [], ix = []; for (let i = 0; i <= n; i++) { const a = c.getPointAt(i / n), t = c.getTangentAt(i / n), nx = -t.z, nz = t.x; for (const s of [-1, 1]) p.push(a.x + nx * (off + s * w), y, a.z + nz * (off + s * w)); if (i < n) ix.push(2 * i, 2 * i + 1, 2 * i + 2, 2 * i + 1, 2 * i + 3, 2 * i + 2); } const q = new T3.BufferGeometry(); q.setAttribute('position', new T3.Float32BufferAttribute(p, 3)); q.setIndex(ix); q.computeVertexNormals(); const m = new T3.Mesh(q, new T3.MeshLambertMaterial({color: col, side: T3.DoubleSide})); m.receiveShadow = true; g.add(m); };
  for (const o of [-3, 3]) { strip(o, 2.3, .35, '#8a7a63'); strip(o - .75, .12, .55, '#4b4642'); strip(o + .75, .12, .55, '#4b4642'); }
  const P = new Pile(2000), a = c.getPointAt(0), t = c.getTangentAt(.004), x = a.x, y = -a.z, tx = t.x, ty = -t.z, q = (u, v) => [u * tx + v * ty, u * ty - v * tx]; gable(P, [q(-6, -17), q(92, -17), q(92, 17), q(-6, 17)], 9, 8, W.mid[2], R.slate[0], [90, 2, 3, 18]); P.block([[q(-16, -24), q(-6, -24), q(-6, 24), q(-16, 24)]], 0, 13, W.red[2], R.slate[1], [43, 1, 8, 26]); P.walls([q(-15, -3), q(-9, -3), q(-9, 3), q(-15, 3)], 13, 20, W.red[2], [0, 0, 0, 0]); P.loft([q(-15.4, -3.4), q(-8.6, -3.4), q(-8.6, 3.4), q(-15.4, 3.4)], 20, around(...q(-12, 0), .1, 4), 27, R.copper[0]);
  const m = P.mesh(a.x + OX, OY + y); scene.remove(m); m.position.sub(new T3.Vector3()); g.add(m); scene.add(g); return g;
});
const trains = [[0, 0, 1], [1, .1, 2], [0, .5, 3], [1, .55, 4], [0, .75, 5], [1, .8, 6]].map(([l, ph, lv]) => {
  const g = new T3.Group(), car = (len, h, col, top) => { const m = new T3.Group(), a = new T3.Mesh(new T3.BoxGeometry(2.9, h, len), new T3.MeshLambertMaterial({color: col})), b = new T3.Mesh(new T3.BoxGeometry(3.1, .35, len + .2), new T3.MeshLambertMaterial({color: top})); a.position.y = 1.2 + h / 2; b.position.y = 1.3 + h; a.castShadow = true; m.add(a, b); g.add(m); return m; };
  const e = new T3.Group(), dk = new T3.MeshLambertMaterial({color: '#23302a'}), br = new T3.MeshLambertMaterial({color: '#8c2f1e'}), bo = new T3.Mesh(new T3.CylinderGeometry(1.15, 1.15, 7, 12), dk); bo.rotation.x = Math.PI / 2; bo.position.set(0, 2.9, 1.5); const ca = new T3.Mesh(new T3.BoxGeometry(2.8, 3.2, 2.6), dk); ca.position.set(0, 2.9, -3); const ch = new T3.Mesh(new T3.CylinderGeometry(.5, .35, 2.2, 10), dk); ch.position.set(0, 4.9, 4); const fr = new T3.Mesh(new T3.BoxGeometry(2.6, .8, 10), br); fr.position.y = 1.2; e.add(bo, ca, ch, fr); g.add(e);
  const cars = [e, ...['#6b2a1f', '#5a4a2a', '#6b2a1f', '#2f4a3c', '#6b2a1f', '#5a4a2a'].map(c => car(9.5, 2.6, c, '#37312b'))]; scene.add(g);
  const pg = new T3.BufferGeometry(); pg.setAttribute('position', new T3.BufferAttribute(new Float32Array(14 * 3), 3)); const pf = new T3.Points(pg, new T3.PointsMaterial({map: puffTex, size: 9, transparent: true, depthWrite: false, opacity: .55, color: '#f2ece0'})); pf.frustumCulled = false; pf.renderOrder = 41; scene.add(pf); return {l, ph, lv, g, cars, pf};
});

/* ---------- ships ---------- */
const sail = (() => { const P = new Pile(3000), hull = [[0, 17], [-2.6, 11], [-3.6, 3], [-3.4, -9], [-2.4, -15], [2.4, -15], [3.4, -9], [3.6, 3], [2.6, 11]], low = hull.map(p => [p[0] * .7, p[1] * .9]), dk = hex('#3a2c20'), cv = hex('#efe6cd'), N = [0, 0, 0, 0]; P.loft(low, -.3, hull, 3.6, dk); P.loft(hull.map(p => [p[0] * 1.01, p[1] * 1.01]), 2.3, hull.map(p => [p[0] * 1.01, p[1] * 1.01]), 3, hex('#d8c793')); P.cap([hull], 3.3, hex('#a98a5c'));
  for (const [y, h] of [[9, 23], [0, 27], [-9.5, 20]]) { P.loft(around(0, y, .35, 5), 3, around(0, y, .12, 5), h, hex('#6d4f30')); for (const [z0, z1, w0, w1] of [[h * .24, h * .5, 5.6, 4.6], [h * .53, h * .74, 4.4, 3.3], [h * .77, h * .93, 3.1, 2.1]]) { const a = [-w0, y + .7, z0], b = [w0, y + .7, z0], c = [w1, y + .4, z1], d = [-w1, y + .4, z1]; P.quad(a, b, c, d, cv, N); P.quad(b, a, d, c, cv, N); } } P.quad([0, 16, 4], [0, 24, 6], [0, 10, 19], [0, 10, 19], cv, N); return P.geo(); })();
const bare = (() => { const P = new Pile(2000), hull = [[0, 17], [-2.6, 11], [-3.6, 3], [-3.4, -9], [-2.4, -15], [2.4, -15], [3.4, -9], [3.6, 3], [2.6, 11]], low = hull.map(p => [p[0] * .7, p[1] * .9]); P.loft(low, -.3, hull, 3.6, hex('#2e2620')); P.loft(hull.map(p => [p[0] * 1.01, p[1] * 1.01]), 2.2, hull.map(p => [p[0] * 1.01, p[1] * 1.01]), 3, hex('#e9dcb4')); P.cap([hull], 3.3, hex('#a98a5c')); for (const [y, h] of [[9, 23], [0, 27], [-9.5, 20]]) { P.loft(around(0, y, .35, 5), 3, around(0, y, .12, 5), h, hex('#6d4f30')); for (const k of [.35, .6, .8]) { const w = 5.6 * (1.2 - k); P.quad([-w, y + .3, h * k], [w, y + .3, h * k], [w, y + .3, h * k + .35], [-w, y + .3, h * k + .35], hex('#6d4f30')); P.quad([w, y + .2, h * k], [-w, y + .2, h * k], [-w, y + .2, h * k + .35], [w, y + .2, h * k + .35], hex('#6d4f30')); } } return P.geo(); })();
const steamer = (() => { const P = new Pile(2000), hull = [[0, 24], [-2.8, 16], [-4, 5], [-4, -12], [-2.6, -20], [2.6, -20], [4, -12], [4, 5], [2.8, 16]], low = hull.map(p => [p[0] * .8, p[1] * .95]); P.loft(low, -.3, hull, 4.2, hex('#2b2a2b')); P.loft(hull.map(p => [p[0] * 1.01, p[1] * 1.01]), 3.2, hull.map(p => [p[0] * 1.01, p[1] * 1.01]), 4.2, hex('#8c2f1e')); P.cap([hull], 4, hex('#97805a')); P.block([[[-2.6, -8], [2.6, -8], [2.6, 7], [-2.6, 7]]], 4, 7.4, hex('#e6dcc4'), hex('#b9a982'), [30, 1, 4, 15]); P.loft(around(0, 0, 1.5, 10), 7, around(0, -.4, 1.4, 10), 14.5, hex('#1f1d1c')); P.walls(around(0, -.2, 1.55, 10), 11, 12.6, hex('#9c2a1a')); for (const y of [13, -13]) P.loft(around(0, y, .25, 5), 4, around(0, y, .1, 5), 17, hex('#6d4f30')); return P.geo(); })();
const QUAY = [[2405, 560, .75], [2470, 650, .75], [2590, 800, .78], [2760, 960, .8], [2830, 1010, 3.9], [2990, 1180, .55], [3085, 1330, .45], [3130, 1470, .4], [3175, 1640, .3], [3210, 1820, .25], [3250, 2020, 3.3], [3290, 2240, .15], [2540, 745, 3.9], [2335, 470, .75], [2690, 895, 3.9], [3160, 1560, 3.5], [2230, 330, .75], [3330, 2420, .1]], NAVY = [[3852, 1690, .06], [3868, 1560, .02], [3850, 1610, 3.2], [3872, 1450, .05], [3850, 1380, 3.1], [3868, 1300, .1], [3842, 1180, 3.3], [3800, 1060, .5], [3480, 2250, .1], [3520, 2400, .1], [3470, 2520, .2], [3560, 2620, 0]];
const SEA = new T3.CatmullRomCurve3([[1500, -1500], [1560, -700], [1780, -200], [2010, 90], [2340, 450], [2700, 860], [3040, 1180], [3290, 1760], [3430, 2440], [3560, 3200], [4000, 4200], [5600, 5600], [8200, 7600]].map(p => new T3.Vector3(p[0] - OX, 0, OY - p[1])), false, 'centripetal');
const ship = (geo, n) => { const m = new T3.InstancedMesh(geo, mat, n); m.customDepthMaterial = shade; m.castShadow = true; m.frustumCulled = false; scene.add(m); return m; }, fleet = {sail: ship(sail, 24), bare: ship(bare, 48), steam: ship(steamer, 48)}; let berths = [], shipPuff = null;
function harbour() {
  const y = yearOf(S.pop), q = clamp(Math.round(5 + (S.pop - 80000) / 42000), 4, QUAY.length); berths = []; const steamy = i => (i * 7 % 10) / 10 < clamp((y - 1862) / 42, 0, .94);
  QUAY.slice(0, q).forEach((p, i) => berths.push([...p, steamy(i) ? 'steam' : 'bare', 1])); NAVY.slice(0, S.nav * 2).forEach((p, i) => berths.push([...p, steamy(i + 3) ? 'steam' : 'bare', 1.45]));
  if (shipPuff) { scene.remove(shipPuff); shipPuff.geometry.dispose(); } const s = berths.filter((b, i) => b[3] === 'steam' && i % 2); shipPuff = smoke(s.map(b => [b[0], b[1], 15 * b[4], 1700, .5]), 9); dirty = true;
}
const M4 = new T3.Matrix4(), QT = new T3.Quaternion(), V1 = new T3.Vector3(), V2 = new T3.Vector3(), UP = new T3.Vector3(0, 1, 0), EU = new T3.Euler();
function sailAll(t) {
  const n = {sail: 0, bare: 0, steam: 0}, put = (k, x, z, h, s, i) => { EU.set(Math.sin(t * .7 + i) * .012, h, Math.sin(t * .9 + i * 2) * .02, 'YXZ'); M4.compose(V1.set(x, Math.sin(t * .8 + i) * .12, z), QT.setFromEuler(EU), V2.setScalar(s * .05)); fleet[k].setMatrixAt(n[k]++, M4); };
  berths.forEach((b, i) => put(b[3], b[0] - OX, OY - b[1], Math.PI - b[2] , b[4], i)); const y = yearOf(S.pop), c = clamp(Math.round(2 + S.pop / 90000), 2, 8);
  for (let i = 0; i < c; i++) { let u = (i / c + t * .0011 * (1 + i % 3 * .12)) % 1; const back = i % 2; if (back) u = 1 - u; const p = SEA.getPointAt(u), d = SEA.getTangentAt(u), st = (i * 3 % 8) / 8 < clamp((y - 1858) / 45, 0, .95), o = back ? 20 : -20; put(st ? 'steam' : 'sail', p.x - d.z * o, p.z + d.x * o, Math.atan2(d.x, d.z) + (back ? 0 : Math.PI), 1.15, i + 50); }
  for (const k in fleet) { fleet[k].count = n[k]; fleet[k].instanceMatrix.needsUpdate = true; }
}
for (const g of [sail, bare, steamer]) { /* hulls were drawn pointing north; the meshes point along -z already */ }

/* ---------- names ---------- */
const TAGS = [['Vor Frelsers Kirke', 2984, 543, 92], ['Børsen', 2343, 790, 58], ['Christiansborg', 2003, 778, 40], ['Rosenborg', 1873, 1900, 46], ['Rundetårn', 1793, 1413, 45], ['Kastellet', 2860, 2600, 22], ['Amalienborg', 2790, 1770, 30], ['Holmen', 3700, 1500, 24], ['Vor Frue Kirke', 1621, 1187, 62], ['Christianshavn', 2700, 420, 30], ['Marmorkirken', 2637, 1861, 82, 1894], ['City Hall', 1490, 737, 100, 1905, 1], ['Tivoli', 1420, 480, 20, 1870, 1], ['Nørrebro', 420, 2150, 30, 1868], ['Vesterbro', 420, 60, 30, 1872], ['Østerbro', 1950, 3500, 30, 1888], ['Frederiksberg', -500, 620, 30, 1868], ['The lakes', 700, 1500, 8], ['Ramparts', 1700, 1985, 20, 0, 2]].map(([t, x, y, z, yr = 0, k = 0]) => ({t, p: new T3.Vector3(x - OX, z, OY - y), yr, k}));
const tagBox = $('tags'), pool = [];
function tags(w, h) {
  const list = S.names && !walk.on ? [...facs.map((o, i) => S.fac[i] && {t: S.fac[i][0], p: V3(o.s[0], o.s[1], 50), yr: 0, k: 0, f: 1}), S.rail > 0 && {t: 'Railway station', p: V3(1230, 400, 30), yr: 0, k: 0, f: 1}, ...TAGS].filter(Boolean) : [], used = []; let n = 0;
  for (const o of list) { if (o.yr > U.uY.value || (o.k === 1 && U.uF.value > .5) || (o.k === 2 && U.uF.value < .5)) continue; V1.copy(o.p); const d = V1.distanceTo(cam.position); if (d > (o.f ? 2600 : 3000) || d < 40) continue; V1.project(cam); if (V1.z > 1 || Math.abs(V1.x) > 1 || Math.abs(V1.y) > 1) continue; const x = (V1.x + 1) / 2 * w, y = (1 - V1.y) / 2 * h, hw = o.t.length * 4 + 10; if (used.some(u => Math.abs(u[0] - x) < u[2] + hw && Math.abs(u[1] - y) < 24)) continue; used.push([x, y, hw]); let e = pool[n]; if (!e) { e = pool[n] = document.createElement('span'); tagBox.append(e); } n++; if (e.textContent !== o.t) e.textContent = o.t; e.className = o.f ? 'f' : ''; e.hidden = false; e.style.transform = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px) translate(-50%,-100%)`; }
  for (let i = n; i < pool.length; i++) pool[i].hidden = true;
}
const V3 = (x, y, z) => new T3.Vector3(x - OX, z, OY - y);

/* ---------- time of day ---------- */
const SKY = [ // sun direction (east, up, north), sun, strength, sky light, ground light, strength, top, horizon, night
  {d: [.78, .36, -.42], c: '#ffdcae', i: 3.1, a: '#cfdfee', b: '#a98e66', h: 1.5, t: '#5b94c4', l: '#e9dfca', n: 0},
  {d: [.25, .88, -.5], c: '#fff3dd', i: 3, a: '#dbe8f3', b: '#b39f7c', h: 1.5, t: '#4b87bd', l: '#cfdde2', n: 0},
  {d: [-.9, .16, .1], c: '#ff9c52', i: 3, a: '#b9a9c4', b: '#8b6a58', h: 1.05, t: '#4f5b8e', l: '#f2ad76', n: .55},
  {d: [-.45, .55, -.5], c: '#9db4e6', i: .75, a: '#5a6c9c', b: '#2c2b38', h: .62, t: '#0b1330', l: '#27345a', n: 1}
].map(s => ({d: new T3.Vector3(s.d[0], s.d[1], -s.d[2]).normalize(), c: new T3.Color(s.c), i: s.i, a: new T3.Color(s.a), b: new T3.Color(s.b), h: s.h, t: new T3.Color(s.t), l: new T3.Color(s.l), n: s.n}));
const now = {...SKY[0], d: SKY[0].d.clone(), c: SKY[0].c.clone(), a: SKY[0].a.clone(), b: SKY[0].b.clone(), t: SKY[0].t.clone(), l: SKY[0].l.clone()};
function light(k) { const s = SKY[S.sky]; now.d.lerp(s.d, k).normalize(); for (const q of ['c', 'a', 'b', 't', 'l']) now[q].lerp(s[q], k); for (const q of ['i', 'h', 'n']) now[q] = mix(now[q], s[q], k); SUN.copy(now.d); sun.color.copy(now.c); sun.intensity = now.i; hemi.color.copy(now.a); hemi.groundColor.copy(now.b); hemi.intensity = now.h; U.uTop.value.copy(now.t); U.uLow.value.copy(now.l); U.uSunC.value.copy(now.c).multiplyScalar(now.i / 3); U.uN.value = now.n; scene.fog.color.copy(now.l); }

/* ---------- camera ---------- */
const cur = {x: 1500, y: 900, d: 3600, a: 1.1, p: .5}, aim = {x: 2150, y: 1130, d: phone ? 1900 : 1500, a: .95, p: .36}, walk = {on: false, x: 0, y: 0, a: 0, p: .05}, keys = new Set(); let idle = true, dirty = true;
function place(dt) {
  const K = k => keys.has(k) ? 1 : 0;
  if (walk.on) { const f = K('w') + K('arrowup') - K('s') - K('arrowdown'), r = K('d') - K('a'), t = K('e') + K('arrowright') - K('q') - K('arrowleft'), v = (K('shift') ? 30 : 11) * dt; walk.a += t * dt * 1.3; walk.x += (Math.sin(walk.a) * f + Math.cos(walk.a) * r) * v; walk.y += (Math.cos(walk.a) * f - Math.sin(walk.a) * r) * v; cam.fov = 62; cam.near = .4; cam.far = 14000; cam.position.set(walk.x - OX, 1.9, OY - walk.y); cam.lookAt(cam.position.x + Math.sin(walk.a) * Math.cos(walk.p), 1.9 + Math.sin(walk.p), cam.position.z - Math.cos(walk.a) * Math.cos(walk.p)); cur.x = aim.x = walk.x; cur.y = aim.y = walk.y; cur.d = 320; }
  else { const v = aim.d * .8 * dt * (K('shift') ? 2 : 1), fx = K('d') + K('arrowright') - K('a') - K('arrowleft'), fy = K('w') + K('arrowup') - K('s') - K('arrowdown'), t = K('e') - K('q'), z = K('-') - K('+') - K('='); if (fx || fy || t || z) idle = false; if (idle && !calm) aim.a += dt * .022; aim.x += (Math.cos(aim.a) * fx + Math.sin(aim.a) * fy) * v; aim.y += (Math.cos(aim.a) * fy - Math.sin(aim.a) * fx) * v; aim.a += t * dt * 1.1; aim.d *= 1 + z * dt;
    aim.x = clamp(aim.x, C.x0 + 300, C.x0 + C.sz - 300); aim.y = clamp(aim.y, C.y0 + 300, C.y0 + C.sz - 300); aim.d = clamp(aim.d, 70, 5200); aim.p = clamp(aim.p, .07, 1.45); const k = calm ? 1 : 1 - Math.exp(-dt * 4.5); for (const q of ['x', 'y', 'd', 'a', 'p']) cur[q] += (aim[q] - cur[q]) * k;
    const c = Math.cos(cur.p) * cur.d, h = Math.max(6, Math.sin(cur.p) * cur.d); cam.fov = 42; cam.near = clamp(cur.d * .015, .8, 40); cam.far = 26000; cam.position.set(cur.x - Math.sin(cur.a) * c - OX, h, OY - cur.y + Math.cos(cur.a) * c); cam.lookAt(cur.x - OX, Math.min(14, h * .4), OY - cur.y); }
  scene.fog.near = clamp(cur.d * .9, 700, 4500); scene.fog.far = clamp(cur.d * 2 + 6000, 6000, 14000);
}
const pts = new Map(); let pin = null;
const stop = () => { idle = false; $('hint').classList.add('off'); };
canvas.addEventListener('pointerdown', e => { canvas.setPointerCapture(e.pointerId); pts.set(e.pointerId, [e.clientX, e.clientY, e.button]); pin = null; stop(); if (play) halt(); });
canvas.addEventListener('pointermove', e => { const p = pts.get(e.pointerId); if (!p) return; const dx = e.clientX - p[0], dy = e.clientY - p[1]; p[0] = e.clientX; p[1] = e.clientY;
  if (pts.size === 2) { const [a, b] = [...pts.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]), g = Math.atan2(b[1] - a[1], b[0] - a[0]), my = (a[1] + b[1]) / 2; if (pin) { aim.d *= pin.d / d; let t = g - pin.g; if (t > Math.PI) t -= 2 * Math.PI; if (t < -Math.PI) t += 2 * Math.PI; aim.a -= t; aim.p += (my - pin.my) * .004; } pin = {d, g, my}; return; }
  if (walk.on) { walk.a -= dx * .004; walk.p = clamp(walk.p + dy * .003, -.5, 1.2); return; } if (p[2] === 2 || e.shiftKey || e.ctrlKey) { aim.a += dx * .005; aim.p += dy * .004; return; }
  const s = cur.d * 2 * Math.tan(.3665) / canvas.clientHeight, u = -dx * s, v = dy * s / Math.max(.35, Math.sin(cur.p)); aim.x += Math.cos(aim.a) * u + Math.sin(aim.a) * v; aim.y += Math.cos(aim.a) * v - Math.sin(aim.a) * u; });
for (const t of ['pointerup', 'pointercancel']) canvas.addEventListener(t, e => { pts.delete(e.pointerId); pin = null; });
canvas.addEventListener('contextmenu', e => e.preventDefault()); canvas.addEventListener('wheel', e => { e.preventDefault(); stop(); aim.d *= Math.exp(clamp(e.deltaY, -240, 240) * .0011); }, {passive: false});
addEventListener('keydown', e => { if (/INPUT|TEXTAREA/.test(e.target.tagName) && e.key.startsWith('Arrow')) return; if (e.ctrlKey || e.metaKey || e.altKey) return; keys.add(e.key.toLowerCase()); if ('wasdqe'.includes(e.key.toLowerCase())) stop(); }); addEventListener('keyup', e => keys.delete(e.key.toLowerCase())); addEventListener('blur', () => keys.clear());
for (const b of $('pad').children) { b.addEventListener('pointerdown', e => { e.preventDefault(); keys.add(b.dataset.k); }); for (const t of ['pointerup', 'pointerleave', 'pointercancel']) b.addEventListener(t, () => keys.delete(b.dataset.k)); }

/* ---------- panel ---------- */
const press = (box, i, n) => [...$(box).children].forEach((b, k) => { if (k < (n ?? 99)) b.setAttribute('aria-pressed', k === i); });
let start = 0, yv = 1836, play = null;
function show() {
  $('pop').value = S.pop; $('o_pop').textContent = nf.format(S.pop >= 1e5 ? Math.round(S.pop / 1000) * 1000 : S.pop); $('fac').value = S.fac.length; $('o_fac').textContent = S.fac.length; $('rail').value = S.rail; $('o_rail').textContent = S.rail; $('nav').value = S.nav; $('o_nav').textContent = S.nav; $('fort').checked = S.fort > 0; press('starts', start);
  const y = Math.round(yearOf(S.pop)); $('say').textContent = play ? 'The real city’s growth, with its walls coming down after 1868.' : `${start >= 0 ? STARTS[start].name + ': ' : ''}${start >= 0 ? 'as' : 'As'} big as the real city was around ${y}${S.fort && y > 1885 ? ', but still squeezed behind its walls' : ''}.`;
}
const set = (o, s = -1) => { Object.assign(S, o); start = s; if ('fac' in o) works(); if ('pop' in o || 'nav' in o) harbour(); show(); dirty = true; };
const load = i => { halt(); const s = STARTS[i]; set({pop: s.pop, rail: s.rail, nav: s.nav, fort: s.fort, fac: s.fac.slice()}, i); };
[...$('starts').children].forEach((b, i) => b.onclick = () => load(i));
$('pop').oninput = e => { halt(); set({pop: +e.target.value}); }; $('rail').oninput = e => { halt(); set({rail: +e.target.value}); }; $('nav').oninput = e => { halt(); set({nav: +e.target.value}); }; $('fort').onchange = e => { halt(); set({fort: e.target.checked ? 1 : 0}); };
$('fac').oninput = e => { halt(); const n = +e.target.value, f = S.fac.slice(0, n); while (f.length < n) f.push([MORE.find(m => !f.some(q => q[0] === m)), 1 + f.length % 2]); set({fac: f}); };
[...$('sky').children].forEach((b, i) => b.onclick = () => { S.sky = i; press('sky', i); dirty = true; });
const SPOTS = [[2395, 1235, 4.2], [1665, 1060, .5], [2660, 1265, 5.2], [2380, 850, 4.3], [2790, 1775, 5.1], [2060, 1010, 3.5], [2700, 560, 1.7], [1960, 1830, 5.4], [3000, 480, .1]];
const views = $('view').children; views[0].onclick = () => { walk.on = false; aim.d = 900; cur.d = 340; aim.p = .38; aim.a = cur.a = walk.a; document.body.classList.remove('walk'); press('view', 0, 2); dirty = true; };
views[1].onclick = () => { if (walk.on) return; stop(); const s = SPOTS.slice().sort((a, b) => Math.hypot(a[0] - aim.x, a[1] - aim.y) - Math.hypot(b[0] - aim.x, b[1] - aim.y))[0]; Object.assign(walk, {on: true, x: s[0], y: s[1], a: s[2], p: .08}); document.body.classList.add('walk'); press('view', 1, 2); dirty = true; canvas.focus({preventScroll: true}); };
$('names').onclick = () => { S.names = !S.names; $('names').setAttribute('aria-pressed', S.names); };
$('fold').onclick = () => { const f = document.body.classList.toggle('folded'); $('fold').textContent = f ? 'Show' : 'Hide'; $('fold').setAttribute('aria-expanded', !f); $('panel').scrollTop = 0; size(); };
function halt() { if (!play) return; play = null; $('yr').hidden = true; $('grow').textContent = 'Watch 100 years go by'; show(); }
$('grow').onclick = () => { if (play) return halt(); S.fac = []; works(); play = {y: 1836}; start = -1; $('yr').hidden = false; $('grow').textContent = 'Stop'; if (walk.on) views[0].onclick(); Object.assign(aim, {x: 1750, y: 1250, d: phone ? 3600 : 2700, p: .52}); idle = true; };
function step(dt) {
  play.y += dt * (calm ? 4 : 2.6); const y = Math.min(1936, play.y), n = y < 1850 ? 0 : clamp(Math.floor((y - 1842) / 10), 0, 8); S.pop = Math.round(popOf(y)); S.fort = y < 1868 ? 1 : 0; S.rail = y < 1847 ? 0 : y < 1864 ? 1 : y < 1897 ? 2 : y < 1911 ? 4 : 5; S.nav = clamp(1 + Math.floor((y - 1836) / 18), 1, 6);
  if (S.fac.length !== n) { const f = S.fac.slice(0, n); while (f.length < n) f.push([MORE[f.length], 1 + f.length % 3]); S.fac = f; works(); } if (Math.floor(y / 4) !== play.h) { play.h = Math.floor(y / 4); harbour(); show(); } $('yr').textContent = Math.floor(y); dirty = true; if (play.y > 1940) halt();
}

/* ---------- go ---------- */
if (phone) $('hint').textContent = 'Drag to float, pinch to zoom, twist or slide two fingers to turn and tilt.';
let vw = 1, vh = 1;
function size() { // on a phone the view ends where the panel begins
  const small = innerWidth <= 700, folded = document.body.classList.contains('folded'); vw = innerWidth; vh = small ? Math.max(200, Math.round($('panel').getBoundingClientRect().top)) : innerHeight;
  canvas.style.height = vh + 'px'; ren.setSize(vw, vh, false); cam.aspect = vw / vh; cam.setViewOffset(vw, vh, small || folded ? 0 : -176, 0, vw, vh); smokeMat.uniforms.uH.value = vh * ren.getPixelRatio() / (2 * Math.tan(.3665)); dirty = true;
}
addEventListener('resize', size); size(); let pt = 0; const panelSize = new ResizeObserver(() => { const t = $('panel').offsetTop; if (innerWidth <= 700 && t !== pt) { pt = t; size(); } }); panelSize.observe($('panel'));
let last = performance.now(), T = 0, fr = 0, sx = 0, sy = 0, sd = 0, lk = 0;
function frame(t) {
  const dt = Math.min(.1, (t - last) / 1000); last = t; if (!calm || play) T += dt; fr++; U.uT.value = T; if (play) step(dt);
  const ty = yearOf(S.pop), g = calm ? 1 : 1 - Math.exp(-dt * 2.2), dy = ty - yv; yv += dy * g; U.uY.value = Math.abs(dy) < .05 ? ty : yv; const df = S.fort - U.uF.value; U.uF.value += df * g; if (Math.abs(df) < .004) U.uF.value = S.fort; if (Math.abs(dy) > .1 || Math.abs(df) > .01) lk = 20;
  walls.scale.y = Math.max(.001, U.uF.value); walls.visible = U.uF.value > .01; for (const m of mills) { m.visible = U.uF.value > .5; m.position.y = 8.6 * U.uF.value; m.userData.s.rotation.z = T * .7 + m.position.x; }
  const s0 = now.n + now.d.x; light(calm || fr < 3 ? 1 : 1 - Math.exp(-dt * 2.5)); if (Math.abs(now.n + now.d.x - s0) > .0005) lk = 6; place(dt); cam.updateProjectionMatrix(); cam.updateMatrixWorld(); dome.position.copy(cam.position);
  tracks[0].visible = S.rail > 0; tracks[1].visible = S.rail > 1;
  for (const r of trains) { r.g.visible = r.pf.visible = S.rail >= r.lv; if (!r.g.visible) continue; const c = LINES[r.l], L = c.getLength(), w = (r.ph * 2 + T * 15 / L) % 2, back = w > 1, off = back ? 3 : -3, at = d => { const u = clamp(d / L, 0, 1), p = c.getPointAt(u), q = c.getTangentAt(u); return [p.x - q.z * off, p.z + q.x * off, Math.atan2(q.x, q.z)]; }, h = (back ? 2 - w : w) * L, sg = back ? 1 : -1; r.cars.forEach((m, i) => { const [x, z, a] = at(h + sg * i * 10.4); m.position.set(x, .5, z); m.rotation.y = a + (back ? Math.PI : 0); }); const P = r.pf.geometry.attributes.position; for (let i = 0; i < 14; i++) { const j = i + (T * 2.4) % 1, [x, z] = at(h + sg * (j * 6.5 - 4)); P.setXYZ(i, x + j * .9, 7 + j * 1.5, z - j * .5); } P.needsUpdate = true; }
  sailAll(T);
  const R0 = clamp(cur.d * 1.15, 260, 3000); if (dirty || lk > 0 && fr % 2 === 0 || Math.hypot(cur.x - sx, cur.y - sy) > R0 * .08 || Math.abs(R0 - sd) > sd * .08) { sx = cur.x; sy = cur.y; sd = R0; dirty = false; const f = walk.on ? 0 : R0 * .25, cx = cur.x + Math.sin(cur.a) * f - OX, cz = OY - cur.y - Math.cos(cur.a) * f, px = 2 * R0 / sun.shadow.mapSize.x * 4; sun.target.position.set(Math.round(cx / px) * px, 0, Math.round(cz / px) * px); sun.position.copy(sun.target.position).addScaledVector(SUN, 4000); const c = sun.shadow.camera; c.left = c.bottom = -R0; c.right = c.top = R0; c.near = 200; c.far = 9000; c.updateProjectionMatrix(); sun.shadow.normalBias = clamp(R0 / 1400, .25, 2); ren.shadowMap.needsUpdate = true; } if (lk > 0) lk--;
  ren.render(scene, cam); tags(vw, vh); requestAnimationFrame(frame);
}
press('sky', 0); load(0); yv = yearOf(S.pop); U.uY.value = yv; light(1); window.CITY = {S, set, load, aim, cur, walk, idle: v => idle = v, ren};
bar(100); requestAnimationFrame(t => { last = t; frame(t); document.body.classList.add('ready'); setTimeout(() => $('load').remove(), 900); setTimeout(() => $('hint').classList.add('off'), 9000); });
})();
