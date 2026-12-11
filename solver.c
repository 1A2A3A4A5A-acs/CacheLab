/*
 * solver.c - Cache Lab Bonus: infer the parameters of a mystery cache.
 *
 * The allowed cache parameters are b in [3, 7], s in [1, 9] and E in
 * {1, 2, 3, 4, 5, 6, 8, 12, 16}.  Addresses are 32 bits.  The probing
 * functions below do not depend on the replacement policy except where
 * the policy itself is being measured.
 */
#include "solver.h"

/* Blocks an address that lies in set 0 for every allowed (b, s). */
#define SAME_SET_SHIFT 16

/* Load n blocks that all share one set and return 1 if they all fit. */
static int same_set_fits(int n)
{
    int i;

    cache_flush();
    for (i = 0; i < n; i++)
        cache_load((uint32_t)i << SAME_SET_SHIFT);
    for (i = 0; i < n; i++) {
        if (!cache_load((uint32_t)i << SAME_SET_SHIFT))
            return 0;
    }
    return 1;
}

/*
 * Load n consecutive blocks and return 1 if all of them are still
 * resident.  They fill the sets round robin, so this succeeds exactly
 * while n <= E * 2^s.
 */
static int consecutive_fits(int n, int b)
{
    int i;

    cache_flush();
    for (i = 0; i < n; i++)
        cache_load((uint32_t)i << b);
    for (i = 0; i < n; i++) {
        if (!cache_load((uint32_t)i << b))
            return 0;
    }
    return 1;
}

/*
 * Pick one line, make it recently used, then force a replacement.  A hit
 * on the picked line means LRU, a miss means FIFO; RANDOM does either,
 * so many trials are needed to tell it from the deterministic policies.
 */
static int find_policy(int E)
{
    int hits = 0;
    int t, r;

    if (E == 1)
        return POLICY_LRU;

    for (t = 0; t < 400; t++) {
        cache_flush();
        for (r = 0; r < E; r++)
            cache_load((uint32_t)r << SAME_SET_SHIFT);
        cache_load(0);
        cache_load((uint32_t)E << SAME_SET_SHIFT);
        if (cache_load(0))
            hits++;
    }
    if (hits == 400)
        return POLICY_LRU;
    if (hits == 0)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = 0, s, E, wa;

    /* The first power-of-two offset that misses ends the first block. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* E is the largest number of same-set blocks that all stay resident. */
    for (E = 16; E > 1; E--) {
        if (same_set_fits(E))
            break;
    }

    /* The whole cache holds E * 2^s blocks; find the largest s that fits. */
    for (s = 9; s > 1; s--) {
        if (consecutive_fits(E << s, b))
            break;
    }

    /* A store miss either brings the block in or leaves the cache alone. */
    cache_flush();
    cache_store(0);
    wa = cache_load(0);

    report(b, s, E, find_policy(E), wa);
}
