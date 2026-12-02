/* e09_mazzo.c: un array fisso di 40 carte con la CIMA IN FONDO all'array.
 * v[n - 1] e' la carta in cima, v[0] quella in fondo al mazzo. mazzo_pesca
 * legge v[n - 1] e accorcia: costante. mazzo_rimetti fa salire tutte le carte
 * di un posto e scrive in v[0]: lineare (al piu' 39 copie), dopo aver
 * controllato che la carta non ci sia gia' (al piu' 40 confronti).
 * mazzo_mescola: lineare. mazzo_new, mazzo_free, mazzo_quante: costanti. */
#include "e09_mazzo.h"

#include <stdlib.h>

struct Mazzo {
    Carta v[MAZZO_CARTE];        /* v[0] in fondo al mazzo, v[n - 1] in cima */
    size_t n;
};

Mazzo *mazzo_new(void) {
    Mazzo *m = malloc(sizeof *m);
    if (m == NULL) return NULL;
    m->n = MAZZO_CARTE;
    size_t i = MAZZO_CARTE;                          /* si riempie dalla cima */
    for (int seme = DENARI; seme <= BASTONI; seme++)
        for (uint8_t valore = VALORE_MIN; valore <= VALORE_MAX; valore++)
            m->v[--i] = (Carta){ .seme = (Seme)seme, .valore = valore };
    return m;
}

void mazzo_free(Mazzo *m) {
    free(m);
}

/* un generatore congruenziale scritto qui, non rand(): lo stato e' locale e la
 * sequenza e' la stessa con ogni libreria */
static uint32_t prossimo(uint32_t *stato) {
    *stato = *stato * 1664525u + 1013904223u;
    return *stato >> 16;
}

void mazzo_mescola(Mazzo *m, uint32_t inizio) {
    uint32_t stato = inizio;
    for (size_t i = m->n; i > 1; i--) {              /* ogni posto riceve una delle */
        size_t j = prossimo(&stato) % i;             /* carte non ancora sistemate */
        Carta t = m->v[i - 1];
        m->v[i - 1] = m->v[j];
        m->v[j] = t;
    }
}

bool mazzo_pesca(Mazzo *m, Carta *c) {
    if (m->n == 0) return false;
    *c = m->v[--m->n];
    return true;
}

static bool carta_valida(Carta c) {
    return c.seme >= DENARI && c.seme <= BASTONI
        && c.valore >= VALORE_MIN && c.valore <= VALORE_MAX;
}

bool mazzo_rimetti(Mazzo *m, Carta c) {
    if (!carta_valida(c)) return false;
    for (size_t i = 0; i < m->n; i++)
        if (m->v[i].seme == c.seme && m->v[i].valore == c.valore) return false;
    /* qui n < 40: le carte valide sono 40 e c non e' fra quelle presenti */
    for (size_t i = m->n; i > 0; i--) m->v[i] = m->v[i - 1];
    m->v[0] = c;
    m->n++;
    return true;
}

size_t mazzo_quante(const Mazzo *m) {
    return m->n;
}

void carta_stampa(Carta c, FILE *out) {
    static const char *const semi[] = { "denari", "coppe", "spade", "bastoni" };
    if (!carta_valida(c)) {
        fprintf(out, "carta non valida");
        return;
    }
    switch (c.valore) {
        case 1:  fprintf(out, "asso");    break;
        case 8:  fprintf(out, "fante");   break;
        case 9:  fprintf(out, "cavallo"); break;
        case 10: fprintf(out, "re");      break;
        default: fprintf(out, "%d", c.valore);
    }
    fprintf(out, " di %s", semi[c.seme]);
}
