/*
 * Esercizio 4.8 - La coda a due capi
 *
 * Una deque di int su anello che cresce, con deque_metti_davanti,
 * deque_metti_dietro, deque_togli_davanti, deque_togli_dietro: costanti le
 * due che tolgono, costanti in media le due che mettono. Il programma la usa
 * per dire se le righe che legge sono palindrome, ignorando spazi e
 * maiuscole: mette dietro i caratteri della riga, poi ne toglie uno da
 * ciascun capo finche' ce ne sono e li confronta.
 *
 *     $ echo "I topi non avevano nipoti" | ./bin/e08
 *     I topi non avevano nipoti: palindroma
 *
 * Scelte: testa e conteggio n, come nel capitolo; l'ultimo elemento sta in
 * posto(d, n - 1), che con n almeno 1 non scende sotto testa. La crescita
 * raddoppia e ricopia nell'ordine d'uscita, con la testa che torna a 0. La
 * capacita' iniziale si sceglie in deque_new: con 3, 5 o 7 le capacita' sono
 * 3, 6, 12... e non sono mai potenze di due. La riga non viene tenuta in un
 * array: i caratteri vanno nella deque man mano che si leggono, quindi puo'
 * essere lunga quanto vuole. Si ignorano gli spazi (isspace) e le maiuscole
 * delle lettere senza accento; la punteggiatura conta. Prima di leggere, il
 * main esegue le prove della deque: costano niente e non stampano.
 *
 * Errore tipico evitato: mettere davanti sposta la testa INDIETRO di una
 * cella. Gli indici sono size_t: con testa a 0, (testa - 1) % cap vale
 * (2^64 - 1) % cap, che e' giusto solo se cap e' una potenza di due. Qui si
 * va avanti di cap - 1: (testa + cap - 1) % cap. Le prove mettono davanti
 * con la testa a 0 su capacita' 3, 5, 6 e 7, dove la forma sbagliata scrive
 * nella cella sbagliata o fuori dall'array.
 */
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- la deque ---- */

typedef struct {
    int *dati;
    size_t cap;
    size_t testa, n;             /* dove sta il primo, e quanti sono */
} Deque;

/* la cella dell'elemento numero i, contando dal primo */
static size_t posto(const Deque *d, size_t i) {
    return (d->testa + i) % d->cap;
}

/* Una deque vuota con cap posti per cominciare (poi cresce da sola); NULL se
 * cap e' zero o manca la memoria. E' di chi chiama: deque_free. */
Deque *deque_new(size_t cap) {
    if (cap == 0) return NULL;
    Deque *d = malloc(sizeof *d);
    if (d == NULL) return NULL;
    d->dati = malloc(cap * sizeof *d->dati);
    if (d->dati == NULL) {
        free(d);
        return NULL;
    }
    d->cap = cap;
    d->testa = 0;
    d->n = 0;
    return d;
}

void deque_free(Deque *d) {
    if (d == NULL) return;
    free(d->dati);
    free(d);
}

size_t deque_quanti(const Deque *d) { return d->n; }

/* raddoppia la capacita' rimettendo gli elementi in fila dalla cella 0 */
static bool cresci(Deque *d) {
    size_t cap = d->cap * 2;
    int *dati = malloc(cap * sizeof *dati);
    if (dati == NULL) return false;
    for (size_t i = 0; i < d->n; i++)
        dati[i] = d->dati[posto(d, i)];          /* in ordine d'uscita */
    free(d->dati);
    d->dati = dati;
    d->cap = cap;
    d->testa = 0;
    return true;
}

bool deque_metti_dietro(Deque *d, int x) {
    if (d->n == d->cap && !cresci(d)) return false;
    d->dati[posto(d, d->n)] = x;                 /* la prima libera, girando */
    d->n++;
    return true;
}

bool deque_metti_davanti(Deque *d, int x) {
    if (d->n == d->cap && !cresci(d)) return false;
    d->testa = (d->testa + d->cap - 1) % d->cap; /* indietro di uno: avanti di cap - 1 */
    d->dati[d->testa] = x;
    d->n++;
    return true;
}

bool deque_togli_davanti(Deque *d, int *x) {
    if (d->n == 0) return false;
    *x = d->dati[d->testa];
    d->testa = posto(d, 1);
    d->n--;
    return true;
}

bool deque_togli_dietro(Deque *d, int *x) {
    if (d->n == 0) return false;
    *x = d->dati[posto(d, d->n - 1)];            /* n >= 1: non si va sotto testa */
    d->n--;
    return true;
}

/* ---- le prove della deque ---- */

/* Mettere davanti con la testa a 0, senza crescere: il nuovo primo deve
 * finire nell'ultima cella. */
static void prova_davanti_da_zero(size_t cap) {
    Deque *d = deque_new(cap);
    assert(d != NULL);
    int x;
    assert(d->testa == 0);
    assert(deque_metti_davanti(d, 42));
    assert(d->testa == cap - 1 && d->cap == cap);
    assert(deque_togli_dietro(d, &x) && x == 42);
    assert(deque_quanti(d) == 0);
    assert(!deque_togli_davanti(d, &x) && !deque_togli_dietro(d, &x));
    deque_free(d);
}

/* Solo davanti, fino a crescere piu' volte: la testa gira all'indietro, e
 * dopo ogni crescita riparte da 0. Poi si svuota dai due capi. */
