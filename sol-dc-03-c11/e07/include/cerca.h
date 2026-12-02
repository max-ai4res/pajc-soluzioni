/* Cercare in un array ordinato, di qualunque tipo. */
#ifndef CERCA_H
#define CERCA_H

#include <stddef.h>
#include "confronto.h"

/* L'indice del primo elemento che non e' minore della chiave; n se sono tutti
 * minori. L'array deve essere ordinato secondo cmp, che riceve la chiave e
 * l'indirizzo di un elemento. Costo: logaritmico. */
size_t primo_non_minore(const void *chiave, const void *base, size_t n, size_t dim,
                        ConfrontoCtx cmp, void *ctx);

/* L'indirizzo di un elemento uguale alla chiave, o NULL. Costo: logaritmico. */
void *cerca_binaria(const void *chiave, const void *base, size_t n, size_t dim,
                    ConfrontoCtx cmp, void *ctx);

#endif
