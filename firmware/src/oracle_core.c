// Pocket Oracle inference core. See oracle_core.h.
// Derived from llama2.c (runq.c, run.c) by Andrej Karpathy, MIT License:
//   Copyright (c) 2023 Andrej
//   Permission is hereby granted, free of charge, to any person obtaining a copy of
//   this software... (full text in LICENSE-llama2c.txt)
#include "oracle_core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define BOS 1
#define EOS 2

// ---------------------------------------------------------------- utilities
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
// big buffers (KV cache, embeddings) go to PSRAM; small hot ones stay in fast internal RAM
static void *oracle_alloc(size_t n) {
    void *p = n >= 8192 ? heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) : NULL;
    return p ? p : malloc(n);
}
#undef ORACLE_MALLOC
#define ORACLE_MALLOC(n) oracle_alloc(n)
#endif

static void *zalloc(size_t n) {
    void *p = ORACLE_MALLOC(n);
    if (p) memset(p, 0, n);
    return p;
}

static void quantize(OracleQT *qx, const float *x, int n, int gs) {
    for (int g = 0; g < n / gs; g++) {
        float wmax = 0.0f;
        for (int i = 0; i < gs; i++) { float v = fabsf(x[g * gs + i]); if (v > wmax) wmax = v; }
        float scale = wmax / 127.0f;
        qx->s[g] = scale;
        float inv = scale > 0 ? 1.0f / scale : 0.0f;
        for (int i = 0; i < gs; i++) qx->q[g * gs + i] = (int8_t)roundf(x[g * gs + i] * inv);
    }
}

static OracleQT *map_qt(uint8_t **p, int n, int size_each, int gs) {
    OracleQT *res = (OracleQT *)malloc(n * sizeof(OracleQT));
    if (!res) return NULL;
    for (int i = 0; i < n; i++) {
        res[i].q = (int8_t *)*p; *p += size_each;
        res[i].s = (float *)*p;  *p += (size_each / gs) * sizeof(float);
    }
    return res;
}

// W (d,n) @ x (n,) -> out (d,), both int8 with per-group scales
static void matmul(float *out, const OracleQT *x, const OracleQT *w, int n, int d, int gs) {
    for (int i = 0; i < d; i++) {
        float val = 0.0f;
        const int8_t *wq = w->q + (size_t)i * n;
        const float *ws = w->s + (size_t)i * n / gs;
        for (int j = 0, g = 0; j < n; j += gs, g++) {
            int32_t iv = 0;
            for (int k = 0; k < gs; k++) iv += (int32_t)x->q[j + k] * (int32_t)wq[j + k];
            val += (float)iv * ws[g] * x->s[g];
        }
        out[i] = val;
    }
}

static void rmsnorm(float *o, const float *x, const float *w, int n) {
    float ss = 0.0f;
    for (int j = 0; j < n; j++) ss += x[j] * x[j];
    ss = 1.0f / sqrtf(ss / n + 1e-5f);
    for (int j = 0; j < n; j++) o[j] = w[j] * (ss * x[j]);
}

static void softmax(float *x, int n) {
    float mx = x[0];
    for (int i = 1; i < n; i++) if (x[i] > mx) mx = x[i];
    float sum = 0.0f;
    for (int i = 0; i < n; i++) { x[i] = expf(x[i] - mx); sum += x[i]; }
    for (int i = 0; i < n; i++) x[i] /= sum;
}

