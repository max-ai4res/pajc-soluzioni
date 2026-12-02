/* e07_insieme.c: un array NON ordinato che cresce per raddoppio.
 * insieme_aggiungi: lineare (scorre tutto per escludere il doppione, poi
 * scrive in fondo). insieme_contiene: lineare. insieme_togli: lineare per
 * trovare l'elemento, poi costante: il buco si chiude con l'ultimo, perche'
 * l'ordine non conta. insieme_quanti: costante.
 * Il contatore dei confronti serve al problema 2.8 (e08_confronti.h). */
#include "e07_insieme.h"
#include "e08_confronti.h"

#include <stdlib.h>

struct Insieme {
    int *v;                      /* v[0] .. v[n - 1], in un ordine qualunque */
    size_t n, cap;
};

static size_t confronti = 0;     /* del modulo: tutti gli insiemi insieme */

static bool uguali(int a, int b) {
    confronti++;
    return a == b;
}

size_t insieme_confronti(void) {
    return confronti;
}

Insieme *insieme_new(void) {
    Insieme *s = malloc(sizeof *s);
    if (s == NULL) return NULL;
    *s = (Insieme){ .v = NULL, .n = 0, .cap = 0 };
    return s;
}

void insieme_free(Insieme *s) {
    if (s == NULL) return;
    free(s->v);
    free(s);
}

/* l'indice di x, o s->n se non c'e' */
static size_t posizione(const Insieme *s, int x) {
    for (size_t i = 0; i < s->n; i++)
        if (uguali(s->v[i], x)) return i;
    return s->n;
}

bool insieme_aggiungi(Insieme *s, int x) {
    if (posizione(s, x) < s->n) return false;        /* c'era gia' */
    if (s->n == s->cap) {
        size_t cap = s->cap == 0 ? 4 : s->cap * 2;
        int *v = realloc(s->v, cap * sizeof *v);
        if (v == NULL) return false;                 /* memoria: vedi il contratto */
        s->v = v;
        s->cap = cap;
    }
    s->v[s->n++] = x;
    return true;
}

bool insieme_contiene(const Insieme *s, int x) {
    return posizione(s, x) < s->n;
}

bool insieme_togli(Insieme *s, int x) {
    size_t i = posizione(s, x);
    if (i == s->n) return false;
    s->v[i] = s->v[s->n - 1];                        /* l'ultimo chiude il buco */
    s->n--;
    return true;
}

size_t insieme_quanti(const Insieme *s) {
    return s->n;
}
