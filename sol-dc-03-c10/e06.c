/*
 * Esercizio 10.6 - Misure su file
 *
 * misure_salva scrive in un file binario il numero n seguito da n valori
 * double; misure_carica restituisce un array allocato con i valori letti. Il
 * programma genera mille misure, le salva, le ricarica, controlla che siano
 * identiche byte per byte e ne stampa media, minimo e massimo.
 *
 *     ./bin/e06                         genera, salva in misure.dat, ricarica,
 *                                       confronta, e alla fine toglie il file
 *     ./bin/e06 salva misure.dat 50     salva 50 misure e lascia il file
 *     ./bin/e06 carica misure.dat       carica un file e ne stampa i numeri
 *
 * Il formato del file:
 *
 *     0     4    quante misure seguono (uint32_t)
 *     4   8*n    le misure, un double di otto byte ciascuna
 *
 * Scelte: il numero davanti e' un uint32_t e non un size_t, perche' cio' che
 * va nel file ha una larghezza dichiarata. Numero e misure sono scritti con
 * fwrite cosi' come stanno in memoria, nell'ordine dei byte di questa
 * macchina: e' un file che lo stesso programma rilegge sulla stessa macchina,
 * non un formato da scambiare (per quello servirebbero una firma, una versione
 * e un ordine dichiarato). Le misure vanno nel file con una sola fwrite e ne
 * escono con una sola fread: di entrambe si guarda il valore di ritorno, che
 * e' il numero di ELEMENTI trasferiti, e si guarda anche fclose, perche' in
 * scrittura un disco pieno puo' farsi vivo solo li'. La lunghezza del file
 * deve essere esattamente 4 + 8*n: un file piu' corto e' troncato, uno piu'
 * lungo non e' quello che dichiara di essere, e si rifiutano entrambi.
 * misure_carica restituisce NULL se fallisce, e il motivo sta in
 * misure_esito, alla maniera di errno; con zero misure restituisce comunque un
 * array valido (di un elemento, da non leggere), cosi' NULL vuol dire soltanto
 * errore.
 *
 * Errore tipico evitato: allocare cio' che dice il file. Il numero n viene dal
 * file, e un file rovinato puo' dichiarare quattro miliardi di misure. Prima
 * di chiamare malloc si misura il file (fseek in fondo e ftell) e si confronta
 * n con le misure che quella lunghezza puo' davvero contenere: la malloc
 * arriva solo dopo, e chiede al piu' quanto il file e' lungo.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_PROVA "misure.dat"
#define QUANTE     1000

typedef enum {
    MISURE_OK,
    MISURE_APERTURA,        /* il file non si apre */
    MISURE_TRONCATO,        /* non c'e' nemmeno il numero, o mancano misure */
    MISURE_ECCESSO,         /* ci sono piu' byte di quelli dichiarati */
    MISURE_LETTURA,         /* un errore durante la lettura */
    MISURE_MEMORIA
} EsitoMisure;

static EsitoMisure misure_esito = MISURE_OK;     /* il motivo dell'ultimo NULL */

/* Scrive n e poi le n misure. false se qualcosa non e' andato a buon fine. */
static bool misure_salva(const char *percorso, const double *v, size_t n) {
    if (n > UINT32_MAX) return false;            /* non sta nel campo del file */
    FILE *f = fopen(percorso, "wb");
    if (f == NULL) return false;
    uint32_t quante = (uint32_t)n;
    bool ok = fwrite(&quante, sizeof quante, 1, f) == 1
           && fwrite(v, sizeof v[0], n, f) == n;         /* n elementi insieme */
    if (fclose(f) != 0) ok = false;
    if (!ok) remove(percorso);                   /* un file a meta' non serve */
    return ok;
}

/* Restituisce un array allocato con le misure del file, e in *n quante sono.
 * NULL se fallisce: il motivo e' in misure_esito. L'array e' di chi chiama. */
static double *misure_carica(const char *percorso, size_t *n) {
    FILE *f = fopen(percorso, "rb");
    if (f == NULL) {
        misure_esito = MISURE_APERTURA;
        return NULL;
    }
    double *v = NULL;
    uint32_t quante;
    misure_esito = MISURE_LETTURA;               /* finche' non va tutto bene */

    /* quanto e' lungo davvero il file: il cursore in fondo, e si chiede dov'e' */
    long lunghezza = -1;
    if (fseek(f, 0, SEEK_END) == 0) lunghezza = ftell(f);
    if (lunghezza < 0 || fseek(f, 0, SEEK_SET) != 0) goto fine;

    if (lunghezza < (long)sizeof quante || fread(&quante, sizeof quante, 1, f) != 1) {
        misure_esito = MISURE_TRONCATO;
        goto fine;
    }

    /* il numero viene dal file: prima di usarlo si confronta con la realta' */
    uint64_t byte_dati = (uint64_t)lunghezza - sizeof quante;
    uint64_t contenute = byte_dati / sizeof(double);
    if (quante > contenute) {
        misure_esito = MISURE_TRONCATO;
        goto fine;
    }
    if (quante < contenute || byte_dati % sizeof(double) != 0) {
        misure_esito = MISURE_ECCESSO;
        goto fine;
    }

    v = malloc((quante > 0 ? quante : 1) * sizeof *v);
    if (v == NULL) {
        misure_esito = MISURE_MEMORIA;
        goto fine;
    }
    if (fread(v, sizeof v[0], quante, f) != quante) {    /* elementi, non byte */
        free(v);
        v = NULL;
        goto fine;
    }
    *n = quante;
    misure_esito = MISURE_OK;

fine:
    fclose(f);
    return v;
}

