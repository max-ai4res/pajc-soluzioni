/*
 * Esercizio 7.6 - Le due ricerche a confronto
 *
 * La ricerca sequenziale e la ricerca binaria su un array di int, ciascuna con
 * un contatore dei confronti. Il programma riempie un array di n elementi con
 * i multipli di 3 (0, 3, 6, ...), con n letto dalla riga di comando, cerca
 * tutti i numeri da 0 al massimo dell'array con entrambe, controlla che diano
 * sempre la stessa risposta e stampa il numero medio e massimo di confronti:
 *
 *     ./bin/e06 1000
 *
 * Esce con 0 se le due ricerche sono sempre d'accordo, 1 se non lo sono, 2 se
 * l'argomento non va bene.
 *
 * Scelte: il contatore non e' una variabile globale, e' di chi misura e arriva
 * per indirizzo, uno per ricerca. Due numeri su tre non sono multipli di 3:
 * la prova copre sia le chiavi che ci sono sia quelle che non ci sono, e per
 * queste la sequenziale paga sempre il massimo, n. Quando la chiave c'e' i
 * valori sono tutti diversi, quindi le due ricerche devono dare anche lo
 * stesso indice. Il programma fa circa 3n ricerche sequenziali da n confronti:
 * il suo costo e' quadratico, e oltre qualche decina di migliaia di elementi
 * si fa aspettare (e' la sequenziale ripetuta, non la binaria).
 *
 * Errore tipico evitato: contare un confronto come due. Nella binaria le righe
 * v[m] == x e v[m] < x guardano lo stesso elemento: sono le due meta' di un
 * solo confronto a tre vie (minore, uguale, maggiore). Il contatore sale una
 * volta per giro, cioe' una volta per elemento guardato, e nella sequenziale
 * allo stesso modo: una volta per elemento guardato. Contando le due righe
 * separatamente la binaria sembrerebbe costare il doppio.
 */
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* dal primo all'ultimo; un confronto per ogni elemento guardato */
static bool cerca_sequenziale(const int *v, size_t n, int x, size_t *dove,
                              uint64_t *confronti) {
    for (size_t i = 0; i < n; i++) {
        (*confronti)++;
        if (v[i] == x) { *dove = i; return true; }
    }
    return false;
}

/* per dimezzamenti, su un array ordinato; un confronto (a tre vie) per giro */
static bool cerca_binaria_int(const int *v, size_t n, int x, size_t *dove,
                              uint64_t *confronti) {
    size_t lo = 0, hi = n;                   /* si cerca in [lo, hi) */
    while (lo < hi) {
        size_t m = lo + (hi - lo) / 2;       /* la cella di mezzo */
        (*confronti)++;                      /* v[m] contro x: una volta sola */
        if (v[m] == x) { *dove = m; return true; }
        if (v[m] < x) lo = m + 1;            /* x, se c'e', sta a destra di m */
        else hi = m;                         /* x, se c'e', sta a sinistra di m */
    }
    return false;                            /* l'intervallo e' vuoto */
}

/* Legge la dimensione: un intero senza segno, e tale che 3 * (n - 1) stia in
 * un int. false se il testo non e' un numero o e' troppo grande. */
static bool leggi_dimensione(const char *testo, size_t *n) {
    if (testo[0] < '0' || testo[0] > '9') return false;      /* niente segni */
    char *fine;
    errno = 0;
    unsigned long long valore = strtoull(testo, &fine, 10);
    if (errno != 0 || *fine != '\0') return false;
    if (valore > (unsigned long long)(INT_MAX / 3)) return false;
    *n = (size_t)valore;
    return true;
}

int main(int argc, char *argv[]) {
    size_t n;
    if (argc != 2 || !leggi_dimensione(argv[1], &n)) {
        fprintf(stderr, "uso: %s dimensione   (da 0 a %d)\n", argv[0], INT_MAX / 3);
        return 2;
    }
    if (n == 0) {                            /* niente array, niente massimo */
        size_t dove;
        uint64_t c = 0;
        bool s = cerca_sequenziale(NULL, 0, 0, &dove, &c);
        bool b = cerca_binaria_int(NULL, 0, 0, &dove, &c);
        printf("array vuoto: nessuna delle due trova niente (%s), in %llu confronti\n",
               !s && !b ? "d'accordo" : "IN DISACCORDO", (unsigned long long)c);
        return !s && !b ? 0 : 1;
    }

    int *v = malloc(n * sizeof *v);
    if (v == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 2;
    }
    for (size_t i = 0; i < n; i++) v[i] = (int)(3 * i);
    int massimo = v[n - 1];

    uint64_t tot_seq = 0, tot_bin = 0;       /* la somma dei confronti */
    uint64_t max_seq = 0, max_bin = 0;       /* la ricerca piu' costosa */
    uint64_t ricerche = 0, trovati = 0, diversi = 0;

    for (int x = 0; x <= massimo; x++) {
        size_t dove_seq = 0, dove_bin = 0;
        uint64_t c_seq = 0, c_bin = 0;       /* i confronti di questa ricerca */
        bool seq = cerca_sequenziale(v, n, x, &dove_seq, &c_seq);
        bool bin = cerca_binaria_int(v, n, x, &dove_bin, &c_bin);

        if (seq != bin || (seq && dove_seq != dove_bin)) {
            if (diversi == 0) printf("DISACCORDO cercando %d\n", x);
            diversi++;
        }
        if (seq) trovati++;
        ricerche++;
        tot_seq += c_seq;
        tot_bin += c_bin;
        if (c_seq > max_seq) max_seq = c_seq;
        if (c_bin > max_bin) max_bin = c_bin;
    }
    free(v);

    printf("%zu elementi (i multipli di 3 da 0 a %d), %llu ricerche: %llu trovati, %llu assenti\n",
           n, massimo, (unsigned long long)ricerche, (unsigned long long)trovati,
           (unsigned long long)(ricerche - trovati));
    printf("%-12s %14s %10s\n", "confronti", "media", "massimo");
    printf("%-12s %14.2f %10llu\n", "sequenziale", (double)tot_seq / (double)ricerche,
           (unsigned long long)max_seq);
    printf("%-12s %14.2f %10llu\n", "binaria", (double)tot_bin / (double)ricerche,
           (unsigned long long)max_bin);
    if (diversi > 0) {
        printf("le due ricerche NON sono d'accordo in %llu casi\n",
               (unsigned long long)diversi);
        return 1;
    }
    printf("le due ricerche danno sempre la stessa risposta\n");
    return 0;
}
