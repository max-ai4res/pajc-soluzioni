/* e06_contatore.c: un array di voci (parola, volte) che cresce per raddoppio,
 * nell'ordine in cui le parole sono arrivate. Cercare una parola e' scorrere
 * l'array: contatore_conta e contatore_quante sono lineari nel numero di
 * parole diverse, contatore_diverse e' costante. */
#include "e06_contatore.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    char *parola;                /* copia sullo heap: e' del contatore */
    size_t volte;
} Voce;

struct Contatore {
    Voce *v;
    size_t n, cap;
};

Contatore *contatore_new(void) {
    Contatore *c = malloc(sizeof *c);
    if (c == NULL) return NULL;
    *c = (Contatore){ .v = NULL, .n = 0, .cap = 0 };
    return c;
}

void contatore_free(Contatore *c) {
    if (c == NULL) return;
    for (size_t i = 0; i < c->n; i++) free(c->v[i].parola);
    free(c->v);
    free(c);
}

/* la voce di quella parola, o NULL se non e' mai stata contata */
static Voce *cerca(const Contatore *c, const char *parola) {
    for (size_t i = 0; i < c->n; i++)
        if (strcmp(c->v[i].parola, parola) == 0) return &c->v[i];
    return NULL;
}

bool contatore_conta(Contatore *c, const char *parola) {
    Voce *voce = cerca(c, parola);
    if (voce != NULL) {
        voce->volte++;
        return true;
    }
    if (c->n == c->cap) {
        size_t cap = c->cap == 0 ? 4 : c->cap * 2;
        Voce *v = realloc(c->v, cap * sizeof *v);
        if (v == NULL) return false;
        c->v = v;
        c->cap = cap;
    }
    size_t lunga = strlen(parola) + 1;
    char *copia = malloc(lunga);             /* la copia: non il puntatore ricevuto */
    if (copia == NULL) return false;
    memcpy(copia, parola, lunga);
    c->v[c->n++] = (Voce){ .parola = copia, .volte = 1 };
    return true;
}

size_t contatore_quante(const Contatore *c, const char *parola) {
    const Voce *voce = cerca(c, parola);
    return voce == NULL ? 0 : voce->volte;
}

size_t contatore_diverse(const Contatore *c) {
    return c->n;
}
