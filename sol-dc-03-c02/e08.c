/*
 * Esercizio 2.8 - Lo stesso insieme, un'altra forma
 *
 * e08_insieme.c riscrive il modulo Insieme con l'array ordinato. L'header e'
 * ancora e07_insieme.h e le prove sono ancora e07_test.c, senza una riga
 * cambiata: il Makefile collega le stesse prove una volta a e07_insieme.c
 * (bin/e07_test) e una volta a e08_insieme.c (bin/e08_test). Allo stesso modo
 * questo programma diventa due eseguibili, bin/e08_sparso e bin/e08_ordinato,
 * che differiscono solo per il sorgente dell'insieme collegato (e per la
 * scritta FORMA, passata dal Makefile). `make confronta` li esegue entrambi.
 *
 * Il contatore dei confronti: insieme_confronti e' dichiarata in un header a
 * parte, e08_confronti.h, perche' e' uno strumento di misura, non una promessa
 * dell'insieme: chi usa l'insieme non la vede, ed e07_insieme.h resta com'e'.
 * La definiscono tutti e due i sorgenti. Il contatore e' una variabile static
 * del modulo, non un campo della struct: insieme_contiene riceve un
 * const Insieme * e non potrebbe incrementarlo. Conta un confronto per ogni
 * elemento dell'array messo a confronto con il valore cercato; per misurare
 * un tratto si fa la differenza fra due letture.
 *
 * Il programma mette i numeri pari da 2 a 4000 in ordine sparso (una
 * mescolata con un generatore scritto qui, cosi' i numeri sono gli stessi a
 * ogni esecuzione e su ogni macchina) e poi cerca tutti i numeri da 1 a 4000:
 * duemila ci sono, duemila no. Risultato:
 *
 *     array non ordinato   inserimento  1999000   ricerca  6001000
 *     array ordinato       inserimento  1000389   ricerca  4002000
 *
 * - Inserimento: ogni numero e' nuovo. L'array non ordinato deve guardare
 *   tutti gli elementi per escluderlo (0 + 1 + ... + 1999 = 1999000);
 *   quello ordinato si ferma al primo piu' grande, in media a meta' strada:
 *   circa la meta' dei confronti. (Non si vedono qui gli spostamenti che
 *   l'array ordinato fa per aprire il posto: sono copie, non confronti.)
 * - Ricerca dei pari, che ci sono: le due forme fanno lo stesso lavoro,
 *   1 + 2 + ... + 2000 = 2001000 confronti. Chi trova si ferma dove trova,
 *   in media a meta' array, ordinato o no: fermarsi al primo piu' grande non
 *   gli serve.
 * - Ricerca dei dispari, che non ci sono: e' qui la differenza. L'array non
 *   ordinato li guarda tutti e 2000 ogni volta (2000 * 2000 = 4000000);
 *   quello ordinato si ferma al primo piu' grande, e per il dispari 2k - 1
 *   e' il k-esimo elemento: di nuovo 2001000. In totale 6001000 contro
 *   4002000.
 * - In entrambe le forme raddoppiando i numeri i confronti quadruplicano:
 *   l'andamento resta lineare per operazione e quadratico in totale. Per
 *   cambiarlo bisogna sfruttare l'ordine in un altro modo (la ricerca binaria).
 *
 * Errore tipico evitato: prove che conoscono la forma. Con l'array non
 * ordinato sarebbe stato facile verificare "l'ultimo aggiunto sta in fondo" o
 * leggere un campo della struct; quelle prove sarebbero cadute qui senza che
 * il modulo avesse rotto alcuna promessa. e07_test.c chiede solo cio' che
 * l'header promette (chi c'e', quanti sono, che cosa risponde ogni funzione
 * ai bordi) e per questo passa identico con le due rappresentazioni.
 */
#include <stdint.h>
#include <stdio.h>

#include "e07_insieme.h"
#include "e08_confronti.h"

#ifndef FORMA
#define FORMA "insieme"          /* il Makefile dice quale sorgente ha collegato */
#endif

enum { PARI = 2000, MASSIMO = 2 * PARI };        /* i pari da 2 a 4000 */

/* un generatore congruenziale: stesso inizio, stessa sequenza, dovunque */
static uint32_t prossimo(uint32_t *stato) {
    *stato = *stato * 1664525u + 1013904223u;
    return *stato >> 16;
}

/* i numeri pari da 2 a 2n in ordine sparso */
static void pari_sparsi(int v[], size_t n, uint32_t inizio) {
    uint32_t stato = inizio;
    for (size_t i = 0; i < n; i++) v[i] = 2 * ((int)i + 1);
    for (size_t i = n; i > 1; i--) {
        size_t j = prossimo(&stato) % i;
        int t = v[i - 1];
        v[i - 1] = v[j];
        v[j] = t;
    }
}

int main(void) {
    static int numeri[PARI];
    pari_sparsi(numeri, PARI, 2027);

    Insieme *s = insieme_new();
    if (s == NULL) {
        fprintf(stderr, "memoria finita\n");
        return 1;
    }

    size_t prima = insieme_confronti();
    for (size_t i = 0; i < PARI; i++) {
        if (!insieme_aggiungi(s, numeri[i])) {       /* sono tutti diversi: e' la memoria */
            fprintf(stderr, "memoria finita\n");
            insieme_free(s);
            return 1;
        }
    }
    size_t inserimento = insieme_confronti() - prima;

    prima = insieme_confronti();
    size_t trovati = 0;
    for (int x = 1; x <= MASSIMO; x++)               /* meta' ci sono, meta' no */
        if (insieme_contiene(s, x)) trovati++;
    size_t ricerca = insieme_confronti() - prima;

    printf("%-20s inserimento %8zu   ricerca %8zu\n", FORMA, inserimento, ricerca);
    if (trovati != PARI) printf("ERRORE: trovati %zu numeri, dovevano essere %d\n", trovati, PARI);

    insieme_free(s);
    return trovati == PARI ? 0 : 1;
}
