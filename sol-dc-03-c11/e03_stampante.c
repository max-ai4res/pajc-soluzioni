/* e03_stampante.c: tre liste concatenate, una per priorita', ciascuna con
 * testa e coda. Si entra dalla coda e si esce dalla testa (costo costante);
 * annulla percorre le liste con pp, l'indirizzo di un collegamento, e stacca
 * il nodo dal mezzo senza spostare niente. Il contratto e' nell'header. */
#include "e03_stampante.h"

#include <stdlib.h>
#include <string.h>

typedef struct Nodo Nodo;
struct Nodo {
    Lavoro lavoro;
    size_t all_invio;            /* quanti lavori erano stati stampati all'invio */
    Nodo *next;
};

typedef struct {
    Nodo *testa;                 /* il piu' vecchio: da qui si esce */
    Nodo *coda;                  /* l'ultimo: dopo di lui si entra; NULL se vuota */
} Fila;

struct Stampante {
    Fila file[PRIORITA_N];
    size_t n;                    /* i lavori in attesa, contati davvero */
    size_t stampati_in_tutto;    /* l'orologio: avanza a ogni stampa */
    size_t stampati[PRIORITA_N];
    size_t attese[PRIORITA_N];   /* la somma delle attese, per la media */
};

Stampante *stampante_new(void) {
    Stampante *s = malloc(sizeof *s);
    if (s == NULL) return NULL;
    *s = (Stampante){ .n = 0 };  /* tutto il resto a zero: file vuote, conti a 0 */
    return s;
}

void stampante_free(Stampante *s) {
    if (s == NULL) return;
    for (int p = 0; p < PRIORITA_N; p++) {
        Nodo *nodo = s->file[p].testa;
        while (nodo != NULL) {
            Nodo *prossimo = nodo->next;         /* prima si salva il prossimo */
            free(nodo);
            nodo = prossimo;
        }
    }
    free(s);
}

/* Cerca il lavoro con quel nome. Se c'e', *fila e' la sua fila, il risultato
 * e' l'indirizzo del collegamento che punta al suo nodo e *prec il nodo prima
 * (NULL se e' il primo della fila). NULL se non c'e'. */
static Nodo **trova(Stampante *s, const char *nome, Fila **fila, Nodo **prec) {
    for (int p = 0; p < PRIORITA_N; p++) {
        *prec = NULL;
        for (Nodo **pp = &s->file[p].testa; *pp != NULL; *prec = *pp, pp = &(*pp)->next)
            if (strcmp((*pp)->lavoro.nome, nome) == 0) {
                *fila = &s->file[p];
                return pp;
            }
    }
    return NULL;
}

/* stacca il nodo del collegamento *pp dalla sua fila e lo libera */
static void sgancia(Stampante *s, Fila *fila, Nodo **pp, Nodo *prec) {
    Nodo *via = *pp;
    *pp = via->next;                             /* il collegamento lo salta */
    if (via == fila->coda) fila->coda = prec;    /* era l'ultimo: la coda arretra */
    free(via);
    s->n--;
}

EsitoInvio stampante_invia(Stampante *s, Priorita p, const char *nome, unsigned pagine) {
    if (nome[0] == '\0' || strlen(nome) >= LAVORO_NOME_MAX) return INVIO_NOME;
    Fila *fila;
    Nodo *prec;
    if (trova(s, nome, &fila, &prec) != NULL) return INVIO_DOPPIO;

    Nodo *nuovo = malloc(sizeof *nuovo);
    if (nuovo == NULL) return INVIO_MEMORIA;
    nuovo->lavoro = (Lavoro){ .pagine = pagine, .priorita = p, .attesa = 0 };
    strcpy(nuovo->lavoro.nome, nome);            /* la lunghezza e' controllata */
    nuovo->all_invio = s->stampati_in_tutto;
    nuovo->next = NULL;                          /* sara' l'ultimo della sua fila */

    fila = &s->file[p];
    if (fila->coda == NULL) fila->testa = nuovo; /* era vuota: e' pure il primo */
    else fila->coda->next = nuovo;
    fila->coda = nuovo;
    s->n++;
    return INVIO_OK;
}

bool stampante_stampa(Stampante *s, Lavoro *fuori) {
    for (int p = 0; p < PRIORITA_N; p++) {       /* dalla priorita' piu' alta */
        Fila *fila = &s->file[p];
        if (fila->testa == NULL) continue;
        Nodo *primo = fila->testa;
        *fuori = primo->lavoro;
        fuori->attesa = s->stampati_in_tutto - primo->all_invio;
        sgancia(s, fila, &fila->testa, NULL);
        s->stampati_in_tutto++;
        s->stampati[p]++;
        s->attese[p] += fuori->attesa;
        return true;
    }
    return false;                                /* nessuna fila ha lavori */
}

bool stampante_annulla(Stampante *s, const char *nome, Lavoro *fuori) {
    Fila *fila;
    Nodo *prec;
    Nodo **pp = trova(s, nome, &fila, &prec);
    if (pp == NULL) return false;
    *fuori = (*pp)->lavoro;
    sgancia(s, fila, pp, prec);
    return true;
}

size_t stampante_in_attesa(const Stampante *s) {
    return s->n;
}

void stampante_per_ognuno(const Stampante *s, VisitaLavoro f, void *ctx) {
    for (int p = 0; p < PRIORITA_N; p++)
        for (const Nodo *nodo = s->file[p].testa; nodo != NULL; nodo = nodo->next)
            f(&nodo->lavoro, ctx);
}

size_t stampante_stampati(const Stampante *s, Priorita p) {
    return s->stampati[p];
}

double stampante_attesa_media(const Stampante *s, Priorita p) {
    if (s->stampati[p] == 0) return 0.0;
    return (double)s->attese[p] / (double)s->stampati[p];
}
