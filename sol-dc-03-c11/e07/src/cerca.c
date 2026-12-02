/* La ricerca binaria, nella forma con l'intervallo semiaperto [lo, hi). */
#include "cerca.h"

size_t primo_non_minore(const void *chiave, const void *base, size_t n,
                        size_t dim, ConfrontoCtx cmp, void *ctx) {
    const char *v = base;
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t m = lo + (hi - lo) / 2;
        if (cmp(chiave, v + m * dim, ctx) > 0) lo = m + 1;
        else hi = m;
    }
    return lo;
}

void *cerca_binaria(const void *chiave, const void *base, size_t n, size_t dim,
                    ConfrontoCtx cmp, void *ctx) {
    const char *v = base;
    size_t i = primo_non_minore(chiave, base, n, dim, cmp, ctx);
    if (i < n && cmp(chiave, v + i * dim, ctx) == 0) return (void *)(v + i * dim);
    return NULL;
}
