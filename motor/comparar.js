// Compara el motor del plugin con el de la demo web (prototipo/dsp.js), con la misma voz sintética.
// g++ -std=c++17 -O2 motor/pruebas.cpp -o pruebas && node motor/comparar.js ./pruebas
const D = require('../prototipo/dsp.js'), fs = require('fs'), os = require('os'), path = require('path'), { execFileSync } = require('child_process');
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'prisma-')), bin = path.resolve(process.argv[2]); let bad = 0;
for (const sr of [44100, 48000, 96000]) for (const p of [{ foco: 45, aire: 40, cf: 1, ca: 0, guard: 80 }, { foco: 12, aire: 65, cf: 2, ca: 2, guard: 85 }, { foco: 60, aire: 30, cf: 0, ca: 1, guard: 0 }, { foco: 100, aire: 100, cf: 2, ca: 0, guard: 100 }]) {
  const { ch } = D.demo(sr), es = D.esses(ch, sr), y = D.render(ch, sr, p, es)[0], i = path.join(dir, 'i'), o = path.join(dir, 'o');
  fs.writeFileSync(i, Buffer.from(ch[0].buffer)); const g = +execFileSync(bin, ['procesar', i, o, sr, p.foco, p.aire, p.cf, p.ca, p.guard].map(String)).toString();
  const b = fs.readFileSync(o), z = new Float32Array(b.buffer.slice(b.byteOffset, b.byteOffset + b.length)); let e = 0, s = 0; for (let k = 0; k < z.length; k++) { e += (z[k] - y[k]) ** 2; s += y[k] ** 2; }
  const err = 10 * Math.log10(e / s), m = D.match(ch, sr, p, es), ok = err < -40 && Math.abs(g - m) < .3; bad += !ok;
  console.log(ok ? 'OK ' : 'MAL', sr, JSON.stringify(p), 'diferencia', err.toFixed(1), 'dB | volumen demo', m.toFixed(2), 'plugin', g.toFixed(2), 'dB');
}
process.exit(bad ? 1 : 0);
