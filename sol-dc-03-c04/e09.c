/*
 * Esercizio 4.9 - Lo sportello
 *
 * Un ufficio con S sportelli e una sola fila, simulato per 480 minuti. A ogni
 * minuto arriva un cliente con probabilita' p; servirlo richiede da 2 a 6
 * minuti, a caso. Per S da 1 a 4 il programma stampa quanti clienti sono
 * stati serviti, l'attesa media e massima in fila e la lunghezza massima
 * della fila; a parte, chi alla chiusura e' ancora in fila.
 *
 *     $ ./bin/e09 [p] [seme]          (0.5 e 2026 se mancano)
 *
 * Scelte: nella fila c'e' solo il minuto d'arrivo di ciascun cliente, e ogni
 * sportello e' un intero: fra quanti minuti si libera. La fila e' un anello
 * di capacita' fissa, 480: arriva al piu' un cliente al minuto, quindi non
 * puo' riempirsi. A ogni minuto succedono tre cose, in quest'ordine: gli
 * sportelli occupati avanzano di un minuto, arriva (forse) un cliente, gli
 * sportelli liberi chiamano. Uno sportello che si libera chiama quindi nello
 * stesso minuto, e chi arriva e trova uno sportello libero aspetta zero
 * minuti. "Servito" e' chi e' stato chiamato a uno sportello entro la
 * chiusura, anche se il servizio finisce dopo: la sua attesa in fila e'
 * nota, ed e' quella che si misura.
 *
 * Il generatore di numeri casuali e' scritto qui (rand cambia da un sistema
 * all'altro) e ce ne sono due, partiti dallo stesso seme: uno decide gli
 * arrivi, l'altro le durate. Con uno solo "lo stesso seme" non basterebbe a
 * confrontare i quattro uffici: le durate si estraggono quando un cliente
 * viene chiamato, cioe' in momenti diversi al variare di S, e da li' in poi
 * anche gli arrivi sarebbero diversi. Con due, i clienti sono gli stessi
 * nelle quattro simulazioni: stessi minuti d'arrivo e, dato che si esce
 * nell'ordine d'entrata, stessa durata per lo stesso cliente.
 *
 * Errore tipico evitato: chi e' ancora in fila alla chiusura. La media delle
 * attese e' calcolata sui serviti, e con uno sportello solo chi ha aspettato
 * di piu' non e' fra loro: e' ancora in fila. Per questo la seconda tabella
 * dice quanti sono e da quanto aspettano, e serviti + in fila da' gli arrivi.
 */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MINUTI          480
#define SPORTELLI_MAX   4
#define DURATA_MIN      2
#define DURATA_MAX      6
#define P_PREDEFINITA   0.5
#define SEME_PREDEFINITO 2026

/* ---- il generatore di numeri casuali ---- */

typedef struct {
    uint64_t stato;
} Caso;

/* un generatore congruenziale a 64 bit, di cui si usano i 32 bit alti */
static uint32_t caso_prossimo(Caso *c) {
    c->stato = c->stato * 6364136223846793005u + 1442695040888963407u;
    return (uint32_t)(c->stato >> 32);
}

static Caso caso_new(uint64_t seme, uint64_t serie) {
    Caso c = { .stato = seme ^ (serie * 0x9E3779B97F4A7C15u) };
    caso_prossimo(&c);           /* i primi valori risentono troppo del seme */
    caso_prossimo(&c);
    return c;
}

/* un numero in [0, 1) */
static double caso_frazione(Caso *c) {
    return caso_prossimo(c) / 4294967296.0;      /* 2^32 */
}

/* un intero fra min e max, compresi */
static int caso_fra(Caso *c, int min, int max) {
    return min + (int)(caso_frazione(c) * (max - min + 1));
}

/* ---- la fila: un anello di minuti d'arrivo ---- */

typedef struct {
    int dati[MINUTI];
    size_t testa, n;
} Fila;

static bool fila_metti(Fila *f, int minuto) {
    if (f->n == MINUTI) return false;
    f->dati[(f->testa + f->n) % MINUTI] = minuto;
    f->n++;
    return true;
}

static bool fila_togli(Fila *f, int *minuto) {
    if (f->n == 0) return false;
    *minuto = f->dati[f->testa];
    f->testa = (f->testa + 1) % MINUTI;
    f->n--;
    return true;
}

/* ---- la simulazione ---- */

typedef struct {
    int arrivati;
    int serviti;                 /* chiamati a uno sportello entro la chiusura */
    long attesa_somma;           /* dei serviti, in minuti */
    int attesa_max;
    size_t fila_max;
    int in_fila;                 /* ancora in fila alla chiusura */
    long in_fila_somma;          /* da quanto aspettano, in tutto */
    int in_fila_max;             /* e chi aspetta da piu' tempo */
    int allo_sportello;          /* chiamati, ma non ancora usciti */
} Esito;

