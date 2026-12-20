#ifndef ORACLE_FILTER_H
#define ORACLE_FILTER_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define ORACLE_RECENT 200

typedef struct { uint32_t recent[ORACLE_RECENT]; unsigned next; } OracleFilter;

// Hashes of every training line, sorted, so copies can be rejected.
void oracle_set_known(const uint32_t *sorted_hashes, int n);
uint32_t oracle_hash_line(const char *s);

void oracle_filter_init(OracleFilter *f);
// 1 if the line may be printed: right length, sentence-shaped, no blocked words,
// not a repeat, and not a copy of a training line.
int  oracle_line_ok(OracleFilter *f, const char *line, int min_len, int max_len);
void oracle_remember(OracleFilter *f, const char *line);

#ifdef __cplusplus
}
#endif
#endif
