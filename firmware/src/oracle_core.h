// Pocket Oracle: tiny Llama-style model inference, int8 weights.
// Portable C: the same file runs on the ESP32-S3 and on a desktop for testing.
// Derived from llama2.c runq.c / run.c by Andrej Karpathy (MIT License).
#ifndef ORACLE_CORE_H
#define ORACLE_CORE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Where big buffers go. On the ESP32 the sketch points these at PSRAM.
#ifndef ORACLE_MALLOC
#define ORACLE_MALLOC(n) malloc(n)
#endif

typedef struct {
    int dim, hidden_dim, n_layers, n_heads, n_kv_heads, vocab_size, seq_len;
} OracleConfig;

typedef struct { int8_t *q; float *s; } OracleQT;

typedef struct OracleModel {
    OracleConfig c;
    int gs;                       // quantization group size
    // weights (point into the model file buffer)
    OracleQT *q_tokens, *wq, *wk, *wv, *wo, *w1, *w2, *w3, *wcls;
    float *tok_emb;               // dequantized embedding table
    float *rms_att, *rms_ffn, *rms_final;
    // run state
    float *x, *xb, *xb2, *hb, *hb2, *q, *k, *v, *att, *logits, *kcache, *vcache;
    float *rope_cos, *rope_sin;   // (seq_len, head_size/2)
    OracleQT xq, hq;
    // tokenizer
    char **vocab; float *scores; int max_tok_len;
    struct { char *str; int id; } *sorted;
    unsigned char byte_pieces[512];
    // sampler
    uint64_t rng;
    int *probidx; float *probval, *rawlogits;
    float last_score;             // mean log-probability of the last line (higher = more fluent)
} OracleModel;

// Load from in-memory copies of model.bin (llama2.c "ak42" v2 int8 export)
// and tokenizer.bin. Buffers must stay alive. Returns 0 on success.
int oracle_load(OracleModel *m, const void *model_bin, size_t model_len,
                const void *tok_bin, size_t tok_len);

// Called after every generated token (for LED breathing, the hum, etc.)
typedef void (*OracleTick)(int n_tokens_so_far, void *ctx);

typedef struct {
    float temperature;   // 0.8 - 1.0 works well
    float top_p;         // 0.9
    int   max_tokens;    // hard stop
    const char *prefix;  // optional text the line must start with (forced mode); NULL for none
    OracleTick tick; void *tick_ctx;
} OracleGenArgs;

// Generate one prophecy line into out (NUL-terminated, plain ASCII).
// Returns number of tokens generated, or -1 on error.
int oracle_generate(OracleModel *m, const OracleGenArgs *a, char *out, size_t out_len);

void oracle_seed(OracleModel *m, uint64_t seed);

#ifdef __cplusplus
}
#endif
#endif
