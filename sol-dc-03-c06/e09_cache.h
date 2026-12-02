/* e09_cache.h: una cache di capacita' fissa che ricorda le ultime parole usate
 * con il loro significato. Quando e' piena e arriva una parola nuova, butta
 * quella usata meno di recente. "Usare" una parola vuol dire metterla o
 * cercarla e trovarla. La cache tiene COPIE della parola e del significato:
 * le stringhe passate restano di chi chiama. Nei costi n e' il numero di
 * parole in cache, che non supera la capacita'. */
#ifndef E09_CACHE_H
#define E09_CACHE_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Cache Cache;              /* tipo opaco: la lista sta nel sorgente */

/* Che cosa fare di ogni voce durante una visita. */
typedef void (*VisitaVoce)(const char *parola, const char *significato, void *ctx);

/* Una cache vuota che tiene al piu' capacita' parole. NULL se capacita' e' 0
 * o se manca la memoria. E' del chiamante: cache_free. */
Cache *cache_new(size_t capacita);

/* Libera la cache con tutte le sue voci. Accetta NULL. */
void cache_free(Cache *c);

/* Il significato della parola, o NULL se non e' in cache. Se c'e', la parola
 * diventa la piu' recente (per questo la cache non e' const).
 * Il significato e' IN PRESTITO: la stringa resta della cache e vale fino
 * alla prossima cache_metti o alla cache_free, che possono liberarla. Altre
 * cache_cerca non la toccano. Chi ne ha bisogno piu' a lungo la copia.
 * Costo: lineare. */
const char *cache_cerca(Cache *c, const char *parola);

/* Mette la parola con il suo significato come piu' recente. Se la parola
 * c'e' gia' ne sostituisce il significato; altrimenti, se la cache e' piena,
 * butta prima la parola usata meno di recente. false, e la cache resta
 * com'era, se manca la memoria. Dopo questa chiamata i significati avuti in
 * prestito non valgono piu'. Costo: lineare. */
bool cache_metti(Cache *c, const char *parola, const char *significato);

/* Chiama f su ogni voce, dalla piu' recente alla meno recente, senza
 * cambiarne l'ordine. Le stringhe restano della cache. Durante la visita la
 * cache non va modificata. */
void cache_per_ognuno(const Cache *c, VisitaVoce f, void *ctx);

size_t cache_quanti(const Cache *c);     /* costante */
size_t cache_capacita(const Cache *c);   /* costante */

#endif /* E09_CACHE_H */
