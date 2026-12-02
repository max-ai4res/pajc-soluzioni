/*
 * Esercizio 4.6 - La coda di interi, con le prove
 *
 * Una coda di int su anello di capacita' fissa, scelta alla creazione:
 * coda_new(cap), coda_free, coda_metti, coda_togli, coda_primo (legge senza
 * togliere), coda_quanti, coda_piena. Il main e' il programma di prove: non
 * legge niente, e se arriva in fondo stampa "tutto bene".
 *
 * Scelte: la struct e' quella del capitolo, testa e conteggio n; la formula
 * dell'anello sta in un punto solo, la funzione posto. Quando e' piena la coda
 * rifiuta: coda_metti risponde false e non cambia niente. coda_new(0) risponde
 * NULL: una coda senza celle non serve, e con cap a zero il resto sarebbe una
 * divisione per zero. La coda e' di chi la crea, che la libera con coda_free.
 *
 * Errore tipico evitato: le prove che non girano. Mettere cinque elementi in
 * un anello da otto e toglierli non passa mai dal bordo, e la formula con il
 * resto potrebbe mancare del tutto. Qui ogni prova e' ripetuta per le
 * capacita' 1, 2, 3, 4, 5, 6, 7, 8 e 13 (non solo potenze di due) e fa fare
 * agli indici molti giri: con la coda piena, con la coda quasi vuota e con un
 * riempimento che sale e scende. Dopo ogni operazione si controlla anche che
 * testa sia rimasta dentro l'array.
 */
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- la coda ---- */

typedef struct {
    int *dati;
    size_t cap;
    size_t testa, n;             /* dove sta il primo, e quanti sono */
} Coda;

/* la cella dell'elemento numero i, contando dal primo */
static size_t posto(const Coda *c, size_t i) {
    return (c->testa + i) % c->cap;
}

/* Una coda vuota con cap posti; NULL se cap e' zero o manca la memoria.
 * E' di chi chiama, che la libera con coda_free. */
Coda *coda_new(size_t cap) {
    if (cap == 0) return NULL;
    Coda *c = malloc(sizeof *c);
    if (c == NULL) return NULL;
    c->dati = malloc(cap * sizeof *c->dati);
    if (c->dati == NULL) {
        free(c);
        return NULL;
    }
    c->cap = cap;
    c->testa = 0;
    c->n = 0;
    return c;
}

void coda_free(Coda *c) {
    if (c == NULL) return;
    free(c->dati);
    free(c);
}

size_t coda_quanti(const Coda *c) { return c->n; }

bool coda_piena(const Coda *c) { return c->n == c->cap; }

/* in fondo; false se e' piena (e la coda resta com'era) */
bool coda_metti(Coda *c, int x) {
    if (c->n == c->cap) return false;
    c->dati[posto(c, c->n)] = x;                 /* la prima libera, girando */
    c->n++;
    return true;
}

/* dalla testa; false se e' vuota (e *x resta com'era) */
bool coda_togli(Coda *c, int *x) {
    if (c->n == 0) return false;
    *x = c->dati[c->testa];
    c->testa = posto(c, 1);                      /* la testa avanza, girando */
    c->n--;
    return true;
}

/* il primo, senza toglierlo; false se e' vuota */
bool coda_primo(const Coda *c, int *x) {
    if (c->n == 0) return false;
    *x = c->dati[c->testa];
    return true;
}

/* ---- le prove ---- */

#define INTATTO (-999)           /* per vedere che un'uscita fallita non scrive */

/* cio' che deve valere sempre, dopo qualunque operazione */
static void controlla(const Coda *c) {
    assert(c->testa < c->cap);
    assert(c->n <= c->cap);
    assert(coda_quanti(c) == c->n);
    assert(coda_piena(c) == (c->n == c->cap));
}

static void prova_vuota(size_t cap) {
    Coda *c = coda_new(cap);
    assert(c != NULL);
    int x = INTATTO;
    assert(coda_quanti(c) == 0);
    assert(!coda_piena(c));
    assert(!coda_togli(c, &x) && x == INTATTO);
    assert(!coda_primo(c, &x) && x == INTATTO);
    controlla(c);
    coda_free(c);
}

