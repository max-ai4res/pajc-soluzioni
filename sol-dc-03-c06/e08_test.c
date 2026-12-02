/* e08_test.c: le prove della lista doppia, scritte guardando solo
 * e08_doppia.h. I dati sono stringhe letterali in una lista che non le
 * possiede; per il possesso, interi sullo heap e una Libera che conta. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "e08_doppia.h"

/* true se la lista contiene esattamente quelle parole (separate da uno
 * spazio) lette in avanti, e le stesse al contrario lette all'indietro: i
 * collegamenti next e prec raccontano la stessa lista */
static bool elenco_e(ListaD *l, const char *atteso) {
    char avanti[256] = "", indietro[256] = "", girata[256] = "";
    size_t quanti = 0;
    const char *p;

    ListaDIter it = listad_iter(l);
    while ((p = iter_prossimo(&it)) != NULL) {
        if (quanti++ > 0) strcat(avanti, " ");
        strcat(avanti, p);
    }
    it = listad_iter_fondo(l);
    while ((p = iter_precedente(&it)) != NULL) {     /* ricostruita dal fondo */
        strcpy(girata, p);
        if (indietro[0] != '\0') strcat(girata, " ");
        strcat(girata, indietro);
        strcpy(indietro, girata);
    }
    return strcmp(avanti, atteso) == 0 && strcmp(indietro, atteso) == 0
        && quanti == listad_quanti(l);
}

/* una lista non proprietaria con quelle parole, in quell'ordine */
static ListaD *lista_di(const char *parole[], size_t n) {
    ListaD *l = listad_new(NULL);
    assert(l != NULL);
    for (size_t i = 0; i < n; i++) assert(listad_in_coda(l, (void *)parole[i]));
    return l;
}

static size_t liberati = 0;

static void libera_e_conta(void *dato) {
    free(dato);
    liberati++;
}

static int *intero_new(int v) {
    int *p = malloc(sizeof *p);
    assert(p != NULL);
    *p = v;
    return p;
}

