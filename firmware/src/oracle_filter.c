// Pocket Oracle: decide whether a generated line is fit to print.
#include "oracle_filter.h"
#include <ctype.h>
#include <string.h>

// Lower-case word stems. A line containing any of these is thrown away and
// the oracle quietly tries again. Add your own here.
static const char *BLOCKED[] = {
    "kill", "murder", "suicide", "rape", "ravish", "slay", "slain", "corpse",
    "die ", "dies", "died", "dead tonight", "your death", "you will die", "blood",
    "throat", "strangl", "torture", "naked", "whore", "harlot", "bastard",
    "god damn", "damn", "hell", "satan", "devil", "demon", "negro", "nigg", "jew",
    "savage", "gypsy", "gipsy", "squaw", "cancer", "tumor", "disease", "plague",
    "poison", "pistol", "revolver", "rifle", "knife", "dagger", "gun",
    "gutenberg", "chapter", "footnote",
    0
};

// case-insensitive match of needle at the start of a word
static int contains_ci(const char *hay, const char *needle) {
    size_t n = strlen(needle);
    for (const char *start = hay; *hay; hay++) {
        if (hay > start && isalpha((unsigned char)hay[-1])) continue;
        size_t i = 0;
        while (i < n && hay[i] && tolower((unsigned char)hay[i]) == needle[i]) i++;
        if (i == n) return 1;
    }
    return 0;
}

// 32-bit hash of the letters only, lower-cased (same as scripts/make_known.py)
uint32_t oracle_hash_line(const char *s) {
    uint32_t h = 5381;
    for (; *s; s++) if (isalpha((unsigned char)*s)) h = h * 33u + (uint32_t)tolower((unsigned char)*s);
    return h;
}
#define hash_line oracle_hash_line

static const uint32_t *g_known = 0;
static int g_known_n = 0;
void oracle_set_known(const uint32_t *sorted_hashes, int n) { g_known = sorted_hashes; g_known_n = n; }

static int is_known(uint32_t h) {
    int lo = 0, hi = g_known_n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (g_known[mid] == h) return 1;
        if (g_known[mid] < h) lo = mid + 1; else hi = mid - 1;
    }
    return 0;
}

void oracle_filter_init(OracleFilter *f) { memset(f, 0, sizeof(*f)); }

int oracle_line_ok(OracleFilter *f, const char *line, int min_len, int max_len) {
    int len = (int)strlen(line);
    if (len < min_len || len > max_len) return 0;
    // must end like a sentence and start with a capital letter
    char last = line[len - 1];
    if (last != '.' && last != '!' && last != '?') return 0;
    if (!isupper((unsigned char)line[0])) return 0;
    // balanced quotes, no stray brackets
    int q = 0;
    for (const char *s = line; *s; s++) {
        if (*s == '"') q++;
        if (*s == '(' || *s == ')' || *s == '[' || *s == ']' || *s == '*' || *s == '_') return 0;
    }
    if (q % 2) return 0;
    for (int i = 0; BLOCKED[i]; i++) if (contains_ci(line, BLOCKED[i])) return 0;
    // never print the same line twice in one show
    uint32_t h = hash_line(line);
    // never print a line it was taught word for word: only lines it wrote itself
    if (is_known(h)) return 0;
    for (int i = 0; i < ORACLE_RECENT; i++) if (f->recent[i] == h) return 0;
    return 1;
}

void oracle_remember(OracleFilter *f, const char *line) {
    f->recent[f->next++ % ORACLE_RECENT] = hash_line(line);
}
