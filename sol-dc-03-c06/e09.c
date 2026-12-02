/*
 * Esercizio 6.9 - I piu' recenti
 *
 * Una cache di capacita' fissa che ricorda le ultime N parole cercate con il
 * loro significato, e butta quella usata meno di recente quando serve posto.
 * Il modulo e' in tre file: il contratto (e09_cache.h, tipo opaco),
 * l'implementazione (e09_cache.c) e le prove (e09_test.c, `make test`).
 * Questo main legge parole dallo standard input; ciascuna la cerca in cache
 * e, se manca, la "calcola" con una funzione lenta (la rovescia) e la mette in
 * cache. Alla fine stampa quante ricerche hanno trovato la parola in cache e
 * quante no.
 *
 *     ./bin/e09 [N] [pausa_ms]        N: capacita' (se manca, 4)
 *     printf 'casa mare casa sole luna casa mare\n' | ./bin/e09 3
 *
 * Scelte. La cache e' una lista doppia con sentinella in cui la testa e' la
 * parola piu' recente: usare una parola e' staccare il suo nodo e rimetterlo
 * in testa, e il nodo da buttare e' sempre l'ultimo, il precedente della
 * sentinella. Tutte e due le mosse sono costanti e senza casi ai bordi, ed e'
 * per questo che serve la doppia: staccare un nodo avendone l'indirizzo. La
 * ricerca della parola invece e' lineare (si scorre la lista), e va bene
 * finche' N e' piccolo. La cache tiene copie delle stringhe: il main le passa
 * i suoi buffer, che al giro dopo vengono riscritti. Se la memoria manca in
 * cache_metti la cache resta com'era, e il programma va avanti: una cache e'
 * un aiuto, la parola verra' ricalcolata.
 * La funzione lenta conta le sue chiamate, ed e' quel conto a dire quanto
 * lavoro la cache ha risparmiato. La pausa c'e' ma di solito vale zero, per
 * non rallentare le prove: il secondo argomento la accende (in millisecondi
 * per chiamata), e con 300 la differenza fra una parola calcolata e una
 * trovata si vede a occhio.
 *
 * Errore tipico evitato: tenere il significato prestato oltre il suo tempo.
 * cache_cerca restituisce un puntatore a una stringa che e' della cache, e la
 * prossima cache_metti puo' buttare proprio quella voce. Il contratto dice
 * fino a quando il prestito vale (fino alla prossima cache_metti o
 * cache_free), e il main lo rispetta: il significato trovato viene stampato
 * subito, prima di qualunque altra chiamata, e il puntatore non sopravvive al
 * giro del ciclo. Dentro il modulo, cache_metti alloca la voce nuova PRIMA di
 * buttare la vecchia.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "e09_cache.h"

#define CAPACITA 4               /* se non arriva dalla riga di comando */
#define PAROLA_MAX 64

/* ---- la funzione lenta ---- */

static size_t calcoli = 0;       /* quante volte e' stata chiamata */
static long pausa_ms = 0;        /* quanto "pensa" ogni volta: 0, non aspetta */

/* aspetta tenendo occupato il processore: solo C standard, niente sleep */
static void pausa(long ms) {
    if (ms <= 0) return;
    clock_t fine = clock() + (clock_t)((double)ms * CLOCKS_PER_SEC / 1000.0);
    while (clock() < fine) { /* aspetta */ }
}

/* Il "significato" di una parola: la parola rovesciata, scritta in
 * significato, che deve avere posto per strlen(parola) + 1 caratteri. */
static void calcola(const char *parola, char *significato) {
    calcoli++;
    pausa(pausa_ms);
    size_t lung = strlen(parola);
    for (size_t i = 0; i < lung; i++) significato[i] = parola[lung - 1 - i];
    significato[lung] = '\0';
}

/* ---- il programma ---- */

static void stampa_voce(const char *parola, const char *significato, void *ctx) {
    (void)significato;
    (void)ctx;
    printf(" %s", parola);
}

/* Legge un intero non negativo scritto per intero in testo. */
static bool leggi_numero(const char *testo, long *valore) {
    char *fine;
    *valore = strtol(testo, &fine, 10);
    return fine != testo && *fine == '\0' && *valore >= 0;
}

int main(int argc, char *argv[]) {
    long capacita = CAPACITA;
    if (argc > 3
        || (argc > 1 && (!leggi_numero(argv[1], &capacita) || capacita == 0))
        || (argc > 2 && !leggi_numero(argv[2], &pausa_ms))) {
        fprintf(stderr, "uso: %s [capacita' >= 1] [pausa in ms]\n", argv[0]);
        return 2;
    }

    Cache *cache = cache_new((size_t)capacita);
    if (cache == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 1;
    }

    size_t ricerche = 0, trovate = 0;
    char parola[PAROLA_MAX], significato[PAROLA_MAX];
    while (scanf("%63s", parola) == 1) {
        ricerche++;
        const char *trovato = cache_cerca(cache, parola);        /* in prestito */
        if (trovato != NULL) {
            trovate++;
            printf("%-12s %-12s in cache\n", parola, trovato);   /* usato subito */
        } else {
            calcola(parola, significato);
            printf("%-12s %-12s calcolata\n", parola, significato);
            /* la cache ne fa una copia; se non ci riesce, pazienza */
            if (!cache_metti(cache, parola, significato))
                fprintf(stderr, "memoria esaurita: %s non entra in cache\n", parola);
        }
        /* qui trovato non vale piu': la cache_metti puo' averlo liberato */
    }

    printf("\nricerche: %zu\n", ricerche);
    printf("trovate in cache: %zu\n", trovate);
    printf("non trovate: %zu (chiamate alla funzione lenta: %zu)\n",
           ricerche - trovate, calcoli);
    printf("in cache (%zu su %zu), dalla piu' recente:",
           cache_quanti(cache), cache_capacita(cache));
    cache_per_ognuno(cache, stampa_voce, NULL);
    printf("\n");

    cache_free(cache);
    return 0;
}