int main(void) {
    static const char *abcd[] = { "a", "b", "c", "d" };
    const char *p;

    /* ---- la lista vuota: i due versi finiscono subito ---- */
    ListaD *l = listad_new(NULL);
    assert(l != NULL);
    assert(listad_quanti(l) == 0);
    assert(elenco_e(l, ""));
    ListaDIter it = listad_iter(l);
    assert(iter_prossimo(&it) == NULL);
    assert(iter_precedente(&it) == NULL);
    assert(iter_togli(&it) == NULL);                 /* niente da togliere */
    assert(iter_prossimo(&it) == NULL);              /* e si puo' insistere */

    /* ---- un solo elemento: messo, visto nei due versi, tolto ---- */
    assert(listad_in_testa(l, "a"));
    assert(elenco_e(l, "a"));
    it = listad_iter(l);
    assert(iter_togli(&it) == NULL);                 /* prima di ogni prossimo: no */
    assert(strcmp(iter_prossimo(&it), "a") == 0);
    assert(iter_prossimo(&it) == NULL);
    assert(iter_togli(&it) == NULL);                 /* dopo un NULL: no */
    assert(strcmp(iter_precedente(&it), "a") == 0);
    assert(strcmp(iter_togli(&it), "a") == 0);       /* l'unico, dopo precedente */
    assert(iter_togli(&it) == NULL);                 /* due volte di seguito: no */
    assert(listad_quanti(l) == 0 && elenco_e(l, ""));
    assert(iter_prossimo(&it) == NULL);              /* l'iteratore e' ancora valido */
    assert(iter_precedente(&it) == NULL);
    assert(listad_in_coda(l, "z"));                  /* e la lista e' ancora usabile */
    assert(elenco_e(l, "z"));
    it = listad_iter(l);
    assert(strcmp(iter_prossimo(&it), "z") == 0);
    assert(strcmp(iter_togli(&it), "z") == 0);       /* l'unico, dopo prossimo */
    assert(iter_prossimo(&it) == NULL && iter_precedente(&it) == NULL);
    assert(elenco_e(l, ""));

    /* ---- in testa e in coda ---- */
    assert(listad_in_coda(l, "c"));
    assert(listad_in_testa(l, "b"));
    assert(listad_in_coda(l, "d"));
    assert(listad_in_testa(l, "a"));
    assert(listad_quanti(l) == 4);
    assert(elenco_e(l, "a b c d"));
    listad_free(l);                                  /* con quattro elementi dentro */

    /* ---- avanti e indietro mescolati: il segnaposto sta fra due elementi ---- */
    l = lista_di(abcd, 4);
    it = listad_iter(l);
    assert(strcmp(iter_prossimo(&it), "a") == 0);
    assert(strcmp(iter_prossimo(&it), "b") == 0);
    assert(strcmp(iter_precedente(&it), "b") == 0);  /* lo stesso, scavalcato al ritorno */
    assert(strcmp(iter_precedente(&it), "a") == 0);
    assert(iter_precedente(&it) == NULL);            /* prima del primo */
    assert(strcmp(iter_prossimo(&it), "a") == 0);    /* e si riparte */
    it = listad_iter_fondo(l);
    assert(iter_prossimo(&it) == NULL);              /* dopo l'ultimo */
    assert(strcmp(iter_precedente(&it), "d") == 0);
    assert(strcmp(iter_prossimo(&it), "d") == 0);

    /* ---- togliere il primo, in avanti: il giro continua dal secondo ---- */
    it = listad_iter(l);
    assert(strcmp(iter_prossimo(&it), "a") == 0);
    assert(strcmp(iter_togli(&it), "a") == 0);
    assert(elenco_e(l, "b c d"));
    assert(iter_precedente(&it) == NULL);            /* davanti non c'e' piu' niente */
    assert(strcmp(iter_prossimo(&it), "b") == 0);

    /* ---- togliere l'ultimo, in avanti ---- */
    assert(strcmp(iter_prossimo(&it), "c") == 0);
    assert(strcmp(iter_prossimo(&it), "d") == 0);
    assert(strcmp(iter_togli(&it), "d") == 0);
    assert(elenco_e(l, "b c"));
    assert(iter_prossimo(&it) == NULL);
    assert(strcmp(iter_precedente(&it), "c") == 0);  /* il nuovo ultimo */
    assert(listad_in_coda(l, "e"));                  /* dopo aver tolto l'ultimo: aggiungere */
    assert(elenco_e(l, "b c e"));
    listad_free(l);

    /* ---- togliere uno in mezzo, in avanti e all'indietro ---- */
    l = lista_di(abcd, 4);
    it = listad_iter(l);
    iter_prossimo(&it);
    assert(strcmp(iter_prossimo(&it), "b") == 0);
    assert(strcmp(iter_togli(&it), "b") == 0);
    assert(strcmp(iter_prossimo(&it), "c") == 0);    /* non ne salta nessuno */
    assert(strcmp(iter_precedente(&it), "c") == 0);
    assert(strcmp(iter_togli(&it), "c") == 0);       /* il segnaposto indicava lui */
    assert(strcmp(iter_precedente(&it), "a") == 0);  /* all'indietro: il vicino di prima */
    assert(strcmp(iter_prossimo(&it), "a") == 0);
    assert(strcmp(iter_prossimo(&it), "d") == 0);    /* in avanti: il vicino di dopo */
    assert(elenco_e(l, "a d"));
    listad_free(l);

    /* ---- togliere l'ultimo e il primo andando all'indietro ---- */
    l = lista_di(abcd, 4);
    it = listad_iter_fondo(l);
    assert(strcmp(iter_precedente(&it), "d") == 0);
    assert(strcmp(iter_togli(&it), "d") == 0);
    assert(iter_prossimo(&it) == NULL);              /* dopo non c'e' niente */
    assert(strcmp(iter_precedente(&it), "c") == 0);
    assert(strcmp(iter_precedente(&it), "b") == 0);
    assert(strcmp(iter_precedente(&it), "a") == 0);
    assert(strcmp(iter_togli(&it), "a") == 0);
    assert(iter_precedente(&it) == NULL);
    assert(strcmp(iter_prossimo(&it), "b") == 0);
    assert(elenco_e(l, "b c"));
    listad_free(l);

    /* ---- togliere tutti, in avanti e poi all'indietro ---- */
    l = lista_di(abcd, 4);
    size_t tolti = 0;
    it = listad_iter(l);
    while (iter_prossimo(&it) != NULL) {
        assert(iter_togli(&it) != NULL);
        tolti++;
    }
    assert(tolti == 4 && listad_quanti(l) == 0 && elenco_e(l, ""));
    assert(iter_precedente(&it) == NULL);
    for (size_t i = 0; i < 4; i++) assert(listad_in_testa(l, (void *)abcd[i]));
    assert(elenco_e(l, "d c b a"));
    it = listad_iter_fondo(l);
    while (iter_precedente(&it) != NULL) assert(iter_togli(&it) != NULL);
    assert(listad_quanti(l) == 0 && elenco_e(l, ""));
    listad_free(l);                                  /* vuota */

    /* ---- uno si' e uno no ---- */
    l = lista_di(abcd, 4);
    it = listad_iter(l);
    while ((p = iter_prossimo(&it)) != NULL)
        if (p[0] == 'a' || p[0] == 'c') iter_togli(&it);
    assert(elenco_e(l, "b d"));
    listad_free(l);

    /* ---- il possesso: iter_togli consegna, listad_free libera il resto ---- */
    ListaD *interi = listad_new(libera_e_conta);
    assert(interi != NULL);
    for (int i = 1; i <= 5; i++) assert(listad_in_coda(interi, intero_new(i)));
    it = listad_iter(interi);
    int *v;
    while ((v = iter_prossimo(&it)) != NULL) {
        if (*v % 2 == 0) {
            int *nostro = iter_togli(&it);           /* consegnato: e' nostro */
            assert(nostro == v);
            free(nostro);
        }
    }
    assert(liberati == 0);                           /* la lista non li ha toccati */
    assert(listad_quanti(interi) == 3);
    it = listad_iter(interi);
    assert(*(int *)iter_prossimo(&it) == 1);
    assert(*(int *)iter_prossimo(&it) == 3);
    assert(*(int *)iter_prossimo(&it) == 5);
    listad_free(interi);
    assert(liberati == 3);                           /* i tre rimasti, una volta sola */

    listad_free(NULL);                               /* promesso: non fa niente */
    printf("test della lista doppia: tutto bene\n");
    return 0;
}
