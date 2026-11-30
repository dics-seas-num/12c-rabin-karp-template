#include "search.h"

#include <string.h>

/* Horner-ийн арга: h = (h*BASE + byte) mod MOD.
 * h < MOD (~1e9) тул h*256 + 255 нь uint64_t-д багтана. O(length).
 */
uint64_t rk_hash(const unsigned char *data, size_t length)
{
    uint64_t h = 0;
    for (size_t i = 0; i < length; ++i)
        h = (h * RK_BASE + data[i]) % RK_MOD;
    return h;
}

/* Цонхыг нэг байтаар шилжүүлнэ, O(1).
 * outgoing*high_power-ийг хасахдаа MOD нэмж сөрөг болохоос сэргийлнэ.
 */
uint64_t rk_roll(uint64_t current, unsigned char outgoing,
                 unsigned char incoming, uint64_t high_power)
{
    uint64_t removed = ((uint64_t)outgoing * high_power) % RK_MOD;
    uint64_t h = (current + RK_MOD - removed) % RK_MOD;
    return (h * RK_BASE + incoming) % RK_MOD;
}

/* Rabin-Karp: hash таарсан цонх бүрийг memcmp-ээр баталгаажуулна.
 * Hash ба шилжилт O(n+m), баталгаажуулалт O(H*m), хамгийн муу O(n*m).
 * Нэмэлт санах ой O(1).
 */
int search_all(const unsigned char *text, size_t n,
               const unsigned char *pattern, size_t m,
               match_fn emit, void *context)
{
    if (m == 0 || pattern == NULL || emit == NULL || (n > 0 && text == NULL))
        return SEARCH_BAD_ARGUMENT;
    if (m > n)
        return SEARCH_OK;

    uint64_t high_power = 1;                 /* BASE^(m-1) mod MOD */
    for (size_t i = 1; i < m; ++i)
        high_power = (high_power * RK_BASE) % RK_MOD;

    uint64_t pattern_hash = rk_hash(pattern, m);
    uint64_t window_hash = rk_hash(text, m);

    for (size_t start = 0;; ++start) {
        if (window_hash == pattern_hash &&
            memcmp(text + start, pattern, m) == 0) {   /* collision-оос хамгаална */
            if (emit(start, context) != 0)
                return SEARCH_OUTPUT_ERROR;
        }
        if (start == n - m)
            break;
        window_hash = rk_roll(window_hash, text[start], text[start + m],
                              high_power);
    }
    return SEARCH_OK;
}
