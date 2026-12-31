// Prisma: brillo en paralelo. salida = original + foco·PA1(original) + aire·PA2(original).
// Los pasaaltos son de primer orden, así la suma siempre da un estante suave, sin cancelaciones.
(function (root) {
  const TAU = 2 * Math.PI, dB = v => 20 * Math.log10(v + 1e-9), lin = d => Math.pow(10, d / 20);
  const CUT = { foco: [900, 2400, 4800], aire: [8000, 13000, 21000] }, MAX = { foco: 10, aire: 14 };
  // Pasaaltos de un polo ajustado para que la magnitud coincida con el analógico en `m`.
  function hp(fc, sr) {
    const p = Math.exp(-TAU * fc / sr), m = Math.min(fc * 1.2, sr * .3), w = TAU * m / sr, d = Math.hypot(1 - p * Math.cos(w), p * Math.sin(w)), b = (m / Math.hypot(m, fc)) * d / (2 * Math.sin(w / 2));
    return { b: [b, -b], a: [1, -p] };
  }
  const amount = (k, v) => lin(MAX[k] * v / 100) - 1; // 0..100 -> cuánta señal filtrada se suma
  function run1(x, { b, a }) { const y = new Float32Array(x.length); let px = 0, py = 0; for (let i = 0; i < x.length; i++) { py = b[0] * x[i] + b[1] * px - a[1] * py; px = x[i]; y[i] = py; } return y; }
  function bq(x, type, f, q, sr) {
    const w = TAU * f / sr, c = Math.cos(w), s = Math.sin(w) / 2 / q, h = type === 'hp', a0 = 1 + s, b0 = (h ? 1 + c : 1 - c) / 2 / a0, b1 = (h ? -1 - c : 1 - c) / a0, a1 = -2 * c / a0, a2 = (1 - s) / a0, y = new Float32Array(x.length); let p = 0, r = 0;
    for (let i = 0; i < x.length; i++) { const v = x[i], o = b0 * v + p; p = b1 * v - a1 * o + r; r = b0 * v - a2 * o; y[i] = o; } return y;
  }
  const mono = ch => { if (ch.length === 1) return ch[0]; const y = new Float32Array(ch[0].length); for (const c of ch) for (let i = 0; i < y.length; i++) y[i] += c[i] / ch.length; return y; };
  // Volumen percibido aproximado: realce de agudos tipo K, y sólo los tramos que suenan.
  function loud(ch, sr) {
    let e = null; const h = Math.round(sr * .1);
    for (const c of ch) { const k = bq(c, 'hp', 60, .5, sr), t = run1(k, hp(1700, sr)); e = e || new Float64Array(Math.max(1, Math.floor(c.length / h))); for (let j = 0; j < e.length; j++) { let s = 0; for (let i = j * h; i < (j + 1) * h && i < c.length; i++) { const v = k[i] + .58 * t[i]; s += v * v; } e[j] += s / h; } }
    const s = Float64Array.from(e).sort(), top = s[Math.floor(s.length * .95)] || 0, g = e.filter(v => v > top * .01); return g.length ? 10 * Math.log10(g.reduce((a, b) => a + b, 0) / g.length + 1e-12) : -90;
  }
  // Probabilidad de "ese" en cada instante (8 kHz): los agudos dominan sobre el resto.
  const ER = 8000;
  function esses(ch, sr) {
    const x = mono(ch), hi = bq(bq(x, 'hp', 4300, .7, sr), 'hp', 4300, .7, sr), n = Math.max(1, Math.round(x.length / sr * ER)), y = new Float32Array(n), k = 1 - Math.exp(-1 / (.004 * sr)), look = Math.round(.004 * sr); let a = 0, b = 0, top = 0, out = 0, j = 0;
    for (let i = 0; i < x.length; i += 997) top = Math.max(top, Math.abs(x[i])); const gate = (top * .018) ** 2, up = 1 - Math.exp(-1 / (.0015 * ER)), dn = 1 - Math.exp(-1 / (.03 * ER));
    for (let i = 0; i < x.length + look && j < n; i++) {
      const v = x[i] || 0, u = hi[i] || 0; a += k * (v * v - a); b += k * (u * u - b);
      while (j < n && (j * sr / ER) + look <= i) { const r = 10 * Math.log10((b + 1e-12) / (a + 1e-12)), t = a < gate ? 0 : Math.max(0, Math.min(1, (r + 8) / 4)); out += (t - out) * (t > out ? up : dn); y[j++] = out; }
    }
    return y;
  }
  function render(ch, sr, p, es) {
    const gf = amount('foco', p.foco), ga = amount('aire', p.aire), G = p.guard / 100;
    return ch.map(x => { const f = run1(x, hp(CUT.foco[p.cf], sr)), a = run1(x, hp(CUT.aire[p.ca], sr)), y = new Float32Array(x.length); for (let i = 0; i < x.length; i++) { const q = i / sr * ER, k = Math.min(es.length - 2, Math.floor(q)), e = k < 0 ? 0 : es[k] + (es[k + 1] - es[k]) * Math.min(1, q - k), d = 1 - G * e; y[i] = x[i] + d * (gf * f[i] + ga * a[i]); } return y; });
  }
  // Ganancia que deja la salida al mismo volumen que el original, medida en el tramo más fuerte.
  function match(ch, sr, p, es) {
    const n = ch[0].length, L = Math.min(n, Math.round(12 * sr)); let at = 0;
    if (n > L) { let best = -1; for (let s = 0; s + L <= n; s += Math.round(2 * sr)) { let e = 0; for (let i = s; i < s + L; i += 37) e += ch[0][i] ** 2; if (e > best) { best = e; at = s; } } }
    const c = ch.map(x => x.subarray(at, at + L)), e = es.subarray(Math.floor(at / sr * ER)); return loud(c, sr) - loud(render(c, sr, p, e), sr);
  }
  // Respuesta de la suma, en dB, sin el cuidado de eses.
  function response(f, sr, p) {
    let re = 1, im = 0; for (const [k, c] of [['foco', p.cf], ['aire', p.ca]]) { const h = hp(CUT[k][c], sr), g = amount(k, p[k]), w = TAU * f / sr, nr = h.b[0] + h.b[1] * Math.cos(w), ni = -h.b[1] * Math.sin(w), dr = 1 + h.a[1] * Math.cos(w), di = -h.a[1] * Math.sin(w), m = dr * dr + di * di; re += g * (nr * dr + ni * di) / m; im += g * (ni * dr - nr * di) / m; }
    return dB(Math.hypot(re, im));
  }
  function demo(sr) {
    const F = { a: [730, 1150, 2600, 3400, 4500], o: [480, 850, 2500, 3300, 4400], e: [480, 1750, 2500, 3400, 4500], i: [310, 2150, 2850, 3500, 4600] }, B = [80, 100, 150, 200, 260], A = [1, .5, .3, .2, .12];
    // [inicio, largo, nota, vocal, ese antes]
    const S = [[.35,.3,57,'e',1],[.72,.3,60,'o',0],[1.05,.55,62,'a',0],[1.95,.28,64,'i',1],[2.28,.3,62,'e',0],[2.62,.8,60,'a',1],[3.95,.3,60,'o',0],[4.28,.3,62,'e',1],[4.65,.9,65,'a',0],[5.9,.28,64,'e',1],[6.22,.3,62,'i',0],[6.6,1.2,57,'o',1]];
    const n = Math.round(8.4 * sr), y = new Float32Array(n); let sd = 9; const r = () => (sd = (sd * 16807) % 2147483647) / 1073741823.5 - 1, z = B.map(() => [0, 0]), cur = [...F.a]; let ph = 0, f0 = 220, env = 0, j = 0, gl = 0, jit = 0, w1 = 0, w2 = 0;
    for (let i = 0; i < n; i++) {
      const t = i / sr; while (j < S.length - 1 && t >= S[j + 1][0] - .11) j++; const s = S[j], u = t - s[0], on = u >= 0 && u < s[1], w = r();
      env += ((on ? 1 : 0) - env) * (on ? 55 : 24) / sr; jit += (w - jit) * 40 / sr; f0 += (440 * Math.pow(2, (s[2] - 69) / 12) - f0) * 26 / sr; ph = (ph + f0 * (1 + jit * .12 + .009 * Math.sin(TAU * 5.4 * t) * Math.max(0, Math.min(1, u / .5))) / sr) % 1;
      const g = ph < .42 ? .5 - .5 * Math.cos(Math.PI * ph / .42) : ph < .58 ? Math.cos(Math.PI / 2 * (ph - .42) / .16) : 0, src = (g - gl) * .8 * 44100 / sr * sr / 44100 + w * .006 * (.25 + g); gl = g; let o = 0;
      for (let k = 0; k < 5; k++) { cur[k] += (F[s[3]][k] - cur[k]) * 36 / sr; const R = Math.exp(-Math.PI * B[k] / sr), c = 2 * R * Math.cos(TAU * cur[k] / sr), q = src + c * z[k][0] - R * R * z[k][1]; z[k][1] = z[k][0]; z[k][0] = q; o += q * A[k] * (k % 2 ? -1 : 1) * cur[k] / 700; }
      const h = w - 1.6 * w1 + .75 * w2; w2 = w1; w1 = w; const se = s[4] && u > -.105 && u < .01 ? Math.sin(Math.PI * (u + .105) / .115) ** .6 : 0;
      y[i] = o * env + h * se * .55 + h * env * .012;
    }
    let m = 0; for (const v of y) m = Math.max(m, Math.abs(v)); for (let i = 0; i < n; i++) y[i] *= .6 / m; return { ch: [y], S };
  }
  function wav24(ch, sr) { const n = ch[0].length, C = ch.length, b = new Uint8Array(44 + n * 3 * C), d = new DataView(b.buffer), S = (o, s) => [...s].forEach((c, i) => b[o + i] = c.charCodeAt(0)); S(0, 'RIFF'); d.setUint32(4, 36 + n * 3 * C, true); S(8, 'WAVEfmt '); d.setUint32(16, 16, true); d.setUint16(20, 1, true); d.setUint16(22, C, true); d.setUint32(24, sr, true); d.setUint32(28, sr * 3 * C, true); d.setUint16(32, 3 * C, true); d.setUint16(34, 24, true); S(36, 'data'); d.setUint32(40, n * 3 * C, true); for (let i = 0, o = 44; i < n; i++) for (let c = 0; c < C; c++, o += 3) { const v = Math.round(Math.max(-1, Math.min(1, ch[c][i])) * 8388607); b[o] = v; b[o + 1] = v >> 8; b[o + 2] = v >> 16; } return b; }
  function zip1(name, d) {
    const tb = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xEDB88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; }); let c = ~0; for (let i = 0; i < d.length; i++) c = tb[(c ^ d[i]) & 255] ^ (c >>> 8); c = ~c >>> 0;
    const le = (n, v) => Array.from({ length: n }, (_, i) => Math.floor(v / 2 ** (8 * i)) & 255), nm = [...name].map(q => q.charCodeAt(0)), h = [20, 0, 0, 0, 0, 0, 0, 0, 33, 0, ...le(4, c), ...le(4, d.length), ...le(4, d.length), ...le(2, nm.length), 0, 0];
    return [Uint8Array.from([80, 75, 3, 4, ...h, ...nm]), d, Uint8Array.from([80, 75, 1, 2, 20, 0, ...h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ...nm]), Uint8Array.from([80, 75, 5, 6, 0, 0, 0, 0, 1, 0, 1, 0, ...le(4, 46 + nm.length), ...le(4, 30 + nm.length + d.length), 0, 0])];
  }
  const api = { CUT, MAX, ER, hp, amount, esses, render, match, response, loud, demo, wav24, zip1, dB, lin, bq };
  if (typeof module !== 'undefined') module.exports = api; else root.DSP = api;
})(this);
