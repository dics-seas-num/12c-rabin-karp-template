
#include "search.h"
#include <string.h>

/* Calculate polynomial hash */
uint64_t rk_hash(const unsigned char *data, size_t length)
{
    uint64_t hash = 0;

    for (size_t i = 0; i < length; i++) {
        hash = (hash * RK_BASE + data[i]) % RK_MOD;
    }

    return hash;
}

/* Update rolling hash */
uint64_t rk_roll(uint64_t current, unsigned char outgoing,
                 unsigned char incoming, uint64_t high_power)
{
    uint64_t removed = ((uint64_t)outgoing * high_power) % RK_MOD;

    uint64_t hash = (current + RK_MOD - removed) % RK_MOD;

    hash = (hash * RK_BASE + incoming) % RK_MOD;

    return hash;
}

/* Search all pattern occurrences using Rabin-Karp */
int search_all(const unsigned char *text, size_t n,
               const unsigned char *pattern, size_t m,
               match_fn emit, void *context)
{
    if (m == 0 || pattern == NULL || emit == NULL ||
        (n > 0 && text == NULL)) {
        return SEARCH_BAD_ARGUMENT;
    }

    if (n == 0 || m > n) {
        return SEARCH_OK;
    }

    uint64_t pattern_hash = rk_hash(pattern, m);
    uint64_t window_hash = rk_hash(text, m);

    uint64_t high_power = 1;

    for (size_t i = 1; i < m; i++) {
        high_power = (high_power * RK_BASE) % RK_MOD;
    }

    size_t last_position = n - m;

    for (size_t i = 0; ; i++) {

        if (window_hash == pattern_hash) {
            if (memcmp(text + i, pattern, m) == 0) {
                if (emit(i, context) != 0) {
                    return SEARCH_OUTPUT_ERROR;
                }
            }
        }

        if (i == last_position) {
            break;
        }

        window_hash = rk_roll(
            window_hash,
            text[i],
            text[i + m],
            high_power
        );
    }

    return SEARCH_OK;
}