static void prova_piena(size_t cap) {
    Coda *c = coda_new(cap);
    assert(c != NULL);
    int x;
    for (size_t i = 0; i < cap; i++) {
        assert(!coda_piena(c));
        assert(coda_metti(c, (int)i + 100));
        assert(coda_quanti(c) == i + 1);
    }
    assert(coda_piena(c));
    assert(!coda_metti(c, 7));                   /* rifiuta... */
    assert(coda_quanti(c) == cap);               /* ...e non cambia niente */
    assert(coda_primo(c, &x) && x == 100);
    assert(coda_quanti(c) == cap);               /* primo non toglie */
    for (size_t i = 0; i < cap; i++) {           /* escono nell'ordine d'entrata */
        assert(coda_togli(c, &x) && x == (int)i + 100);
        assert(!coda_piena(c));
    }
    assert(coda_quanti(c) == 0);
    assert(!coda_togli(c, &x));
    controlla(c);
    coda_free(c);
}

/* La coda resta piena: esce uno, entra uno, per molti giri. A ogni passo la
 * prima cella libera e' quella appena lasciata dalla testa. */
static void prova_giri_piena(size_t cap) {
    Coda *c = coda_new(cap);
    assert(c != NULL);
    int entra = 0, esce = 0, x;
    while (coda_metti(c, entra)) entra++;
    for (size_t passo = 0; passo < 20 * cap + 3; passo++) {
        assert(coda_piena(c) && !coda_metti(c, -1));
        assert(coda_primo(c, &x) && x == esce);
        assert(coda_togli(c, &x) && x == esce++);
        assert(coda_metti(c, entra++));
        controlla(c);
    }
    while (coda_togli(c, &x)) assert(x == esce++);
    assert(esce == entra);                       /* usciti tutti, nessuno in piu' */
    coda_free(c);
}

/* La coda resta quasi vuota: entra uno, esce uno. La testa gira lo stesso. */
static void prova_giri_quasi_vuota(size_t cap) {
    Coda *c = coda_new(cap);
    assert(c != NULL);
    int x = INTATTO;
    for (int passo = 0; passo < (int)(20 * cap + 3); passo++) {
        assert(coda_metti(c, passo));
        assert(coda_quanti(c) == 1);
        assert(coda_primo(c, &x) && x == passo);
        assert(coda_togli(c, &x) && x == passo);
        assert(coda_quanti(c) == 0 && !coda_togli(c, &x));
        controlla(c);
    }
    coda_free(c);
}

/* Il riempimento sale e scende: a ogni giro si prova a far entrare k
 * elementi (entrano quelli che ci stanno) e ne esce uno in meno; ogni tre
 * giri la coda si svuota. k cambia di giro in giro. I valori sono numerati,
 * quindi basta controllare che escano 0, 1, 2, ... */
static void prova_onde(size_t cap) {
    Coda *c = coda_new(cap);
    assert(c != NULL);
    int entra = 0, esce = 0, x;
    for (size_t giro = 0; giro < 50; giro++) {
        size_t k = giro % (cap + 2) + 1;         /* anche piu' della capacita' */
        size_t entrati = 0;
        for (size_t i = 0; i < k; i++) {
            bool posto_libero = !coda_piena(c);
            assert(coda_metti(c, entra) == posto_libero);
            if (posto_libero) { entra++; entrati++; }
            controlla(c);
        }
        size_t escono = entrati > 0 ? entrati - 1 : 0;
        if (giro % 3 == 2) escono = coda_quanti(c);      /* ogni tre giri si svuota */
        for (size_t i = 0; i < escono; i++) {
            assert(coda_togli(c, &x) && x == esce++);
            controlla(c);
        }
        assert(coda_quanti(c) == (size_t)(entra - esce));
    }
    while (coda_togli(c, &x)) assert(x == esce++);
    assert(esce == entra);
    coda_free(c);
}

/* Con un posto solo la coda e' vuota o piena, e testa vale sempre 0. */
static void prova_capacita_uno(void) {
    Coda *c = coda_new(1);
    assert(c != NULL);
    int x;
    for (int i = 0; i < 10; i++) {
        assert(!coda_piena(c));
        assert(coda_metti(c, i));
        assert(coda_piena(c) && coda_quanti(c) == 1);
        assert(!coda_metti(c, 99));
        assert(coda_togli(c, &x) && x == i);
        assert(c->testa == 0);
    }
    coda_free(c);
}

int main(void) {
    const size_t capacita[] = { 1, 2, 3, 4, 5, 6, 7, 8, 13 };
    const size_t quante = sizeof capacita / sizeof capacita[0];

    assert(coda_new(0) == NULL);
    coda_free(NULL);                             /* come free: non fa niente */
    prova_capacita_uno();
    for (size_t i = 0; i < quante; i++) {
        prova_vuota(capacita[i]);
        prova_piena(capacita[i]);
        prova_giri_piena(capacita[i]);
        prova_giri_quasi_vuota(capacita[i]);
        prova_onde(capacita[i]);
    }
    printf("e06: tutto bene (%zu capacita')\n", quante);
    return 0;
}
