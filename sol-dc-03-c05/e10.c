/*
 * Esercizio 5.10 - I polinomi
 *
 * Un polinomio a coefficienti interi e' la lista dei suoi termini non nulli,
 * ciascuno con grado e coefficiente. La lista e' ordinata per grado
 * DECRESCENTE e ha al piu' un termine per grado; il polinomio nullo e' la
 * lista vuota. Ci sono pol_aggiungi, pol_somma, pol_prodotto, pol_valuta,
 * pol_stampa, e in piu' pol_grado e pol_libera. Il programma non legge
 * niente: calcola e stampa i due esempi dell'enunciato.
 *
 *     ./bin/e10
 *     (x^2 + 2x + 1) * (x - 1) = x^3 + x^2 - x - 1
 *     (3x^4 - x) + (-3x^4 + x) = 0
 *
 * Scelte. Tutto passa da pol_aggiungi(&p, coefficiente, grado), che e'
 * lista_ordinato con un caso in piu': pp cammina sui collegamenti finche' i
 * gradi sono maggiori; se si ferma su un termine dello stesso grado somma i
 * coefficienti, altrimenti inserisce li'. E' l'unica funzione che crea o
 * toglie termini, quindi e' l'unica che deve mantenere le due regole della
 * lista (ordine, niente coefficienti nulli); somma e prodotto la chiamano e
 * basta, come dice il suggerimento. Costa un cammino per chiamata: la somma
 * e' quadratica nel numero dei termini e il prodotto cubico, e per polinomi
 * da esercizio va bene (per la somma una fusione come quella del 5.7 sarebbe
 * lineare). pol_somma e pol_prodotto scrivono il risultato in un parametro
 * d'uscita e restituiscono un bool: un Termine * restituito non potrebbe
 * distinguere la memoria esaurita dal polinomio nullo, che sono tutti e due
 * NULL. pol_valuta usa la regola di Horner saltando i gradi che mancano, e
 * restituisce un long long. Nessun controllo di overflow su coefficienti e
 * valori.
 *
 * Errore tipico evitato: il termine che si annulla. Sommando 3x^4 e -3x^4 il
 * coefficiente diventa zero, e pol_aggiungi TOGLIE il termine dalla lista
 * (con pp: *pp = via->next, senza casi per il primo); per la stessa ragione
 * non inserisce mai un coefficiente zero. Cosi' il secondo esempio e' la
 * lista vuota: viene stampato "0" e non "0x^4 + 0x", e pol_grado risponde che
 * un grado non c'e', invece di 4.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Termine Termine;
struct Termine {
    int coefficiente;            /* mai zero */
    unsigned grado;
    Termine *next;               /* il termine di grado minore che segue */
};

void pol_libera(Termine **p) {
    Termine *t = *p;
    while (t != NULL) {
        Termine *prossimo = t->next;             /* prima si salva il prossimo */
        free(t);
        t = prossimo;
    }
    *p = NULL;
}

/* Somma al polinomio il termine coefficiente * x^grado. Se il grado c'e' gia'
 * i coefficienti si sommano, e se il risultato e' zero il termine sparisce.
 * false, e il polinomio resta com'era, se manca la memoria. Costo: lineare
 * nel numero dei termini. */
bool pol_aggiungi(Termine **p, int coefficiente, unsigned grado) {
    if (coefficiente == 0) return true;          /* niente da aggiungere */
    Termine **pp = p;
    while (*pp != NULL && (*pp)->grado > grado) pp = &(*pp)->next;

    if (*pp != NULL && (*pp)->grado == grado) {  /* il grado c'e' gia' */
        (*pp)->coefficiente += coefficiente;
        if ((*pp)->coefficiente == 0) {          /* si e' annullato: va tolto */
            Termine *via = *pp;
            *pp = via->next;
            free(via);
        }
        return true;
    }

    Termine *nuovo = malloc(sizeof *nuovo);      /* davanti al primo di grado minore */
    if (nuovo == NULL) return false;
    nuovo->coefficiente = coefficiente;
    nuovo->grado = grado;
    nuovo->next = *pp;
    *pp = nuovo;
    return true;
}

/* Aggiunge a *p tutti i termini di q moltiplicati per coefficiente * x^grado.
 * Con (1, 0) e' "p += q". false se manca la memoria (e *p resta a meta'). */
static bool pol_accumula(Termine **p, const Termine *q, int coefficiente, unsigned grado) {
    for (const Termine *t = q; t != NULL; t = t->next)
        if (!pol_aggiungi(p, t->coefficiente * coefficiente, t->grado + grado)) return false;
    return true;
}

/* a + b in *somma, un polinomio nuovo che e' del chiamante (pol_libera); a e
 * b non cambiano. *somma deve essere un polinomio vuoto. false, e *somma
 * resta vuoto, se manca la memoria. */
