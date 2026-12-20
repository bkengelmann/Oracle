// Pocket Oracle: the same tiny int8 Llama model the ESP32 runs, in plain JavaScript.
// A line-for-line port of firmware/src/oracle_core.c and oracle_filter.c.
// Inference derived from llama2.c by Andrej Karpathy (MIT License, see firmware/src/LICENSE-llama2c.txt).
(function (root) {
  'use strict';
  const BOS = 1, EOS = 2;

  function f32(buf, off, n) {
    if (off % 4 === 0) return new Float32Array(buf, off, n);
    return new Float32Array(buf.slice(off, off + n * 4));
  }

  function roundAway(v) { return v < 0 ? -Math.round(-v) : Math.round(v); }

  function quantize(qx, x, n, gs) {
    for (let g = 0; g < n / gs; g++) {
      let wmax = 0;
      for (let i = 0; i < gs; i++) { const v = Math.abs(x[g * gs + i]); if (v > wmax) wmax = v; }
      const scale = wmax / 127;
      qx.s[g] = scale;
      const inv = scale > 0 ? 1 / scale : 0;
      for (let i = 0; i < gs; i++) qx.q[g * gs + i] = roundAway(x[g * gs + i] * inv);
    }
  }

  // W (d,n) @ x (n,) -> out (d,)
  function matmul(out, x, w, n, d, gs) {
    const xq = x.q, xs = x.s, wq = w.q, ws = w.s;
    for (let i = 0; i < d; i++) {
      let val = 0;
      const wo = i * n, so = (i * n) / gs;
      for (let j = 0, g = 0; j < n; j += gs, g++) {
        let iv = 0;
        for (let k = 0; k < gs; k++) iv += xq[j + k] * wq[wo + j + k];
        val += iv * ws[so + g] * xs[g];
      }
      out[i] = val;
    }
  }

  function rmsnorm(o, x, w, woff, n) {
    let ss = 0;
    for (let j = 0; j < n; j++) ss += x[j] * x[j];
    ss = 1 / Math.sqrt(ss / n + 1e-5);
    for (let j = 0; j < n; j++) o[j] = w[woff + j] * (ss * x[j]);
  }

  function softmax(x, off, n) {
    let mx = x[off];
    for (let i = 1; i < n; i++) if (x[off + i] > mx) mx = x[off + i];
    let sum = 0;
    for (let i = 0; i < n; i++) { x[off + i] = Math.exp(x[off + i] - mx); sum += x[off + i]; }
    for (let i = 0; i < n; i++) x[off + i] /= sum;
  }

  class Model {
    constructor(modelBuf, tokBuf) {
      const h = new DataView(modelBuf);
      if (h.getUint32(0, true) !== 0x616b3432 || h.getInt32(4, true) !== 2) throw new Error('not a v2 int8 model');
      const c = this.c = {
        dim: h.getInt32(8, true), hidden_dim: h.getInt32(12, true), n_layers: h.getInt32(16, true),
        n_heads: h.getInt32(20, true), n_kv_heads: h.getInt32(24, true), vocab_size: h.getInt32(28, true),
        seq_len: h.getInt32(32, true),
      };
      const shared = h.getUint8(36);
      const gs = this.gs = h.getInt32(37, true);
      const head = c.dim / c.n_heads, kv = c.dim * c.n_kv_heads / c.n_heads;
      this.kv_dim = kv;
      let p = 256;
      this.rms_att = f32(modelBuf, p, c.n_layers * c.dim); p += c.n_layers * c.dim * 4;
      this.rms_ffn = f32(modelBuf, p, c.n_layers * c.dim); p += c.n_layers * c.dim * 4;
      this.rms_final = f32(modelBuf, p, c.dim); p += c.dim * 4;
      const mapQT = (n, each) => {
        const res = [];
        for (let i = 0; i < n; i++) {
          const q = new Int8Array(modelBuf, p, each); p += each;
          const s = f32(modelBuf, p, each / gs); p += (each / gs) * 4;
          res.push({ q, s });
        }
        return res;
      };
      this.q_tokens = mapQT(1, c.vocab_size * c.dim)[0];
      this.wq = mapQT(c.n_layers, c.dim * c.dim);
      this.wk = mapQT(c.n_layers, c.dim * kv);
      this.wv = mapQT(c.n_layers, c.dim * kv);
      this.wo = mapQT(c.n_layers, c.dim * c.dim);
      this.w1 = mapQT(c.n_layers, c.dim * c.hidden_dim);
      this.w2 = mapQT(c.n_layers, c.hidden_dim * c.dim);
      this.w3 = mapQT(c.n_layers, c.dim * c.hidden_dim);
      this.wcls = shared ? this.q_tokens : mapQT(1, c.dim * c.vocab_size)[0];
      if (p > modelBuf.byteLength) throw new Error('model file too short');

      this.tok_emb = new Float32Array(c.vocab_size * c.dim);
      for (let i = 0; i < c.vocab_size * c.dim; i++) this.tok_emb[i] = this.q_tokens.q[i] * this.q_tokens.s[Math.floor(i / gs)];

      const F = (n) => new Float32Array(n);
      this.x = F(c.dim); this.xb = F(c.dim); this.xb2 = F(c.dim);
      this.hb = F(c.hidden_dim); this.hb2 = F(c.hidden_dim);
      this.q = F(c.dim); this.k = F(kv); this.v = F(kv);
      this.att = F(c.n_heads * c.seq_len); this.logits = F(c.vocab_size);
      this.kcache = F(c.n_layers * c.seq_len * kv); this.vcache = F(c.n_layers * c.seq_len * kv);
      this.xq = { q: new Int8Array(c.dim), s: F(c.dim) };
      this.hq = { q: new Int8Array(c.hidden_dim), s: F(c.hidden_dim) };
      this.rope_cos = F(c.seq_len * head / 2); this.rope_sin = F(c.seq_len * head / 2);
      for (let pos = 0; pos < c.seq_len; pos++)
        for (let i = 0; i < head / 2; i++) {
          const freq = 1 / Math.pow(10000, (2 * i) / head);
          this.rope_cos[pos * head / 2 + i] = Math.cos(pos * freq);
          this.rope_sin[pos * head / 2 + i] = Math.sin(pos * freq);
        }

      // tokenizer.bin: int max_len, then per token: float score, int len, bytes
      const t = new DataView(tokBuf), tb = new Uint8Array(tokBuf);
      let o = 4;
      this.vocab = []; this.scores = new Float32Array(c.vocab_size); this.lookupMap = new Map();
      for (let i = 0; i < c.vocab_size; i++) {
        this.scores[i] = t.getFloat32(o, true); const len = t.getInt32(o + 4, true); o += 8;
        let s = '';
        for (let j = 0; j < len; j++) s += String.fromCharCode(tb[o + j]);
        o += len;
        this.vocab.push(s);
        if (!this.lookupMap.has(s)) this.lookupMap.set(s, i);
      }
      this.last_score = -99;
    }

    forward(token, pos) {
      const c = this.c, dim = c.dim, hd = c.hidden_dim, head = dim / c.n_heads, gs = this.gs;
      const kv = this.kv_dim, kv_mul = c.n_heads / c.n_kv_heads;
      const x = this.x;
      x.set(this.tok_emb.subarray(token * dim, token * dim + dim));
      const ro = pos * head / 2, rc = this.rope_cos, rs = this.rope_sin;
      const inv_sqrt = 1 / Math.sqrt(head);
      for (let l = 0; l < c.n_layers; l++) {
        rmsnorm(this.xb, x, this.rms_att, l * dim, dim);
        quantize(this.xq, this.xb, dim, gs);
        matmul(this.q, this.xq, this.wq[l], dim, dim, gs);
        matmul(this.k, this.xq, this.wk[l], dim, kv, gs);
        matmul(this.v, this.xq, this.wv[l], dim, kv, gs);
        for (let i = 0; i < dim; i += 2) {
          const j = (i % head) / 2, fr = rc[ro + j], fi = rs[ro + j];
          const q0 = this.q[i], q1 = this.q[i + 1];
          this.q[i] = q0 * fr - q1 * fi; this.q[i + 1] = q0 * fi + q1 * fr;
          if (i < kv) {
            const k0 = this.k[i], k1 = this.k[i + 1];
            this.k[i] = k0 * fr - k1 * fi; this.k[i + 1] = k0 * fi + k1 * fr;
          }
        }
        const loff = l * c.seq_len * kv;
        this.kcache.set(this.k, loff + pos * kv);
        this.vcache.set(this.v, loff + pos * kv);
        for (let hh = 0; hh < c.n_heads; hh++) {
          const qo = hh * head, ao = hh * c.seq_len, hoff = Math.floor(hh / kv_mul) * head;
          for (let tt = 0; tt <= pos; tt++) {
            const ko = loff + tt * kv + hoff;
            let s = 0;
            for (let i = 0; i < head; i++) s += this.q[qo + i] * this.kcache[ko + i];
            this.att[ao + tt] = s * inv_sqrt;
          }
          softmax(this.att, ao, pos + 1);
          for (let i = 0; i < head; i++) this.xb[qo + i] = 0;
          for (let tt = 0; tt <= pos; tt++) {
            const vo = loff + tt * kv + hoff, a = this.att[ao + tt];
            for (let i = 0; i < head; i++) this.xb[qo + i] += a * this.vcache[vo + i];
          }
        }
        quantize(this.xq, this.xb, dim, gs);
        matmul(this.xb2, this.xq, this.wo[l], dim, dim, gs);
        for (let i = 0; i < dim; i++) x[i] += this.xb2[i];

        rmsnorm(this.xb, x, this.rms_ffn, l * dim, dim);
        quantize(this.xq, this.xb, dim, gs);
        matmul(this.hb, this.xq, this.w1[l], dim, hd, gs);
        matmul(this.hb2, this.xq, this.w3[l], dim, hd, gs);
        for (let i = 0; i < hd; i++) { const v = this.hb[i]; this.hb[i] = v * (1 / (1 + Math.exp(-v))) * this.hb2[i]; }
        quantize(this.hq, this.hb, hd, gs);
        matmul(this.xb, this.hq, this.w2[l], hd, dim, gs);
        for (let i = 0; i < dim; i++) x[i] += this.xb[i];
      }
      rmsnorm(x, x, this.rms_final, 0, dim);
      quantize(this.xq, x, dim, gs);
      matmul(this.logits, this.xq, this.wcls, dim, c.vocab_size, gs);
      return this.logits;
    }

    lookup(s) { const v = this.lookupMap.get(s); return v === undefined ? -1 : v; }

    encode(text) {
      const toks = [BOS];
      const sp = this.lookup(' ');
      if (text.length && sp >= 0) toks.push(sp);
      for (const ch of text) { const id = this.lookup(ch); toks.push(id >= 0 ? id : (ch.charCodeAt(0) & 255) + 3); }
      for (;;) {
        let best = -1e10, bid = -1, bidx = -1;
        for (let i = 1; i < toks.length - 1; i++) {
          const id = this.lookup(this.vocab[toks[i]] + this.vocab[toks[i + 1]]);
          if (id >= 0 && this.scores[id] > best) { best = this.scores[id]; bid = id; bidx = i; }
        }
        if (bidx < 0) break;
        toks.splice(bidx, 2, bid);
      }
      return toks;
    }

    piece(prev, tok) {
      let p = this.vocab[tok];
      if (prev === BOS && p[0] === ' ') p = p.slice(1);
      const m = /^<0x([0-9A-Fa-f]{2})>$/.exec(p);
      if (m) p = String.fromCharCode(parseInt(m[1], 16));
      return p;
    }

    sample(logits, temp, topP, rand) {
      const n = this.c.vocab_size;
      let mx = logits[0];
      for (let i = 1; i < n; i++) if (logits[i] > mx) mx = logits[i];
      let z = 0;
      for (let i = 0; i < n; i++) z += Math.exp(logits[i] - mx);
      const lse = mx + Math.log(z);
      const raw = Float32Array.from(logits);
      for (let i = 0; i < n; i++) logits[i] /= temp;
      softmax(logits, 0, n);
      const cutoff = (1 - topP) / (n - 1);
      const idx = [];
      for (let i = 0; i < n; i++) if (logits[i] >= cutoff) idx.push(i);
      idx.sort((a, b) => logits[b] - logits[a]);
      let cum = 0, last = idx.length - 1;
      for (let i = 0; i < idx.length; i++) { cum += logits[idx[i]]; if (cum > topP) { last = i; break; } }
      const r = rand() * cum;
      let acc = 0, pick = idx[last];
      for (let i = 0; i <= last; i++) { acc += logits[idx[i]]; if (r < acc) { pick = idx[i]; break; } }
      return { tok: pick, logp: raw[pick] - lse };
    }

    // Generate one line. Returns { text, tokens, score }.
    generate({ temperature = 0.85, topP = 0.9, maxTokens = 60, prefix = '', rand = Math.random } = {}) {
      const toks = prefix ? this.encode(prefix) : [BOS];
      let out = prefix || '';
      const maxpos = this.c.seq_len - 1;
      let generated = 0, tok = BOS, logpSum = 0;
      for (let pos = 0; pos < maxpos; pos++) {
        const logits = this.forward(tok, pos);
        if (pos + 1 < toks.length) { tok = toks[pos + 1]; continue; }
        const { tok: next, logp } = this.sample(logits, temperature, topP, rand);
        generated++; logpSum += logp;
        if (next === EOS || next === BOS) break;
        const pc = this.piece(tok, next);
        if (pc.indexOf('\n') >= 0) break;
        for (const ch of pc) { const cc = ch.charCodeAt(0); if (cc >= 32 && cc <= 126) out += ch; }
        tok = next;
        if (generated >= maxTokens) break;
      }
      this.last_score = generated ? logpSum / generated : -99;
      return { text: out, tokens: generated, score: this.last_score };
    }
  }

  // ------------------------------------------------------------ filter (oracle_filter.c)
  const BLOCKED = [
    'kill', 'murder', 'suicide', 'rape', 'ravish', 'slay', 'slain', 'corpse',
    'die ', 'dies', 'died', 'dead tonight', 'your death', 'you will die', 'blood',
    'throat', 'strangl', 'torture', 'naked', 'whore', 'harlot', 'bastard',
    'god damn', 'damn', 'hell', 'satan', 'devil', 'demon', 'negro', 'nigg', 'jew',
    'savage', 'gypsy', 'gipsy', 'squaw', 'cancer', 'tumor', 'disease', 'plague',
    'poison', 'pistol', 'revolver', 'rifle', 'knife', 'dagger', 'gun',
    'gutenberg', 'chapter', 'footnote',
  ];
  const isAlpha = (ch) => /[A-Za-z]/.test(ch);

  function containsCI(hay, needle) {
    const lower = hay.toLowerCase();
    for (let i = 0; i < hay.length; i++) {
      if (i > 0 && isAlpha(hay[i - 1])) continue;
      if (lower.startsWith(needle, i)) return true;
    }
    return false;
  }

  function hashLine(s) {
    let h = 5381;
    for (const ch of s) if (isAlpha(ch)) h = (Math.imul(h, 33) + ch.toLowerCase().charCodeAt(0)) >>> 0;
    return h >>> 0;
  }

  class Filter {
    constructor(knownHashes) { this.known = new Set(knownHashes); this.recent = []; }
    ok(line, minLen = 24, maxLen = 150) {
      const len = line.length;
      if (len < minLen || len > maxLen) return false;
      const last = line[len - 1];
      if (last !== '.' && last !== '!' && last !== '?') return false;
      if (!/[A-Z]/.test(line[0])) return false;
      let q = 0;
      for (const ch of line) { if (ch === '"') q++; if ('()[]*_'.includes(ch)) return false; }
      if (q % 2) return false;
      for (const b of BLOCKED) if (containsCI(line, b)) return false;
      const h = hashLine(line);
      if (this.known.has(h)) return false;
      if (this.recent.includes(h)) return false;
      return true;
    }
    remember(line) { this.recent.push(hashLine(line)); if (this.recent.length > 200) this.recent.shift(); }
  }

  const api = { Model, Filter, hashLine };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  else root.OracleCore = api;
})(typeof self !== 'undefined' ? self : this);
