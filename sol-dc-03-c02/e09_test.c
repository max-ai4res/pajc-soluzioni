/* e09_test.c: le prove del Mazzo, scritte guardando solo e09_mazzo.h.
 * Nessuna prova dipende da come esce una mescolata: si controllano le
 * proprieta' che valgono per qualunque valore iniziale del generatore. */
#include <assert.h>
#include <stdio.h>

#include "e09_mazzo.h"

static bool uguali(Carta a, Carta b) {
    return a.seme == b.seme && a.valore == b.valore;
}

/* Pesca tutte le carte in carte[] e controlla che siano n, tutte valide e
 * tutte diverse; alla fine il mazzo e' vuoto. */
static void pesca_tutte(Mazzo *m, Carta carte[], size_t n) {
    bool viste[4][VALORE_MAX + 1] = { { false } };
    assert(mazzo_quante(m) == n);
    for (size_t i = 0; i < n; i++) {
        assert(mazzo_pesca(m, &carte[i]));
        assert(mazzo_quante(m) == n - i - 1);
        Carta c = carte[i];
        assert(c.seme >= DENARI && c.seme <= BASTONI);
        assert(c.valore >= VALORE_MIN && c.valore <= VALORE_MAX);
        assert(!viste[c.seme][c.valore]);            /* mai due volte la stessa */
        viste[c.seme][c.valore] = true;
    }
    assert(mazzo_quante(m) == 0);
}

int main(void) {
    Carta carte[MAZZO_CARTE], altre[MAZZO_CARTE];
    Carta asso = { .seme = DENARI, .valore = 1 };
    Carta re = { .seme = BASTONI, .valore = 10 };

    /* il mazzo nuovo: 40 carte, nell'ordine promesso */
    Mazzo *m = mazzo_new();
    assert(m != NULL);
    pesca_tutte(m, carte, MAZZO_CARTE);
    assert(uguali(carte[0], asso));                  /* in cima l'asso di denari */
    assert(uguali(carte[1], (Carta){ .seme = DENARI, .valore = 2 }));
    assert(uguali(carte[10], (Carta){ .seme = COPPE, .valore = 1 }));
    assert(uguali(carte[39], re));                   /* in fondo il re di bastoni */

    /* il bordo: pescare dal mazzo vuoto */
    Carta x = { .seme = SPADE, .valore = 7 };
    assert(!mazzo_pesca(m, &x));                     /* vuoto: false... */
    assert(x.seme == SPADE && x.valore == 7);        /* ...e x non e' stato toccato */
    assert(mazzo_quante(m) == 0);
    mazzo_mescola(m, 1);                             /* mescolare il niente non fa danni */
    assert(mazzo_quante(m) == 0);

    /* rimettere: in fondo, cioe' esce per ultima */
    assert(mazzo_rimetti(m, re));
    assert(mazzo_rimetti(m, asso));
    assert(mazzo_quante(m) == 2);
    assert(!mazzo_rimetti(m, re));                   /* c'e' gia' */
    assert(!mazzo_rimetti(m, (Carta){ .seme = COPPE, .valore = 0 }));    /* non e' una carta */
    assert(!mazzo_rimetti(m, (Carta){ .seme = COPPE, .valore = 11 }));
    assert(mazzo_quante(m) == 2);
    assert(mazzo_pesca(m, &x) && uguali(x, re));     /* la prima rimessa esce prima */
    assert(mazzo_pesca(m, &x) && uguali(x, asso));
    assert(!mazzo_pesca(m, &x));
    mazzo_free(m);

    /* pescata e rimessa in un mazzo pieno: la carta fa tutto il giro */
    m = mazzo_new();
    assert(m != NULL);
    assert(!mazzo_rimetti(m, asso));                 /* pieno: ogni carta c'e' gia' */
    assert(mazzo_quante(m) == MAZZO_CARTE);
    assert(mazzo_pesca(m, &x) && uguali(x, asso));
    assert(mazzo_rimetti(m, x));
    assert(mazzo_quante(m) == MAZZO_CARTE);
    pesca_tutte(m, carte, MAZZO_CARTE);
    assert(uguali(carte[0], (Carta){ .seme = DENARI, .valore = 2 }));
    assert(uguali(carte[39], asso));                 /* ora e' l'ultima */
    mazzo_free(m);

    /* la mescolata, per molti valori iniziali: restano 40 carte tutte
     * diverse; lo stesso inizio da' lo stesso ordine */
    size_t in_ordine = 0;
    for (uint32_t inizio = 0; inizio < 50; inizio++) {
        Mazzo *a = mazzo_new(), *b = mazzo_new();
        assert(a != NULL && b != NULL);
        mazzo_mescola(a, inizio);
        mazzo_mescola(b, inizio);
        pesca_tutte(a, carte, MAZZO_CARTE);
        pesca_tutte(b, altre, MAZZO_CARTE);
        bool ordinato = true;
        for (size_t i = 0; i < MAZZO_CARTE; i++) {
            assert(uguali(carte[i], altre[i]));
            if (carte[i].seme != (Seme)(i / 10) || carte[i].valore != i % 10 + 1) ordinato = false;
        }
        if (ordinato) in_ordine++;
        mazzo_free(a);
        mazzo_free(b);
    }
    /* una mescolata puo' anche lasciare il mazzo com'era, ma non cinquanta di
     * fila: e' la prova che mazzo_mescola fa qualcosa */
    assert(in_ordine < 50);

    /* mescolare un mazzo a meta': restano le stesse carte */
    m = mazzo_new();
    assert(m != NULL);
    for (size_t i = 0; i < 25; i++) assert(mazzo_pesca(m, &x));
    mazzo_mescola(m, 2027);
    pesca_tutte(m, carte, 15);
    for (size_t i = 0; i < 15; i++)                  /* le ultime 15 del mazzo ordinato */
        assert(carte[i].seme == BASTONI || (carte[i].seme == SPADE && carte[i].valore > 5));

    Carta fante = { .seme = SPADE, .valore = 8 };
    assert(mazzo_rimetti(m, fante));
    mazzo_free(m);                                   /* con una carta dentro */
    mazzo_free(NULL);                                /* promesso: non fa niente */
    printf("e09_test: tutto bene\n");
    return 0;
}