// ---------------------------------------------------------------- loading
static int cmp_tok(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

int oracle_load(OracleModel *m, const void *model_bin, size_t model_len,
                const void *tok_bin, size_t tok_len) {
    memset(m, 0, sizeof(*m));
    const uint8_t *h = (const uint8_t *)model_bin;
    if (model_len < 256) return -1;
    uint32_t magic; int version, gs; uint8_t shared;
    memcpy(&magic, h, 4); memcpy(&version, h + 4, 4);
    if (magic != 0x616b3432 || version != 2) return -2;
    memcpy(&m->c, h + 8, sizeof(OracleConfig));
    shared = h[36];
    memcpy(&gs, h + 37, 4);
    m->gs = gs;
    OracleConfig *c = &m->c;
    int head = c->dim / c->n_heads, kv_dim = c->dim * c->n_kv_heads / c->n_heads;

    uint8_t *p = (uint8_t *)model_bin + 256;
    m->rms_att = (float *)p;   p += c->n_layers * c->dim * 4;
    m->rms_ffn = (float *)p;   p += c->n_layers * c->dim * 4;
    m->rms_final = (float *)p; p += c->dim * 4;
    m->q_tokens = map_qt(&p, 1, c->vocab_size * c->dim, gs);
    m->wq = map_qt(&p, c->n_layers, c->dim * c->dim, gs);
    m->wk = map_qt(&p, c->n_layers, c->dim * kv_dim, gs);
    m->wv = map_qt(&p, c->n_layers, c->dim * kv_dim, gs);
    m->wo = map_qt(&p, c->n_layers, c->dim * c->dim, gs);
    m->w1 = map_qt(&p, c->n_layers, c->dim * c->hidden_dim, gs);
    m->w2 = map_qt(&p, c->n_layers, c->hidden_dim * c->dim, gs);
    m->w3 = map_qt(&p, c->n_layers, c->dim * c->hidden_dim, gs);
    m->wcls = shared ? m->q_tokens : map_qt(&p, 1, c->dim * c->vocab_size, gs);
    if ((size_t)(p - (uint8_t *)model_bin) > model_len) return -3;

    m->tok_emb = (float *)zalloc((size_t)c->vocab_size * c->dim * 4);
    if (!m->tok_emb) return -4;
    for (int i = 0; i < c->vocab_size * c->dim; i++)
        m->tok_emb[i] = m->q_tokens->q[i] * m->q_tokens->s[i / gs];

    m->x = zalloc(c->dim * 4); m->xb = zalloc(c->dim * 4); m->xb2 = zalloc(c->dim * 4);
    m->hb = zalloc(c->hidden_dim * 4); m->hb2 = zalloc(c->hidden_dim * 4);
    m->q = zalloc(c->dim * 4); m->k = zalloc(kv_dim * 4); m->v = zalloc(kv_dim * 4);
    m->att = zalloc(c->n_heads * c->seq_len * 4);
    m->logits = zalloc(c->vocab_size * 4);
    m->kcache = zalloc((size_t)c->n_layers * c->seq_len * kv_dim * 4);
    m->vcache = zalloc((size_t)c->n_layers * c->seq_len * kv_dim * 4);
    m->xq.q = zalloc(c->dim); m->xq.s = zalloc(c->dim * 4);
    m->hq.q = zalloc(c->hidden_dim); m->hq.s = zalloc(c->hidden_dim * 4);
    m->rope_cos = zalloc(c->seq_len * head / 2 * 4);
    m->rope_sin = zalloc(c->seq_len * head / 2 * 4);
    m->probidx = zalloc(c->vocab_size * sizeof(int));
    m->probval = zalloc(c->vocab_size * 4);
    m->rawlogits = zalloc(c->vocab_size * 4);
    if (!m->x || !m->xb || !m->xb2 || !m->hb || !m->hb2 || !m->q || !m->k || !m->v || !m->att ||
        !m->logits || !m->kcache || !m->vcache || !m->xq.q || !m->xq.s || !m->hq.q || !m->hq.s ||
        !m->rope_cos || !m->rope_sin || !m->probidx || !m->probval || !m->rawlogits) return -4;
    for (int pos = 0; pos < c->seq_len; pos++)
        for (int i = 0; i < head / 2; i++) {
            float freq = 1.0f / powf(10000.0f, (2 * i) / (float)head);
            m->rope_cos[pos * head / 2 + i] = cosf(pos * freq);
            m->rope_sin[pos * head / 2 + i] = sinf(pos * freq);
        }

    // tokenizer.bin: int max_len, then per token: float score, int len, bytes
    const uint8_t *t = (const uint8_t *)tok_bin, *tend = t + tok_len;
    m->vocab = (char **)malloc(c->vocab_size * sizeof(char *));
    m->scores = (float *)malloc(c->vocab_size * 4);
    m->sorted = malloc(c->vocab_size * sizeof(*m->sorted));
    if (!m->vocab || !m->scores || !m->sorted) return -4;
    memcpy(&m->max_tok_len, t, 4); t += 4;
    for (int i = 0; i < c->vocab_size; i++) {
        int len;
        if (t + 8 > tend) return -5;
        memcpy(&m->scores[i], t, 4); memcpy(&len, t + 4, 4); t += 8;
        if (len < 0 || t + len > tend) return -5;
        m->vocab[i] = (char *)malloc(len + 1);
        if (!m->vocab[i]) return -4;
        memcpy(m->vocab[i], t, len); m->vocab[i][len] = 0; t += len;
        m->sorted[i].str = m->vocab[i]; m->sorted[i].id = i;
    }
    qsort(m->sorted, c->vocab_size, sizeof(*m->sorted), cmp_tok);
    for (int i = 0; i < 256; i++) { m->byte_pieces[2 * i] = (unsigned char)i; m->byte_pieces[2 * i + 1] = 0; }
    m->rng = 0x9E3779B97F4A7C15ULL;
    return 0;
}

// ---------------------------------------------------------------- forward
static float *forward(OracleModel *m, int token, int pos) {
    OracleConfig *c = &m->c;
    int dim = c->dim, hd = c->hidden_dim, head = dim / c->n_heads, gs = m->gs;
    int kv_dim = dim * c->n_kv_heads / c->n_heads, kv_mul = c->n_heads / c->n_kv_heads;
    float *x = m->x;
    memcpy(x, m->tok_emb + (size_t)token * dim, dim * 4);
    const float *rc = m->rope_cos + pos * head / 2, *rs = m->rope_sin + pos * head / 2;
    float inv_sqrt = 1.0f / sqrtf((float)head);

    for (int l = 0; l < c->n_layers; l++) {
        rmsnorm(m->xb, x, m->rms_att + l * dim, dim);
        quantize(&m->xq, m->xb, dim, gs);
        matmul(m->q, &m->xq, m->wq + l, dim, dim, gs);
        matmul(m->k, &m->xq, m->wk + l, dim, kv_dim, gs);
        matmul(m->v, &m->xq, m->wv + l, dim, kv_dim, gs);
        for (int i = 0; i < dim; i += 2) {
            int j = (i % head) / 2;
            float fr = rc[j], fi = rs[j];
            float q0 = m->q[i], q1 = m->q[i + 1];
            m->q[i] = q0 * fr - q1 * fi; m->q[i + 1] = q0 * fi + q1 * fr;
            if (i < kv_dim) {
                float k0 = m->k[i], k1 = m->k[i + 1];
                m->k[i] = k0 * fr - k1 * fi; m->k[i + 1] = k0 * fi + k1 * fr;
            }
        }
        size_t loff = (size_t)l * c->seq_len * kv_dim;
        memcpy(m->kcache + loff + pos * kv_dim, m->k, kv_dim * 4);
        memcpy(m->vcache + loff + pos * kv_dim, m->v, kv_dim * 4);
        for (int h = 0; h < c->n_heads; h++) {
            float *q = m->q + h * head, *att = m->att + h * c->seq_len;
            for (int t = 0; t <= pos; t++) {
                float *k = m->kcache + loff + t * kv_dim + (h / kv_mul) * head;
                float s = 0.0f;
                for (int i = 0; i < head; i++) s += q[i] * k[i];
                att[t] = s * inv_sqrt;
            }
            softmax(att, pos + 1);
            float *xb = m->xb + h * head;
            memset(xb, 0, head * 4);
            for (int t = 0; t <= pos; t++) {
                float *v = m->vcache + loff + t * kv_dim + (h / kv_mul) * head;
                float a = att[t];
                for (int i = 0; i < head; i++) xb[i] += a * v[i];
            }
        }
        quantize(&m->xq, m->xb, dim, gs);
        matmul(m->xb2, &m->xq, m->wo + l, dim, dim, gs);
        for (int i = 0; i < dim; i++) x[i] += m->xb2[i];

        rmsnorm(m->xb, x, m->rms_ffn + l * dim, dim);
        quantize(&m->xq, m->xb, dim, gs);
        matmul(m->hb, &m->xq, m->w1 + l, dim, hd, gs);
        matmul(m->hb2, &m->xq, m->w3 + l, dim, hd, gs);
        for (int i = 0; i < hd; i++) {
            float v = m->hb[i];
            m->hb[i] = v * (1.0f / (1.0f + expf(-v))) * m->hb2[i];
        }
        quantize(&m->hq, m->hb, hd, gs);
        matmul(m->xb, &m->hq, m->w2 + l, hd, dim, gs);
        for (int i = 0; i < dim; i++) x[i] += m->xb[i];
    }
    rmsnorm(x, x, m->rms_final, dim);
    quantize(&m->xq, x, dim, gs);
    matmul(m->logits, &m->xq, m->wcls, dim, c->vocab_size, gs);
    return m->logits;
}

// ---------------------------------------------------------------- tokenizer
static int lookup(OracleModel *m, const char *s) {
    int lo = 0, hi = m->c.vocab_size - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2, r = strcmp(s, m->sorted[mid].str);
        if (r == 0) return m->sorted[mid].id;
        if (r < 0) hi = mid - 1; else lo = mid + 1;
    }
    return -1;
}