static const char *misure_messaggio(EsitoMisure e) {
    switch (e) {
    case MISURE_OK:       return "nessun errore";
    case MISURE_APERTURA: return "non si riesce ad aprirlo";
    case MISURE_TRONCATO: return "e' piu' corto di quanto dichiara";
    case MISURE_ECCESSO:  return "contiene piu' byte di quanti ne dichiara";
    case MISURE_LETTURA:  return "errore di lettura";
    case MISURE_MEMORIA:  return "memoria esaurita";
    }
    return "?";
}

/* ---- il programma ---- */

/* Misure finte ma sempre uguali: temperature fra 18 e 24 gradi. */
static void genera(double *v, size_t n) {
    uint32_t stato = 2027;
    for (size_t i = 0; i < n; i++) {
        stato = stato * 1664525u + 1013904223u;
        v[i] = 18.0 + (double)(stato >> 8) / 16777216.0 * 6.0;
    }
}

static void stampa_numeri(const double *v, size_t n) {
    if (n == 0) {
        printf("nessuna misura\n");
        return;
    }
    double somma = 0, minimo = v[0], massimo = v[0];
    for (size_t i = 0; i < n; i++) {
        somma += v[i];
        if (v[i] < minimo) minimo = v[i];
        if (v[i] > massimo) massimo = v[i];
    }
    printf("%zu misure: media %.3f, minimo %.3f, massimo %.3f\n",
           n, somma / (double)n, minimo, massimo);
}

/* Genera n misure e le salva. Restituisce l'array, da liberare; NULL se fallisce. */
static double *genera_e_salva(const char *percorso, size_t n) {
    double *v = malloc((n > 0 ? n : 1) * sizeof *v);
    if (v == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return NULL;
    }
    genera(v, n);
    if (!misure_salva(percorso, v, n)) {
        fprintf(stderr, "%s: non si riesce a scriverlo\n", percorso);
        free(v);
        return NULL;
    }
    return v;
}

static int comando_carica(const char *percorso) {
    size_t n = 0;
    double *v = misure_carica(percorso, &n);
    if (v == NULL) {
        fprintf(stderr, "%s: %s\n", percorso, misure_messaggio(misure_esito));
        return 1;
    }
    stampa_numeri(v, n);
    free(v);
    return 0;
}

/* genera, salva, ricarica, confronta: e non lascia il file */
static int prova_completa(void) {
    double *scritte = genera_e_salva(FILE_PROVA, QUANTE);
    if (scritte == NULL) return 1;
    printf("salvate %d misure in %s\n", QUANTE, FILE_PROVA);

    int esito = 1;
    size_t n = 0;
    double *lette = misure_carica(FILE_PROVA, &n);
    if (lette == NULL) {
        fprintf(stderr, "%s: %s\n", FILE_PROVA, misure_messaggio(misure_esito));
    } else if (n != QUANTE || memcmp(scritte, lette, n * sizeof lette[0]) != 0) {
        fprintf(stderr, "le misure ricaricate sono diverse da quelle salvate\n");
    } else {
        printf("ricaricate %zu misure: identiche\n", n);
        stampa_numeri(lette, n);
        esito = 0;
    }
    free(lette);
    free(scritte);
    remove(FILE_PROVA);
    return esito;
}

int main(int argc, char *argv[]) {
    if (argc == 1) return prova_completa();

    if (argc == 3 && strcmp(argv[1], "carica") == 0) return comando_carica(argv[2]);

    if ((argc == 3 || argc == 4) && strcmp(argv[1], "salva") == 0) {
        long quante = QUANTE;
        if (argc == 4) {
            char *fine;
            quante = strtol(argv[3], &fine, 10);
            if (fine == argv[3] || *fine != '\0' || quante < 0 || quante > 10000000) {
                fprintf(stderr, "%s: serve un numero di misure fra 0 e 10000000\n", argv[3]);
                return 2;
            }
        }
        double *v = genera_e_salva(argv[2], (size_t)quante);
        if (v == NULL) return 1;
        printf("salvate %ld misure in %s\n", quante, argv[2]);
        free(v);
        return 0;
    }

    fprintf(stderr, "uso: %s\n     %s salva file [quante]\n     %s carica file\n",
            argv[0], argv[0], argv[0]);
    return 2;
}
