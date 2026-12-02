/* e08_insieme.c: lo stesso contratto di e07_insieme.h, con l'array ORDINATO
 * (crescente) che cresce per raddoppio.
 * La ricerca scorre dall'inizio e si ferma al primo elemento non minore di x:
 * se e' x l'ha trovato, se e' piu' grande x non c'e', e in tutti e due i casi
 * quello e' il posto di x. insieme_aggiungi: lineare (ricerca, poi gli
 * elementi piu' grandi salgono di un posto). insieme_contiene: lineare.
 * insieme_togli: lineare (ricerca, poi i piu' grandi scendono di un posto:
 * qui l'ordine va conservato). insieme_quanti: costante.
 * Gli andamenti sono quelli scritti nell'header: cambia il numero di passi,
 * non la forma della crescita. */
#include "e07_insieme.h"
#include "e08_confronti.h"

#include <stdlib.h>

struct Insieme {
    int *v;                      /* v[0] < v[1] < ... < v[n - 1] */
    size_t n, cap;
};

static size_t confronti = 0;     /* del modulo: tutti gli insiemi insieme */

/* un confronto fra due elementi: negativo, zero o positivo */
static int confronta(int a, int b) {
    confronti++;
    return (a > b) - (a < b);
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

/* Il posto di x: l'indice del primo elemento non minore di x, o s->n se sono
 * tutti minori. *trovato dice se in quel posto c'e' proprio x. */
static size_t posto(const Insieme *s, int x, bool *trovato) {
    *trovato = false;
    for (size_t i = 0; i < s->n; i++) {
        int c = confronta(s->v[i], x);
        if (c >= 0) {                                /* uguale o piu' grande: fermi */
            *trovato = c == 0;
            return i;
        }
    }
    return s->n;
}

bool insieme_aggiungi(Insieme *s, int x) {
    bool trovato;
    size_t qui = posto(s, x, &trovato);
    if (trovato) return false;                       /* c'era gia' */
    if (s->n == s->cap) {
        size_t cap = s->cap == 0 ? 4 : s->cap * 2;
        int *v = realloc(s->v, cap * sizeof *v);
        if (v == NULL) return false;                 /* memoria: vedi il contratto */
        s->v = v;
        s->cap = cap;
    }
    for (size_t i = s->n; i > qui; i--) s->v[i] = s->v[i - 1];   /* fanno posto */
    s->v[qui] = x;
    s->n++;
    return true;
}

bool insieme_contiene(const Insieme *s, int x) {
    bool trovato;
    posto(s, x, &trovato);
    return trovato;
}

bool insieme_togli(Insieme *s, int x) {
    bool trovato;
    size_t qui = posto(s, x, &trovato);
    if (!trovato) return false;
    for (size_t i = qui + 1; i < s->n; i++) s->v[i - 1] = s->v[i];   /* chiudono il buco */
    s->n--;
    return true;
}

size_t insieme_quanti(const Insieme *s) {
    return s->n;
}