// Encode ASCII text with a leading BOS and sentencepiece's dummy-prefix space.
static int encode(OracleModel *m, const char *text, int *toks, int max) {
    int n = 0;
    char buf[512];
    toks[n++] = BOS;
    int sp = lookup(m, " ");
    if (text[0] && sp >= 0) toks[n++] = sp;
    for (const char *ch = text; *ch && n < max; ch++) {
        char s[2] = { *ch, 0 };
        int id = lookup(m, s);
        toks[n++] = id >= 0 ? id : (unsigned char)*ch + 3;   // byte fallback
    }
    for (;;) {   // greedy BPE merges by score
        float best = -1e10f; int bid = -1, bidx = -1;
        for (int i = 1; i < n - 1; i++) {
            if ((int)(strlen(m->vocab[toks[i]]) + strlen(m->vocab[toks[i + 1]])) >= (int)sizeof(buf)) continue;
            snprintf(buf, sizeof(buf), "%s%s", m->vocab[toks[i]], m->vocab[toks[i + 1]]);
            int id = lookup(m, buf);
            if (id >= 0 && m->scores[id] > best) { best = m->scores[id]; bid = id; bidx = i; }
        }
        if (bidx < 0) break;
        toks[bidx] = bid;
        memmove(&toks[bidx + 1], &toks[bidx + 2], (n - bidx - 2) * sizeof(int));
        n--;
    }
    return n;
}

