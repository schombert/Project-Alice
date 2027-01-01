// Makes Copenhagen's town file from the browser prototype "Victoria 2 city view".
//
//   node bake.mjs <prototype folder> <output folder>
//
// The prototype folder holds app.js, city.json and data.json. The houses, towers and windmills are built by the
// prototype's own code, cut out of app.js between its section headings, so the town is the same as in the browser.
// app.js is run as it is: only use a copy you trust. The format is described in docs/city_view.md.
import fs from 'fs';
import path from 'path';
import earcut from 'earcut';

const [, , src, out] = process.argv;
if (!src || !out) { console.error('usage: node bake.mjs <prototype folder> <output folder>'); process.exit(1); }
const read = f => fs.readFileSync(path.join(src, f), 'utf8');

// every array in data.json, by the directory in city.json
const C = JSON.parse(read('city.json')), raw = new Uint8Array(Buffer.from(JSON.parse(read('data.json')), 'base64')).buffer;
const types = {i2: Int16Array, i4: Int32Array, u1: Uint8Array, u2: Uint16Array, u4: Uint32Array}, D = {};
for (const k in C.dir) { const [type, offset, count] = C.dir[k]; D[k] = new types[type](raw, offset, count); }

const app = read('app.js').replaceAll('\r\n', '\n');
function section(name) {
  const head = `/* ---------- ${name} ---------- */`, a = app.indexOf(head), z = app.indexOf('\n/* ---------- ', a + head.length);
  if (a < 0 || z < 0) throw new Error(`app.js has no section "${name}"`);
  return app.slice(a, z);
}
// the same section defines the houses and then builds them, and Pile.mesh has to be replaced in between
const building = section('building blocks'), split = building.indexOf('const SKIP = new Set()');
if (split < 0) throw new Error('the houses in app.js have changed');
// of the windmills only the two shapes are used, the rest places them with three.js
function millShapes() {
  const s = section('windmills on the bastions'), a = s.indexOf('const B = new Pile()'), z = s.indexOf('const bg = B.geo()');
  if (a < 0 || z < 0) throw new Error('the windmills in app.js have changed');
  return s.slice(a, z);
}

const parts = [];
const body = `
const clamp = (v, a, b) => Math.max(a, Math.min(b, v)), mix = (a, b, k) => a + (b - a) * k, bar = () => {}, sleep = async () => {}, [OX, OY] = C.o;
${section('colours')}
${building.slice(0, split)}
Pile.prototype.mesh = function(x, y) { if (this.m) parts.push({P: this, x: x - OX, z: OY - y}); };
${building.slice(split)}
${section('towers the roof model left out')}
{
  ${millShapes()}
  const mid = [1700, 1400], M = new Pile();
  C.mills.forEach((m, i) => {
    if (i % 3 === 2) return;
    const th = .5 + i * .13 - Math.PI / 2, c = Math.cos(th), s = Math.sin(th);
    const put = (Q, up, fwd) => {
      M.room(Q.n, Q.m);
      const base = M.n;
      for (let k = 0; k < Q.n; k++) {
        const o = 4 * k, x = Q.p[o], y = Q.p[o + 1], z = Q.p[o + 2] + fwd * 20, nx = Q.q[o], nz = Q.q[o + 2];
        M.life = [1700, 9999, 2, 0]; // they stand on the ramparts, so only with walls
        M.v((m[0] - mid[0]) * 20 + x * c + z * s, y + (up + 8.6) * 20, (mid[1] - m[1]) * 20 - x * s + z * c,
          nx * c + nz * s, Q.q[o + 1], -nx * s + nz * c, Q.c.subarray(o, o + 3), Q.f.subarray(o, o + 4));
      }
      for (let k = 0; k < Q.m; k++) M.x[M.m++] = base + Q.x[k];
    };
    put(B, 0, 0);
    put(SA, 14, 3.9);
  });
  M.mesh(...mid);
}`;
const AsyncFunction = Object.getPrototypeOf(async () => {}).constructor;
await new AsyncFunction('C', 'D', 'earcut', 'parts', body)(C, D, earcut, parts);

const bytes = a => Buffer.from(a.buffer, a.byteOffset, a.byteLength);
const vertices = [], indices = [], table = Buffer.alloc(parts.length * 20);
let nv = 0, ni = 0;
parts.forEach(({P, x, z}, i) => {
  const v = Buffer.alloc(P.n * 28);
  for (let k = 0; k < P.n; k++) for (let j = 0; j < 4; j++) {
    const o = 4 * k + j;
    v.writeInt16LE(P.p[o], 28 * k + 2 * j);
    v.writeInt16LE(P.l[o], 28 * k + 8 + 2 * j);
    v.writeInt8(P.q[o], 28 * k + 16 + j);
    v[28 * k + 20 + j] = P.c[o];
    v[28 * k + 24 + j] = P.f[o];
  }
  vertices.push(v);
  indices.push(bytes(P.x.subarray(0, P.m)));
  table.writeFloatLE(x, 20 * i);
  table.writeFloatLE(z, 20 * i + 4);
  table.writeUInt32LE(ni, 20 * i + 8);
  table.writeUInt32LE(P.m, 20 * i + 12);
  table.writeUInt32LE(nv, 20 * i + 16);
  nv += P.n;
  ni += P.m;
});

const blocks = [Buffer.concat(vertices), Buffer.concat(indices), ...[D.tr, D.ev, D.et, D.cv, D.ct].map(bytes)];
const head = Buffer.alloc(16), lengths = Buffer.alloc(28);
head.write('CITY');
[1, parts.length, blocks.length].forEach((n, i) => head.writeUInt32LE(n, 4 + 4 * i));
blocks.forEach((b, i) => lengths.writeUInt32LE(b.length, 4 * i));
const file = Buffer.concat([head, table, lengths, ...blocks]);
fs.mkdirSync(out, {recursive: true});
fs.writeFileSync(path.join(out, '372.city'), file);
console.log(`${parts.length} parts, ${nv} vertices, ${ni / 3} triangles, ${(file.length / 1e6).toFixed(1)} MB`);
