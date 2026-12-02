/* Le prove della lista generica. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "lista.h"

static int *intero(int v) {
    int *p = malloc(sizeof *p);
    assert(p != NULL);
    *p = v;
    return p;
}

static int cmp_int(const void *a, const void *b, void *ctx) {
    (void)ctx;
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static bool uguale_a(const void *dato, void *ctx) {
    return *(const int *)dato == *(const int *)ctx;
}

static bool pari(const void *dato, void *ctx) {
    (void)ctx;
    return *(const int *)dato % 2 == 0;
}

/* controlla che la lista contenga esattamente attesi[0..n) */
static void uguale(const Lista *l, const int *attesi, size_t n) {
    assert(lista_quanti(l) == n);
    ListaIter it = lista_iter(l);
    for (size_t i = 0; i < n; i++) {
        int *p = iter_prossimo(&it);
        assert(p != NULL && *p == attesi[i]);
    }
    assert(iter_prossimo(&it) == NULL);
}

int main(void) {
    Lista *l = lista_new(free);
    assert(l != NULL && lista_quanti(l) == 0 && lista_togli_primo(l) == NULL);

    int v[] = { 5, 2, 9, 1, 7 };
    for (size_t i = 0; i < 5; i++) assert(lista_inserisci(l, intero(v[i]), cmp_int, NULL));
    uguale(l, (int[]){ 1, 2, 5, 7, 9 }, 5);

    int chiave = 9;                              /* staccare l'ultimo... */
    int *p = lista_stacca(l, uguale_a, &chiave);
    assert(p != NULL && *p == 9);
    free(p);
    assert(lista_aggiungi(l, intero(4)));        /* ...e poi aggiungere in fondo */
    uguale(l, (int[]){ 1, 2, 5, 7, 4 }, 5);

    chiave = 8;
    assert(lista_trova(l, uguale_a, &chiave) == NULL);
    assert(lista_stacca(l, uguale_a, &chiave) == NULL);

    assert(lista_rimuovi_se(l, pari, NULL) == 2);            /* via 2 e 4, l'ultimo */
    assert(lista_aggiungi(l, intero(6)));
    uguale(l, (int[]){ 1, 5, 7, 6 }, 4);

    p = lista_togli_primo(l);
    assert(p != NULL && *p == 1);
    free(p);
    while ((p = lista_togli_primo(l)) != NULL) free(p);      /* fino a vuota */
    assert(lista_quanti(l) == 0);
    assert(lista_aggiungi(l, intero(3)));                    /* e si riparte */
    uguale(l, (int[]){ 3 }, 1);
    lista_free(l);                                           /* libera anche il 3 */

    int a = 1, b = 2;                            /* una lista che non possiede */
    Lista *prestiti = lista_new(NULL);
    assert(lista_aggiungi(prestiti, &a) && lista_aggiungi(prestiti, &b));
    assert(lista_rimuovi_se(prestiti, pari, NULL) == 1);
    lista_free(prestiti);
    printf("test_lista: tutto bene\n");
    return 0;
}
