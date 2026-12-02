/* La storia: un array di puntatori tenuto ordinato per istante. */
#include "storia.h"

#include <stdlib.h>
#include <string.h>

#include "cerca.h"

struct Storia {
    Messaggio **v;               /* v[0] e' il piu' vecchio */
    size_t n, cap;
};

static long confronti = 0;

/* la chiave e' un istante, l'elemento un puntatore a messaggio */
static int cmp_istante(const void *chiave, const void *elemento, void *ctx) {
    (void)ctx;
    uint32_t istante = *(const uint32_t *)chiave;
    const Messaggio *m = *(Messaggio *const *)elemento;
    confronti++;
    return (istante > m->istante) - (istante < m->istante);
}

Storia *storia_new(void) {
    Storia *s = malloc(sizeof *s);
    if (s == NULL) return NULL;
    *s = (Storia){ .v = NULL, .n = 0, .cap = 0 };
    return s;
}

void storia_free(Storia *s) {
    if (s == NULL) return;
    for (size_t i = 0; i < s->n; i++) messaggio_free(s->v[i]);
    free(s->v);
    free(s);
}

size_t storia_da(const Storia *s, uint32_t istante) {
    return primo_non_minore(&istante, s->v, s->n, sizeof s->v[0], cmp_istante,
                            NULL);
}

bool storia_aggiungi(Storia *s, Messaggio *m) {
    if (s->n == s->cap) {
        size_t cap = s->cap == 0 ? 8 : s->cap * 2;
        Messaggio **v = realloc(s->v, cap * sizeof *v);
        if (v == NULL) return false;
        s->v = v;
        s->cap = cap;
    }
    size_t dove = storia_da(s, m->istante);                  /* il posto: log n */
    memmove(s->v + dove + 1, s->v + dove, (s->n - dove) * sizeof s->v[0]);
    s->v[dove] = m;
    s->n++;
    return true;
}

size_t storia_quanti(const Storia *s) {
    return s->n;
}

const Messaggio *storia_prendi(const Storia *s, size_t i) {
    return i < s->n ? s->v[i] : NULL;
}

size_t storia_taglia(Storia *s, uint32_t prima_di) {
    size_t tolti = storia_da(s, prima_di);                   /* tutti davanti */
    for (size_t i = 0; i < tolti; i++) messaggio_free(s->v[i]);
    memmove(s->v, s->v + tolti, (s->n - tolti) * sizeof s->v[0]);
    s->n -= tolti;
    return tolti;
}

long storia_confronti(void) {
    return confronti;
}