static void prova_solo_davanti(size_t cap) {
    Deque *d = deque_new(cap);
    assert(d != NULL);
    int x;
    const int quanti = 100;
    for (int i = 0; i < quanti; i++) {
        assert(deque_metti_davanti(d, i));
        assert(d->testa < d->cap && d->n <= d->cap);
    }
    assert(deque_quanti(d) == (size_t)quanti && d->cap > cap);
    for (int i = 0; i < quanti / 2; i++) {       /* davanti c'e' l'ultimo messo */
        assert(deque_togli_davanti(d, &x) && x == quanti - 1 - i);
        assert(deque_togli_dietro(d, &x) && x == i);
    }
    assert(deque_quanti(d) == 0);
    deque_free(d);
}

/* I due capi alternati: i negativi davanti e i positivi dietro, quindi la
 * deque deve contenere -k ... -2 -1 0 1 2 ... k, e si controlla togliendo
 * dai due capi. */
static void prova_due_capi(size_t cap) {
    Deque *d = deque_new(cap);
    assert(d != NULL);
    int x;
    const int k = 40;
    assert(deque_metti_dietro(d, 0));
    for (int i = 1; i <= k; i++) {
        assert(deque_metti_davanti(d, -i));
        assert(deque_metti_dietro(d, i));
        if (i % 7 == 0) {                        /* ogni tanto esce e rientra */
            assert(deque_togli_davanti(d, &x) && x == -i);
            assert(deque_togli_dietro(d, &x) && x == i);
            assert(deque_metti_dietro(d, i));
            assert(deque_metti_davanti(d, -i));
        }
        assert(d->testa < d->cap && d->n == (size_t)(2 * i + 1));
    }
    for (int i = k; i >= 1; i--) {
        assert(deque_togli_davanti(d, &x) && x == -i);
        assert(deque_togli_dietro(d, &x) && x == i);
    }
    assert(deque_togli_dietro(d, &x) && x == 0);
    assert(deque_quanti(d) == 0);
    deque_free(d);
}

/* Usata come coda senza mai crescere: entra dietro, esce davanti, e gli
 * indici fanno molti giri; poi lo stesso nell'altro verso. */
static void prova_giri(size_t cap) {
    Deque *d = deque_new(cap);
    assert(d != NULL);
    int x;
    for (int i = 0; i < (int)(10 * cap + 1); i++) {
        assert(deque_metti_dietro(d, i));
        assert(deque_togli_davanti(d, &x) && x == i);
    }
    for (int i = 0; i < (int)(10 * cap + 1); i++) {
        assert(deque_metti_davanti(d, i));
        assert(deque_togli_dietro(d, &x) && x == i);
    }
    assert(d->cap == cap && deque_quanti(d) == 0);
    deque_free(d);
}

static void prove(void) {
    const size_t capacita[] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    assert(deque_new(0) == NULL);
    for (size_t i = 0; i < sizeof capacita / sizeof capacita[0]; i++) {
        prova_davanti_da_zero(capacita[i]);
        prova_solo_davanti(capacita[i]);
        prova_due_capi(capacita[i]);
        prova_giri(capacita[i]);
    }
}

/* ---- le palindrome ---- */

typedef enum { RIGA_FINE, RIGA_VUOTA, RIGA_LETTA, RIGA_MEMORIA } EsitoRiga;

/* Legge una riga: la ricopia su stdout (senza l'a capo) e ne mette dietro
 * alla deque, che deve essere vuota, i caratteri che contano: non gli spazi,
 * e le lettere in minuscolo. RIGA_VUOTA se non ne conteneva nessuno. */
static EsitoRiga leggi_riga(FILE *f, Deque *d) {
    int ch;                      /* int, non char: deve poter valere EOF */
    bool qualcosa = false;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {
        qualcosa = true;
        putchar(ch);
        if (isspace(ch)) continue;
        if (!deque_metti_dietro(d, tolower(ch))) return RIGA_MEMORIA;
    }
    if (ch == EOF && !qualcosa) return RIGA_FINE;
    return deque_quanti(d) == 0 ? RIGA_VUOTA : RIGA_LETTA;
}

/* Toglie un carattere da ciascun capo finche' ce ne sono; alla fine la deque
 * e' vuota comunque. Con un numero dispari di caratteri quello di mezzo
 * resta solo, e non ha nessuno con cui confrontarsi. */
static bool palindroma(Deque *d) {
    bool uguali = true;
    int primo, ultimo;
    while (deque_togli_davanti(d, &primo)) {
        if (!deque_togli_dietro(d, &ultimo)) break;      /* era quello di mezzo */
        if (primo != ultimo) uguali = false;             /* si continua, per svuotare */
    }
    return uguali;
}

int main(void) {
    prove();

    Deque *d = deque_new(5);
    if (d == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 1;
    }
    for (;;) {
        EsitoRiga esito = leggi_riga(stdin, d);
        if (esito == RIGA_FINE) break;
        if (esito == RIGA_MEMORIA) {
            fprintf(stderr, "\nmemoria esaurita\n");
            deque_free(d);
            return 1;
        }
        if (esito == RIGA_VUOTA) printf("\n");           /* solo spazi: niente da dire */
        else printf(": %s\n", palindroma(d) ? "palindroma" : "non palindroma");
    }
    deque_free(d);
    return 0;
}
