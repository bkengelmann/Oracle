// Desktop test harness: runs the exact firmware inference + filter code.
// cc -O2 -I../src oracle_cli.c ../src/oracle_core.c ../src/oracle_filter.c -lm -o oracle_cli
// ./oracle_cli model.bin tokenizer.bin [count] [seed] [temp] [prefix]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "oracle_core.h"
#include "oracle_filter.h"
#include "known_lines.h"

static void *slurp(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END); *len = ftell(f); fseek(f, 0, SEEK_SET);
    void *b = malloc(*len);
    if (fread(b, 1, *len, f) != *len) { perror("read"); exit(1); }
    fclose(f);
    return b;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s model.bin tokenizer.bin [count] [seed] [temp] [prefix]\n", argv[0]); return 1; }
    size_t ml, tl;
    void *mb = slurp(argv[1], &ml), *tb = slurp(argv[2], &tl);
    OracleModel m;
    int rc = oracle_load(&m, mb, ml, tb, tl);
    if (rc) { fprintf(stderr, "load failed %d\n", rc); return 1; }
    int count = argc > 3 ? atoi(argv[3]) : 10;
    oracle_seed(&m, argc > 4 ? strtoull(argv[4], 0, 10) : 42);
    OracleGenArgs a = { argc > 5 ? (float)atof(argv[5]) : 0.9f, 0.9f, 60, argc > 6 ? argv[6] : NULL, NULL, NULL };
    OracleFilter f; oracle_filter_init(&f);
    if (!getenv("ALLOW_COPIES")) oracle_set_known(KNOWN_LINES, KNOWN_LINES_COUNT);
    char line[400];
    int tries = 0, toks = 0;
    clock_t t0 = clock();
    for (int i = 0; i < count; ) {
        toks += oracle_generate(&m, &a, line, sizeof line);
        tries++;
        if (getenv("RAW")) printf("  raw %.2f: %s\n", m.last_score, line);
        if (m.last_score < -0.72f || !oracle_line_ok(&f, line, 24, 150)) continue;
        oracle_remember(&f, line);
        if (getenv("SCORE")) printf("%.3f\t%s\n", m.last_score, line); else printf("%s\n", line);
        i++;
    }
    double s = (double)(clock() - t0) / CLOCKS_PER_SEC;
    fprintf(stderr, "dim %d layers %d vocab %d gs %d | %d lines from %d tries | %.0f tok/s on this PC\n",
            m.c.dim, m.c.n_layers, m.c.vocab_size, m.gs, count, tries, toks / s);
    return 0;
}