static Esito simula(int sportelli, double p, uint64_t seme) {
    Caso arrivi = caso_new(seme, 1);
    Caso durate = caso_new(seme, 2);
    Fila fila = { .testa = 0, .n = 0 };
    int libero_fra[SPORTELLI_MAX] = { 0 };       /* 0: lo sportello e' libero */
    Esito e = { 0 };

    for (int minuto = 0; minuto < MINUTI; minuto++) {
        /* 1. e' passato un minuto: chi stava servendo e' piu' vicino alla fine */
        for (int s = 0; s < sportelli; s++)
            if (libero_fra[s] > 0) libero_fra[s]--;

        /* 2. l'arrivo */
        if (caso_frazione(&arrivi) < p) {
            bool entrato = fila_metti(&fila, minuto);
            assert(entrato);                     /* uno al minuto: c'e' posto */
            (void)entrato;
            e.arrivati++;
        }
        if (fila.n > e.fila_max) e.fila_max = fila.n;

        /* 3. ogni sportello libero chiama il primo della fila */
        for (int s = 0; s < sportelli; s++) {
            int arrivo;
            if (libero_fra[s] > 0 || !fila_togli(&fila, &arrivo)) continue;
            int attesa = minuto - arrivo;
            e.serviti++;
            e.attesa_somma += attesa;
            if (attesa > e.attesa_max) e.attesa_max = attesa;
            libero_fra[s] = caso_fra(&durate, DURATA_MIN, DURATA_MAX);
        }
    }

    /* la chiusura: chi e' rimasto in fila, e da quanto; e gli sportelli che
     * nell'ultimo minuto stavano ancora servendo */
    int arrivo;
    while (fila_togli(&fila, &arrivo)) {
        int attesa = MINUTI - arrivo;
        e.in_fila++;
        e.in_fila_somma += attesa;
        if (attesa > e.in_fila_max) e.in_fila_max = attesa;
    }
    for (int s = 0; s < sportelli; s++)
        if (libero_fra[s] > 0) e.allo_sportello++;
    return e;
}

static double media(long somma, int quanti) {
    return quanti == 0 ? 0.0 : (double)somma / quanti;
}

/* ---- gli argomenti ---- */

static bool leggi_p(const char *s, double *p) {
    char *fine;
    double v = strtod(s, &fine);
    if (fine == s || *fine != '\0' || !(v >= 0.0 && v <= 1.0)) return false;
    *p = v;
    return true;
}

static bool leggi_seme(const char *s, uint64_t *seme) {
    if (*s < '0' || *s > '9') return false;
    char *fine;
    unsigned long long v = strtoull(s, &fine, 10);
    if (*fine != '\0') return false;
    *seme = v;
    return true;
}

int main(int argc, char *argv[]) {
    double p = P_PREDEFINITA;
    uint64_t seme = SEME_PREDEFINITO;
    if (argc > 3 || (argc >= 2 && !leggi_p(argv[1], &p))
                 || (argc == 3 && !leggi_seme(argv[2], &seme))) {
        fprintf(stderr, "uso: %s [p] [seme]   (p fra 0 e 1, %.1f se manca; seme intero, %d se manca)\n",
                argv[0], P_PREDEFINITA, SEME_PREDEFINITO);
        return 2;
    }

    Esito esiti[SPORTELLI_MAX];
    for (int s = 1; s <= SPORTELLI_MAX; s++) esiti[s - 1] = simula(s, p, seme);

    printf("%d minuti, p = %.2f, servizio da %d a %d minuti, seme %llu: %d arrivi\n\n",
           MINUTI, p, DURATA_MIN, DURATA_MAX, (unsigned long long)seme, esiti[0].arrivati);

    printf(" S  serviti  attesa media  attesa max  fila max\n");
    for (int s = 1; s <= SPORTELLI_MAX; s++) {
        const Esito *e = &esiti[s - 1];
        printf("%2d  %7d  %12.1f  %10d  %8zu\n",
               s, e->serviti, media(e->attesa_somma, e->serviti), e->attesa_max, e->fila_max);
    }

    printf("\nAlla chiusura (chi e' in fila non entra nelle attese qui sopra):\n");
    printf(" S  in fila  aspettano in media  il piu' paziente  allo sportello\n");
    for (int s = 1; s <= SPORTELLI_MAX; s++) {
        const Esito *e = &esiti[s - 1];
        assert(e->serviti + e->in_fila == e->arrivati);
        printf("%2d  %7d  %18.1f  %16d  %14d\n",
               s, e->in_fila, media(e->in_fila_somma, e->in_fila), e->in_fila_max,
               e->allo_sportello);
    }
    return 0;
}
