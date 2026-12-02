/* e04_indice.c: una lista ordinata di voci; ogni voce ha la parola e la lista
 * dei suoi numeri di riga, con un puntatore all'ultimo nodo. Una struttura
 * dentro l'altra: si libera a cascata, dall'interno. Il contratto e'
 * nell'header. */
#include "e04_indice.h"

#include <stdlib.h>
#include <string.h>

typedef struct Riga Riga;
struct Riga {
    size_t numero;
    Riga *next;
};

typedef struct Voce Voce;
struct Voce {
    char *parola;                /* sullo heap: e' della voce */
    Riga *righe;                 /* la prima riga in cui compare; mai NULL */
    Riga *ultima;                /* l'ultimo nodo di righe: il numero piu' alto */
    Voce *next;
};

struct Indice {
    Voce *testa;                 /* in ordine alfabetico */
    size_t n;
};

Indice *indice_new(void) {
    Indice *ix = malloc(sizeof *ix);
    if (ix == NULL) return NULL;
    *ix = (Indice){ .testa = NULL, .n = 0 };
    return ix;
}

void indice_free(Indice *ix) {
    if (ix == NULL) return;
    Voce *v = ix->testa;
    while (v != NULL) {
        Voce *prossima = v->next;                /* prima si salva la prossima */
        Riga *r = v->righe;
        while (r != NULL) {                      /* la lista dentro la voce */
            Riga *dopo = r->next;
            free(r);
            r = dopo;
        }
        free(v->parola);
        free(v);
        v = prossima;
    }
    free(ix);
}

static Riga *riga_new(size_t numero) {
    Riga *r = malloc(sizeof *r);
    if (r == NULL) return NULL;
    r->numero = numero;
    r->next = NULL;
    return r;
}

/* una voce nuova con la sua prima riga, o NULL; non tocca l'indice */
static Voce *voce_new(const char *parola, size_t riga, Voce *next) {
    Voce *v = malloc(sizeof *v);
    char *copia = malloc(strlen(parola) + 1);
    Riga *prima = riga_new(riga);
    if (v == NULL || copia == NULL || prima == NULL) {
        free(v);                                 /* free(NULL) non fa niente */
        free(copia);
        free(prima);
        return NULL;
    }
    strcpy(copia, parola);
    *v = (Voce){ .parola = copia, .righe = prima, .ultima = prima, .next = next };
    return v;
}

bool indice_aggiungi(Indice *ix, const char *parola, size_t riga) {
    /* pp e' l'indirizzo di un collegamento: avanza finche' la voce a cui
     * punta viene prima della parola */
    Voce **pp = &ix->testa;
    int c = -1;
    while (*pp != NULL && (c = strcmp((*pp)->parola, parola)) < 0) pp = &(*pp)->next;

    if (*pp == NULL || c > 0) {                  /* la parola non c'e': va qui */
        Voce *nuova = voce_new(parola, riga, *pp);
        if (nuova == NULL) return false;
        *pp = nuova;
        ix->n++;
        return true;
    }

    Voce *v = *pp;                               /* la parola c'e' gia' */
    if (v->ultima->numero == riga) return true;  /* la stessa riga: un numero solo */
    Riga *nuova = riga_new(riga);
    if (nuova == NULL) return false;
    v->ultima->next = nuova;                     /* in fondo, senza percorrere */
    v->ultima = nuova;
    return true;
}

size_t indice_voci(const Indice *ix) {
    return ix->n;
}

bool indice_scrivi(const Indice *ix, FILE *f) {
    for (const Voce *v = ix->testa; v != NULL; v = v->next) {
        if (fprintf(f, "%s:", v->parola) < 0) return false;
        for (const Riga *r = v->righe; r != NULL; r = r->next)
            if (fprintf(f, "%s%zu", r == v->righe ? " " : ", ", r->numero) < 0) return false;
        if (fputc('\n', f) == EOF) return false;
    }
    return true;
}
