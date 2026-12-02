/* e08_doppia.c: la lista doppia generica. Un anello di nodi attorno a una
 * sentinella che sta dentro la struct della lista: ogni nodo ha sempre un
 * precedente e un successivo, e nessuna funzione ha un caso per i bordi. */
#include "e08_doppia.h"

#include <stdlib.h>

typedef struct NodoD NodoD;
struct NodoD {
    void *dato;
    NodoD *prec, *next;
};

struct ListaD {
    NodoD sentinella;            /* non contiene un dato: tiene chiuso l'anello */
    size_t n;
    Libera libera;               /* NULL: i dati non sono della lista */
};

ListaD *listad_new(Libera libera) {
    ListaD *l = malloc(sizeof *l);
    if (l == NULL) return NULL;
    l->sentinella.dato = NULL;
    l->sentinella.prec = l->sentinella.next = &l->sentinella;    /* vuota */
    l->n = 0;
    l->libera = libera;
    return l;
}

void listad_free(ListaD *l) {
    if (l == NULL) return;
    NodoD *p = l->sentinella.next;
    while (p != &l->sentinella) {                /* il giro finisce sulla sentinella */
        NodoD *prossimo = p->next;
        if (l->libera != NULL) l->libera(p->dato);
        free(p);
        p = prossimo;
    }
    free(l);
}

/* inserisce un nodo nuovo subito dopo dove (anche la sentinella): nessun if */
static bool dopo(ListaD *l, NodoD *dove, void *dato) {
    NodoD *nuovo = malloc(sizeof *nuovo);
    if (nuovo == NULL) return false;
    nuovo->dato = dato;
    nuovo->prec = dove;
    nuovo->next = dove->next;
    dove->next->prec = nuovo;
    dove->next = nuovo;                          /* per ultimo: serviva quello vecchio */
    l->n++;
    return true;
}

bool listad_in_testa(ListaD *l, void *dato) {
    return dopo(l, &l->sentinella, dato);
}

bool listad_in_coda(ListaD *l, void *dato) {
    return dopo(l, l->sentinella.prec, dato);
}

size_t listad_quanti(const ListaD *l) {
    return l->n;
}

/* ---- l'iteratore ---- */

ListaDIter listad_iter(ListaD *l) {
    return (ListaDIter){ .lista = l, .prossimo = l->sentinella.next, .ultimo = NULL };
}

ListaDIter listad_iter_fondo(ListaD *l) {
    return (ListaDIter){ .lista = l, .prossimo = &l->sentinella, .ultimo = NULL };
}

void *iter_prossimo(ListaDIter *it) {
    NodoD *p = it->prossimo;
    if (p == &it->lista->sentinella) {           /* dopo l'ultimo c'e' lei */
        it->ultimo = NULL;
        return NULL;
    }
    it->ultimo = p;
    it->prossimo = p->next;
    return p->dato;
}

void *iter_precedente(ListaDIter *it) {
    NodoD *p = ((NodoD *)it->prossimo)->prec;
    if (p == &it->lista->sentinella) {           /* e prima del primo anche */
        it->ultimo = NULL;
        return NULL;
    }
    it->ultimo = p;
    it->prossimo = p;                            /* il segnaposto ora gli sta davanti */
    return p->dato;
}

void *iter_togli(ListaDIter *it) {
    NodoD *via = it->ultimo;
    if (via == NULL) return NULL;                /* niente di appena restituito */
    /* PRIMA di liberare: se il segnaposto indica il nodo che se ne va (succede
     * dopo iter_precedente) lo si sposta sul vicino, che con la sentinella
     * esiste sempre. Dopo iter_prossimo indica gia' il successivo. */
    if (it->prossimo == via) it->prossimo = via->next;
    it->ultimo = NULL;                           /* non si toglie due volte */
    void *dato = via->dato;
    via->prec->next = via->next;                 /* i due vicini si presentano */
    via->next->prec = via->prec;
    free(via);
    it->lista->n--;
    return dato;
}
