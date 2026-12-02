/* e09_rubrica.c: una lista concatenata ordinata per nome.
 * Ogni voce sono tre blocchi sullo heap: il nodo, il nome e il numero. Si
 * creano in nodo_new e spariscono in nodo_libera, e in nessun altro punto. */
#include "e09_rubrica.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef struct Nodo Nodo;
struct Nodo {
    char *nome;                  /* sullo heap, del nodo */
    char *numero;                /* sullo heap, del nodo */
    Nodo *next;
};

struct Rubrica {
    Nodo *testa;                 /* il primo in ordine alfabetico */
    size_t n;
};

/* una copia della stringa sullo heap, o NULL */
static char *copia(const char *s) {
    size_t n = strlen(s) + 1;
    char *c = malloc(n);
    if (c != NULL) memcpy(c, s, n);
    return c;
}

/* Libera il nodo con i suoi due testi. L'unico punto in cui un nodo sparisce.
 * Accetta un nodo costruito a meta' (free(NULL) non fa niente). */
static void nodo_libera(Nodo *n) {
    free(n->nome);
    free(n->numero);
    free(n);
}

/* un nodo nuovo con le copie dei due testi, o NULL (senza lasciare pezzi) */
static Nodo *nodo_new(const char *nome, const char *numero, Nodo *next) {
    Nodo *n = malloc(sizeof *n);
    if (n == NULL) return NULL;
    n->nome = copia(nome);
    n->numero = copia(numero);
    n->next = next;
    if (n->nome == NULL || n->numero == NULL) {
        nodo_libera(n);
        return NULL;
    }
    return n;
}

/* L'ordine della rubrica: alfabetico senza distinguere maiuscole e minuscole;
 * a parita', l'ordine di strcmp, cosi' vale 0 solo per due nomi identici. */
static int confronta_nomi(const char *a, const char *b) {
    const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b;
    while (*p != '\0' && tolower(*p) == tolower(*q)) {
        p++;
        q++;
    }
    int d = tolower(*p) - tolower(*q);
    return d != 0 ? d : strcmp(a, b);
}

/* Il collegamento che porta al primo nodo con nome non minore di quello dato
 * (o l'ultimo collegamento, che vale NULL). E' il posto in cui il nome sta, se
 * c'e', e quello in cui va inserito, se non c'e': serve ad aggiungere e a
 * togliere. */
static Nodo **posto(Rubrica *r, const char *nome) {
    Nodo **pp = &r->testa;
    while (*pp != NULL && confronta_nomi((*pp)->nome, nome) < 0) pp = &(*pp)->next;
    return pp;
}

static bool e_lui(const Nodo *n, const char *nome) {
    return n != NULL && strcmp(n->nome, nome) == 0;
}

Rubrica *rubrica_new(void) {
    Rubrica *r = malloc(sizeof *r);
    if (r == NULL) return NULL;
    r->testa = NULL;
    r->n = 0;
    return r;
}

void rubrica_free(Rubrica *r) {
    if (r == NULL) return;
    Nodo *p = r->testa;
    while (p != NULL) {
        Nodo *prossimo = p->next;                /* prima si salva il prossimo */
        nodo_libera(p);
        p = prossimo;
    }
    free(r);
}

bool rubrica_aggiungi(Rubrica *r, const char *nome, const char *numero) {
    Nodo **pp = posto(r, nome);
    if (e_lui(*pp, nome)) {                      /* c'e' gia': cambia il numero */
        char *nuovo = copia(numero);             /* prima il nuovo: se manca, resta il vecchio */
        if (nuovo == NULL) return false;
        free((*pp)->numero);                     /* il vecchio numero e' un blocco a se' */
        (*pp)->numero = nuovo;
        return true;
    }
    Nodo *nuovo = nodo_new(nome, numero, *pp);   /* davanti al primo non minore */
    if (nuovo == NULL) return false;
    *pp = nuovo;
    r->n++;
    return true;
}

bool rubrica_togli(Rubrica *r, const char *nome) {
    Nodo **pp = posto(r, nome);
    if (!e_lui(*pp, nome)) return false;         /* non c'e' */
    Nodo *via = *pp;
    *pp = via->next;                             /* il collegamento lo salta */
    nodo_libera(via);
    r->n--;
    return true;
}

const char *rubrica_cerca(const Rubrica *r, const char *nome) {
    for (const Nodo *p = r->testa; p != NULL; p = p->next) {
        int c = confronta_nomi(p->nome, nome);
        if (c == 0) return p->numero;
        if (c > 0) break;                        /* in ordine: piu' avanti non c'e' */
    }
    return NULL;
}

void rubrica_per_ognuno(const Rubrica *r, VisitaVoce f, void *ctx) {
    for (const Nodo *p = r->testa; p != NULL; p = p->next) f(p->nome, p->numero, ctx);
}

size_t rubrica_quanti(const Rubrica *r) {
    return r->n;
}
