/*
 * Esercizio 5.8 - Togliere secondo un criterio
 *
 * lista_senza_doppioni lascia una sola copia di ogni valore in una lista
 * ORDINATA; lista_rimuovi_se toglie tutti i nodi per cui una callback
 * risponde true e dice quanti ne ha tolti. Il programma legge interi dallo
 * standard input, li tiene in ordine con lista_ordinato (cosi' i valori
 * uguali sono vicini, come senza_doppioni richiede), toglie i doppioni, poi i
 * pari, poi i maggiori della soglia data sulla riga di comando.
 *
 *     printf '4 4 4 1 9 7 7 2 12\n' | ./bin/e08 7
 *
 * Scelte: tutte e due le funzioni sono il ciclo di lista_rimuovi_tutti del
 * capitolo, con pp che cammina sui collegamenti: togliere il primo nodo,
 * l'ultimo o uno in mezzo e' la stessa riga, *pp = via->next. In
 * senza_doppioni si toglie il nodo che ha un successivo con lo stesso valore:
 * di un gruppo di uguali resta l'ultimo. Restituisce anche lei quanti nodi ha
 * tolto (l'enunciato non lo chiede, ma costa niente e serve alle prove). La
 * callback ha la forma delle altre del corso: il valore e un void *ctx che
 * rimuovi_se passa senza guardarlo. e_pari non lo usa e riceve NULL;
 * maggiore_di ci trova l'indirizzo della soglia, una variabile di main. La
 * soglia non e' una variabile globale: il contesto serve a questo.
 *
 * Errore tipico evitato: avanzare dopo aver tolto. Tolto un nodo, il
 * collegamento su cui pp e' fermo indica gia' il successivo, che va ancora
 * esaminato: pp avanza SOLO nel ramo in cui il nodo resta. Chi avanza
 * comunque, con tre valori uguali di seguito ne lascia uno ogni due
 * ("4 4 4" diventa "4 4"), e con due soli doppioni non se ne accorge.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Nodo Nodo;
struct Nodo {
    int valore;
    Nodo *next;
};

/* un nodo nuovo sullo heap, o NULL */
static Nodo *nodo_new(int valore, Nodo *next) {
    Nodo *n = malloc(sizeof *n);
    if (n == NULL) return NULL;
    n->valore = valore;
    n->next = next;
    return n;
}

void lista_stampa(const Nodo *testa) {
    for (const Nodo *p = testa; p != NULL; p = p->next)
        printf("%d -> ", p->valore);
    printf("NULL\n");
}

/* in ordine: davanti al primo nodo che non e' minore */
bool lista_ordinato(Nodo **testa, int valore) {
    Nodo **pp = testa;
    while (*pp != NULL && (*pp)->valore < valore) pp = &(*pp)->next;
    Nodo *nuovo = nodo_new(valore, *pp);
    if (nuovo == NULL) return false;
    *pp = nuovo;
    return true;
}

void lista_libera(Nodo **testa) {
    Nodo *p = *testa;
    while (p != NULL) {
        Nodo *prossimo = p->next;
        free(p);
        p = prossimo;
    }
    *testa = NULL;
}

/* ---- le due funzioni dell'esercizio ---- */

/* In una lista ordinata lascia una sola copia di ogni valore. Restituisce
 * quanti nodi ha tolto. Se la lista non e' ordinata toglie soltanto i
 * doppioni che si trovano vicini. Costo: lineare. */
size_t lista_senza_doppioni(Nodo **testa) {
    size_t tolti = 0;
    Nodo **pp = testa;
    while (*pp != NULL) {
        Nodo *via = *pp;
        if (via->next != NULL && via->next->valore == via->valore) {
            *pp = via->next;                     /* pp resta fermo: il prossimo e' da esaminare */
            free(via);
            tolti++;
        } else {
            pp = &via->next;                     /* avanza solo se non ha tolto */
        }
    }
    return tolti;
}

/* Toglie tutti i nodi per cui criterio(valore, ctx) risponde true.
 * Restituisce quanti ne ha tolti. ctx viene passato alla callback com'e'.
 * Costo: lineare, una chiamata a criterio per nodo. */
size_t lista_rimuovi_se(Nodo **testa, bool (*criterio)(int valore, void *ctx), void *ctx) {
    size_t tolti = 0;
    Nodo **pp = testa;
    while (*pp != NULL) {
        if (criterio((*pp)->valore, ctx)) {
            Nodo *via = *pp;
            *pp = via->next;                     /* pp resta fermo */
            free(via);
            tolti++;
        } else {
            pp = &(*pp)->next;                   /* avanza solo se non ha tolto */
        }
    }
    return tolti;
}

/* ---- i due criteri ---- */

static bool e_pari(int valore, void *ctx) {
    (void)ctx;                                   /* non le serve niente */
    return valore % 2 == 0;
}

/* ctx: l'indirizzo di un int, la soglia */
static bool maggiore_di(int valore, void *ctx) {
    const int *soglia = ctx;
    return valore > *soglia;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "uso: %s soglia < numeri\n", argv[0]);
        return 2;
    }
    char *fine;
    long letta = strtol(argv[1], &fine, 10);
    if (fine == argv[1] || *fine != '\0') {
        fprintf(stderr, "%s: la soglia non e' un intero\n", argv[1]);
        return 2;
    }
    int soglia = (int)letta;

    Nodo *lista = NULL;
    int x;
    while (scanf("%d", &x) == 1) {
        if (!lista_ordinato(&lista, x)) {
            fprintf(stderr, "memoria esaurita\n");
            lista_libera(&lista);
            return 1;
        }
    }
    printf("in ordine:         ");
    lista_stampa(lista);

    size_t tolti = lista_senza_doppioni(&lista);
    printf("senza doppioni:    ");
    lista_stampa(lista);
    printf("  tolti %zu\n", tolti);

    tolti = lista_rimuovi_se(&lista, e_pari, NULL);
    printf("senza i pari:      ");
    lista_stampa(lista);
    printf("  tolti %zu\n", tolti);

    tolti = lista_rimuovi_se(&lista, maggiore_di, &soglia);
    printf("fino a %-11d ", soglia);
    lista_stampa(lista);
    printf("  tolti %zu\n", tolti);

    lista_libera(&lista);
    return 0;
}