static const char *piece(OracleModel *m, int prev, int tok) {
    const char *p = m->vocab[tok];
    if (prev == BOS && p[0] == ' ') p++;
    unsigned int b;
    if (p[0] == '<' && p[1] == '0' && p[2] == 'x' && sscanf(p, "<0x%02X>", &b) == 1)
        p = (const char *)m->byte_pieces + (b & 0xff) * 2;
    return p;
}

// ---------------------------------------------------------------- sampler
static uint32_t rng_u32(uint64_t *s) {
    *s ^= *s >> 12; *s ^= *s << 25; *s ^= *s >> 27;
    return (uint32_t)((*s * 0x2545F4914F6CDD1DULL) >> 32);
}
static float rng_f32(uint64_t *s) { return (rng_u32(s) >> 8) / 16777216.0f; }

void oracle_seed(OracleModel *m, uint64_t seed) { m->rng = seed ? seed : 0x9E3779B97F4A7C15ULL; }

static OracleModel *g_sort_model;
static int cmp_prob(const void *a, const void *b) {
    float pa = g_sort_model->probval[*(const int *)a], pb = g_sort_model->probval[*(const int *)b];
    return (pa < pb) - (pa > pb);
}

static int sample(OracleModel *m, float *logits, float temp, float top_p, float *logp) {
    int n = m->c.vocab_size;
    // log-softmax of the untempered logits, for scoring how natural the choice was
    float mx = logits[0];
    for (int i = 1; i < n; i++) if (logits[i] > mx) mx = logits[i];
    float z = 0.0f;
    for (int i = 0; i < n; i++) z += expf(logits[i] - mx);
    float lse = mx + logf(z);
    float *raw = m->rawlogits;
    memcpy(raw, logits, n * sizeof(float));
    if (temp <= 0.0f) {
        int best = 0;
        for (int i = 1; i < n; i++) if (logits[i] > logits[best]) best = i;
        *logp = logits[best] - lse;
        return best;
    }
    for (int i = 0; i < n; i++) logits[i] /= temp;
    softmax(logits, n);
    float cutoff = (1.0f - top_p) / (n - 1);
    int cnt = 0;
    for (int i = 0; i < n; i++) if (logits[i] >= cutoff) { m->probidx[cnt] = i; m->probval[i] = logits[i]; cnt++; }
    g_sort_model = m;
    qsort(m->probidx, cnt, sizeof(int), cmp_prob);
    float cum = 0.0f; int last = cnt - 1;
    for (int i = 0; i < cnt; i++) { cum += logits[m->probidx[i]]; if (cum > top_p) { last = i; break; } }
    float r = rng_f32(&m->rng) * cum, acc = 0.0f;
    int pick = m->probidx[last];
    for (int i = 0; i <= last; i++) { acc += logits[m->probidx[i]]; if (r < acc) { pick = m->probidx[i]; break; } }
    *logp = raw[pick] - lse;
    return pick;
}

