/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/* Every fill uses distinct blocks. A miss on replay proves an eviction. */
static int all_fit(uint32_t stride, int count)
{
    cache_flush();
    for (int i = 0; i < count; ++i)
        cache_load(i * stride);
    for (int i = 0; i < count; ++i)
        if (!cache_load(i * stride))
            return 0;
    return 1;
}

static int replacement_policy(uint32_t stride, int ways)
{
    if (ways == 1)
        return POLICY_LRU;

    int lru_possible = 1, fifo_possible = 1;
    for (int trial = 0; trial < 64 && (lru_possible || fifo_possible); ++trial) {
        cache_flush();
        for (int i = 0; i < ways; ++i)
            cache_load(i * stride);
        cache_load(0);
        cache_load(ways * stride);

        /* FIFO evicts block 0; LRU evicts block 1. Probe one per trial. */
        int probe = trial % 2;
        int hit = cache_load(probe * stride);
        lru_possible &= hit == (probe == 0);
        fifo_possible &= hit == (probe == 1);
    }
    if (lru_possible)
        return POLICY_LRU;
    if (fifo_possible)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* Skipping all nine possible index bits keeps every block in set 0. */
    uint32_t stride = 1u << (b + 9);
    int ways = 1;
    while (ways < 16 && all_fit(stride, ways + 1))
        ++ways;

    /* The first stride at which E+1 blocks compete for one set gives s. */
    int s = 1;
    while (s < 9 && all_fit(1u << (b + s), ways + 1))
        ++s;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = replacement_policy(1u << (b + s), ways);
    report(b, s, ways, policy, write_allocate);
}