bool pol_somma(const Termine *a, const Termine *b, Termine **somma) {
    if (pol_accumula(somma, a, 1, 0) && pol_accumula(somma, b, 1, 0)) return true;
    pol_libera(somma);
    return false;
}

/* a * b in *prodotto, con le stesse regole di pol_somma: ogni termine di a
 * per ogni termine di b, e pol_aggiungi riunisce quelli dello stesso grado. */
bool pol_prodotto(const Termine *a, const Termine *b, Termine **prodotto) {
    for (const Termine *t = a; t != NULL; t = t->next) {
        if (!pol_accumula(prodotto, b, t->coefficiente, t->grado)) {
            pol_libera(prodotto);
            return false;
        }
    }
    return true;
}

/* Il grado, in *grado. false se il polinomio e' nullo: non ha un grado. */
bool pol_grado(const Termine *p, unsigned *grado) {
    if (p == NULL) return false;
    *grado = p->grado;                           /* in ordine: il primo e' il piu' alto */
    return true;
}

/* Il valore del polinomio in x, con la regola di Horner: si scende di grado
 * moltiplicando per x, e a ogni termine presente si somma il coefficiente. */
long long pol_valuta(const Termine *p, long long x) {
    long long valore = 0;
    unsigned grado = p != NULL ? p->grado : 0;
    for (const Termine *t = p; t != NULL; t = t->next) {
        for (; grado > t->grado; grado--) valore *= x;       /* anche i gradi che mancano */
        valore += t->coefficiente;
    }
    for (; grado > 0; grado--) valore *= x;
    return valore;
}

/* Stampa il polinomio senza andare a capo: "x^3 + x^2 - x - 1", "-3x^4 + x",
 * e "0" per il polinomio nullo. */
void pol_stampa(const Termine *p) {
    if (p == NULL) {
        printf("0");
        return;
    }
    for (const Termine *t = p; t != NULL; t = t->next) {
        /* il segno: attaccato al primo termine, fra spazi per gli altri */
        bool negativo = t->coefficiente < 0;
        if (t == p) printf("%s", negativo ? "-" : "");
        else printf(" %c ", negativo ? '-' : '+');

        /* il valore assoluto in un long long: -INT_MIN non sta in un int */
        long long c = t->coefficiente;
        if (negativo) c = -c;
        if (c != 1 || t->grado == 0) printf("%lld", c);      /* l'1 davanti a x non si scrive */
        if (t->grado >= 1) printf("x");
        if (t->grado >= 2) printf("^%u", t->grado);
    }
}

/* ---- il programma ---- */

static void stampa_grado(const Termine *p) {
    unsigned grado;
    if (pol_grado(p, &grado)) printf("grado %u", grado);
    else printf("polinomio nullo, nessun grado");
}

/* Stampa "(a) op (b) = r", il grado di r e una verifica in x. */
static void mostra(const Termine *a, char op, const Termine *b, const Termine *r, long long x) {
    printf("(");
    pol_stampa(a);
    printf(") %c (", op);
    pol_stampa(b);
    printf(") = ");
    pol_stampa(r);
    printf("\n    ");
    stampa_grado(r);
    printf("; in x = %lld: %lld %c %lld = %lld\n", x, pol_valuta(a, x), op, pol_valuta(b, x),
           pol_valuta(r, x));
}

int main(void) {
    Termine *a = NULL, *b = NULL, *c = NULL, *d = NULL;      /* quattro polinomi nulli */
    Termine *prodotto = NULL, *somma = NULL;

    /* i termini in ordine sparso: pol_aggiungi li mette al loro posto */
    bool ok = pol_aggiungi(&a, 2, 1) && pol_aggiungi(&a, 1, 0) && pol_aggiungi(&a, 1, 2)   /* x^2 + 2x + 1 */
           && pol_aggiungi(&b, -1, 0) && pol_aggiungi(&b, 1, 1)                           /* x - 1 */
           && pol_aggiungi(&c, 3, 4) && pol_aggiungi(&c, -1, 1)                           /* 3x^4 - x */
           && pol_aggiungi(&d, 1, 1) && pol_aggiungi(&d, -3, 4)                           /* x - 3x^4 */
           && pol_prodotto(a, b, &prodotto)
           && pol_somma(c, d, &somma);

    if (ok) {
        mostra(a, '*', b, prodotto, 2);
        mostra(c, '+', d, somma, 2);
    } else {
        fprintf(stderr, "memoria esaurita\n");
    }

    pol_libera(&a);
    pol_libera(&b);
    pol_libera(&c);
    pol_libera(&d);
    pol_libera(&prodotto);
    pol_libera(&somma);
    return ok ? 0 : 1;
}