// ---------------------------------------------------------------- generate
int oracle_generate(OracleModel *m, const OracleGenArgs *a, char *out, size_t out_len) {
    int toks[160];
    int n = a->prefix && a->prefix[0] ? encode(m, a->prefix, toks, 150) : (toks[0] = BOS, 1);
    size_t len = 0;
    out[0] = 0;
    if (a->prefix && a->prefix[0]) {   // the printed line starts with the prefix exactly
        len = strlen(a->prefix) < out_len - 1 ? strlen(a->prefix) : out_len - 1;
        memcpy(out, a->prefix, len); out[len] = 0;
    }
    int maxpos = m->c.seq_len - 1, generated = 0, prev = BOS, tok = BOS;
    float *logits = NULL, logp_sum = 0.0f;
    for (int pos = 0; pos < maxpos; pos++) {
        logits = forward(m, tok, pos);
        if (pos + 1 < n) { prev = tok; tok = toks[pos + 1]; continue; }   // still feeding prefix
        float lp = 0.0f;
        int next = sample(m, logits, a->temperature, a->top_p, &lp);
        generated++;
        logp_sum += lp;
        if (next == EOS || next == BOS) break;
        const char *pc = piece(m, tok, next);
        if (strchr(pc, '\n')) break;
        for (const char *s = pc; *s; s++) {
            unsigned char ch = (unsigned char)*s;
            if (ch < 32 || ch > 126) continue;     // printer-safe ASCII only
            if (len + 1 < out_len) { out[len++] = ch; out[len] = 0; }
        }
        prev = tok; tok = next;
        if (a->tick) a->tick(generated, a->tick_ctx);
        if (generated >= a->max_tokens) break;
    }
    (void)prev;
    m->last_score = generated ? logp_sum / generated : -99.0f;
    return generated;
}
