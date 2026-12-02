/* e09_cache.c: la cache su una lista doppia con sentinella. La testa
 * (sentinella.next) e' la voce usata piu' di recente, la coda
 * (sentinella.prec) quella usata meno di recente, cioe' la prossima da
 * buttare. Usare una voce = staccarla e rimetterla in testa: sei assegnamenti,
 * nessun if. La lista e' scritta apposta, con parola e significato dentro il
 * nodo: le voci sono tutte dello stesso tipo. */
#include "e09_cache.h"

#include <stdlib.h>
#include <string.h>

typedef struct Voce Voce;
struct Voce {
    char *parola;                /* copie sullo heap: sono della voce */
    char *significato;
    Voce *prec, *next;
};

struct Cache {
    Voce sentinella;             /* non contiene una voce: tiene chiuso l'anello */
    size_t n, capacita;
};

/* una copia di s sullo heap, o NULL (strdup non e' C17) */
static char *str_dup(const char *s) {
    size_t lung = strlen(s) + 1;
    char *copia = malloc(lung);
    if (copia != NULL) memcpy(copia, s, lung);
    return copia;
}

/* una voce sono tre blocchi: questo e' l'unico punto in cui spariscono */
static void voce_libera(Voce *v) {
    if (v == NULL) return;
    free(v->parola);
    free(v->significato);
    free(v);
}

/* una voce nuova, non ancora collegata; NULL (e niente perso) se manca la memoria */
static Voce *voce_new(const char *parola, const char *significato) {
    Voce *v = malloc(sizeof *v);
    if (v == NULL) return NULL;
    v->parola = str_dup(parola);
    v->significato = str_dup(significato);
    v->prec = v->next = NULL;
    if (v->parola == NULL || v->significato == NULL) {
        voce_libera(v);
        return NULL;
    }
    return v;
}

/* toglie la voce dall'anello, senza liberarla */
static void stacca(Voce *v) {
    v->prec->next = v->next;
    v->next->prec = v->prec;
}

/* collega la voce subito dopo la sentinella: e' la piu' recente */
static void in_testa(Cache *c, Voce *v) {
    Voce *s = &c->sentinella;
    v->prec = s;
    v->next = s->next;
    s->next->prec = v;
    s->next = v;
}

/* la voce di quella parola, o NULL: l'ordine non cambia */
static Voce *trova(const Cache *c, const char *parola) {
    for (Voce *v = c->sentinella.next; v != &c->sentinella; v = v->next)
        if (strcmp(v->parola, parola) == 0) return v;
    return NULL;
}

Cache *cache_new(size_t capacita) {
    if (capacita == 0) return NULL;
    Cache *c = malloc(sizeof *c);
    if (c == NULL) return NULL;
    c->sentinella.parola = c->sentinella.significato = NULL;
    c->sentinella.prec = c->sentinella.next = &c->sentinella;    /* vuota */
    c->n = 0;
    c->capacita = capacita;
    return c;
}

void cache_free(Cache *c) {
    if (c == NULL) return;
    Voce *v = c->sentinella.next;
    while (v != &c->sentinella) {
        Voce *prossima = v->next;
        voce_libera(v);
        v = prossima;
    }
    free(c);
}

const char *cache_cerca(Cache *c, const char *parola) {
    Voce *v = trova(c, parola);
    if (v == NULL) return NULL;
    stacca(v);                                   /* usata: torna in testa */
    in_testa(c, v);
    return v->significato;                       /* in prestito */
}

bool cache_metti(Cache *c, const char *parola, const char *significato) {
    Voce *v = trova(c, parola);
    if (v != NULL) {                             /* c'e' gia': cambia il significato */
        char *nuovo = str_dup(significato);
        if (nuovo == NULL) return false;         /* resta quello vecchio */
        free(v->significato);                    /* un prestito di prima finisce qui */
        v->significato = nuovo;
        stacca(v);
        in_testa(c, v);
        return true;
    }
    v = voce_new(parola, significato);           /* prima la nuova, poi si butta: */
    if (v == NULL) return false;                 /* se manca la memoria non si perde niente */
    if (c->n == c->capacita) {
        Voce *vecchia = c->sentinella.prec;      /* l'ultima: la meno recente */
        stacca(vecchia);
        voce_libera(vecchia);                    /* e un prestito di prima finisce qui */
        c->n--;
    }
    in_testa(c, v);
    c->n++;
    return true;
}

void cache_per_ognuno(const Cache *c, VisitaVoce f, void *ctx) {
    for (const Voce *v = c->sentinella.next; v != &c->sentinella; v = v->next)
        f(v->parola, v->significato, ctx);
}

size_t cache_quanti(const Cache *c) {
    return c->n;
}

size_t cache_capacita(const Cache *c) {
    return c->capacita;
}
