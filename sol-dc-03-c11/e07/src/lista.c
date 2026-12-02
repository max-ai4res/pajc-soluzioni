/* La lista generica: una catena di nodi con un void *, testa e coda. */
#include "lista.h"

#include <stdlib.h>

typedef struct Nodo Nodo;
struct Nodo {
    void *dato;
    Nodo *next;
};

struct Lista {
    Nodo *testa, *coda;
    size_t n;
    Libera libera;               /* NULL: i dati non sono miei */
};

Lista *lista_new(Libera libera) {
    Lista *l = malloc(sizeof *l);
    if (l == NULL) return NULL;
    *l = (Lista){ .testa = NULL, .coda = NULL, .n = 0, .libera = libera };
    return l;
}

void lista_free(Lista *l) {
    if (l == NULL) return;
    Nodo *p = l->testa;
    while (p != NULL) {
        Nodo *prossimo = p->next;
        if (l->libera != NULL) l->libera(p->dato);
        free(p);
        p = prossimo;
    }
    free(l);
}

/* inserisce un nodo nuovo nel collegamento *pp; prec e' il nodo prima, o NULL */
static bool innesta(Lista *l, Nodo **pp, void *dato) {
    Nodo *nuovo = malloc(sizeof *nuovo);
    if (nuovo == NULL) return false;
    nuovo->dato = dato;
    nuovo->next = *pp;
    *pp = nuovo;
    if (nuovo->next == NULL) l->coda = nuovo;    /* e' finito in fondo */
    l->n++;
    return true;
}

bool lista_aggiungi(Lista *l, void *dato) {
    Nodo **pp = l->coda == NULL ? &l->testa : &l->coda->next;
    return innesta(l, pp, dato);
}

bool lista_inserisci(Lista *l, void *dato, ConfrontoCtx cmp, void *ctx) {
    Nodo **pp = &l->testa;
    while (*pp != NULL && cmp((*pp)->dato, dato, ctx) < 0) pp = &(*pp)->next;
    return innesta(l, pp, dato);
}

/* stacca il nodo del collegamento *pp e ne restituisce il dato */
static void *sgancia(Lista *l, Nodo **pp, Nodo *prec) {
    Nodo *via = *pp;
    void *dato = via->dato;
    *pp = via->next;
    if (via == l->coda) l->coda = prec;          /* era l'ultimo */
    free(via);
    l->n--;
    return dato;
}

void *lista_togli_primo(Lista *l) {
    if (l->testa == NULL) return NULL;
    return sgancia(l, &l->testa, NULL);
}

void *lista_trova(const Lista *l, Criterio criterio, void *ctx) {
    for (const Nodo *p = l->testa; p != NULL; p = p->next)
        if (criterio(p->dato, ctx)) return p->dato;
    return NULL;
}

void *lista_stacca(Lista *l, Criterio criterio, void *ctx) {
    Nodo *prec = NULL;
    for (Nodo **pp = &l->testa; *pp != NULL; prec = *pp, pp = &(*pp)->next)
        if (criterio((*pp)->dato, ctx)) return sgancia(l, pp, prec);
    return NULL;
}

size_t lista_rimuovi_se(Lista *l, Criterio criterio, void *ctx) {
    size_t tolti = 0;
    Nodo *prec = NULL;
    Nodo **pp = &l->testa;
    while (*pp != NULL) {
        if (criterio((*pp)->dato, ctx)) {
            void *dato = sgancia(l, pp, prec);
            if (l->libera != NULL) l->libera(dato);
            tolti++;
        } else {
            prec = *pp;
            pp = &(*pp)->next;
        }
    }
    return tolti;
}

void lista_per_ognuno(const Lista *l, Visita f, void *ctx) {
    for (const Nodo *p = l->testa; p != NULL; p = p->next) f(p->dato, ctx);
}

size_t lista_quanti(const Lista *l) {
    return l->n;
}

ListaIter lista_iter(const Lista *l) {
    return (ListaIter){ .nodo = l->testa };
}

void *iter_prossimo(ListaIter *it) {
    const Nodo *p = it->nodo;
    if (p == NULL) return NULL;
    it->nodo = p->next;
    return p->dato;
}
