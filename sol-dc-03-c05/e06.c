/*
 * Esercizio 5.6 - Le prime funzioni
 *
 * Cinque funzioni che leggono la lista di interi del capitolo: lista_somma,
 * lista_massimo, lista_contiene, lista_ennesimo e lista_uguali. Il programma
 * legge interi dallo standard input, li mette in una lista nell'ordine di
 * lettura e le prova tutte; il valore da cercare con lista_contiene si puo'
 * dare sulla riga di comando (se manca e' 0).
 *
 *     printf '3 5 7 5\n' | ./bin/e06 7
 *
 * Scelte: tutte e cinque ricevono const Nodo *, perche' leggono soltanto (la
 * regola per le firme del capitolo), e sono tutte lo stesso for. La somma e'
 * un long long: una lista di int puo' superare INT_MAX molto prima di essere
 * lunga. lista_massimo e lista_ennesimo rispondono con un bool e scrivono il
 * valore in un parametro d'uscita: con la lista vuota, o con un indice oltre
 * la fine, non c'e' nessun int da restituire che non possa essere scambiato
 * per un valore vero. Quando rispondono false il parametro non viene toccato.
 * lista_uguali fa avanzare le due liste insieme e alla fine controlla che
 * siano finite TUTTE E DUE: fermarsi quando finisce la prima direbbe che
 * "3 -> 5" e "3 -> 5 -> 7" sono uguali. Due liste vuote sono uguali.
 *
 * Errore tipico evitato: costruire la lista chiamando lista_in_coda per ogni
 * numero letto. Ogni chiamata ripercorre tutta la lista, e leggere n numeri
 * costa n*n/2 passi. Qui si tiene da parte l'indirizzo dell'ultimo
 * collegamento, un Nodo ** che all'inizio e' l'indirizzo della testa e poi
 * quello del next dell'ultimo nodo: aggiungere e' scrivere li', a costo
 * costante, e senza un caso speciale per la lista vuota. La stessa tecnica
 * serve a lista_copia.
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

size_t lista_quanti(const Nodo *testa) {
    size_t n = 0;
    for (const Nodo *p = testa; p != NULL; p = p->next) n++;
    return n;
}

void lista_libera(Nodo **testa) {
    Nodo *p = *testa;
    while (p != NULL) {
        Nodo *prossimo = p->next;                /* prima si salva il prossimo */
        free(p);
        p = prossimo;
    }
    *testa = NULL;
}

/* ---- le cinque funzioni dell'esercizio ---- */

/* La somma dei valori; 0 per la lista vuota. */
long long lista_somma(const Nodo *testa) {
    long long somma = 0;
    for (const Nodo *p = testa; p != NULL; p = p->next) somma += p->valore;
    return somma;
}

/* Il valore piu' grande, in *massimo. false, e *massimo resta com'era, se la
 * lista e' vuota. */
bool lista_massimo(const Nodo *testa, int *massimo) {
    if (testa == NULL) return false;
    int m = testa->valore;                       /* il primo, non 0 ne' INT_MIN */
    for (const Nodo *p = testa->next; p != NULL; p = p->next)
        if (p->valore > m) m = p->valore;
    *massimo = m;
    return true;
}

bool lista_contiene(const Nodo *testa, int valore) {
    for (const Nodo *p = testa; p != NULL; p = p->next)
        if (p->valore == valore) return true;
    return false;
}

/* Il valore del nodo numero i (il primo e' lo 0), in *valore. false, e *valore
 * resta com'era, se la lista ha meno di i + 1 nodi. Costo: i passi. */
bool lista_ennesimo(const Nodo *testa, size_t i, int *valore) {
    const Nodo *p = testa;
    while (p != NULL && i > 0) {
        p = p->next;
        i--;
    }
    if (p == NULL) return false;                 /* la lista e' finita prima */
    *valore = p->valore;
    return true;
}

/* true se le due liste hanno gli stessi valori nello stesso ordine. */
bool lista_uguali(const Nodo *a, const Nodo *b) {
    while (a != NULL && b != NULL) {
        if (a->valore != b->valore) return false;
        a = a->next;                             /* a e b sono copie: si possono muovere */
        b = b->next;
    }
    return a == NULL && b == NULL;               /* devono finire insieme */
}

/* ---- per il programma di prova ---- */

/* Una copia della lista, nello stesso ordine, in *copia (che deve essere una
 * lista vuota). false, e *copia resta vuota, se manca la memoria. */
static bool lista_copia(const Nodo *testa, Nodo **copia) {
    Nodo **ultimo = copia;                       /* l'ultimo collegamento della copia */
    for (const Nodo *p = testa; p != NULL; p = p->next) {
        *ultimo = nodo_new(p->valore, NULL);
        if (*ultimo == NULL) {
            lista_libera(copia);
            return false;
        }
        ultimo = &(*ultimo)->next;
    }
    return true;
}

static const char *si_no(bool b) { return b ? "si'" : "no"; }

static void stampa_ennesimo(const Nodo *lista, size_t i) {
    int v;
    if (lista_ennesimo(lista, i, &v)) printf("ennesimo(%zu): %d\n", i, v);
    else printf("ennesimo(%zu): non c'e'\n", i);
}

int main(int argc, char **argv) {
    int cercato = argc > 1 ? atoi(argv[1]) : 0;

    /* la lista nell'ordine di lettura: si scrive sempre nell'ultimo collegamento */
    Nodo *lista = NULL;
    Nodo **ultimo = &lista;                      /* all'inizio e' la testa */
    int x;
    while (scanf("%d", &x) == 1) {
        *ultimo = nodo_new(x, NULL);
        if (*ultimo == NULL) {
            fprintf(stderr, "memoria esaurita\n");
            lista_libera(&lista);
            return 1;
        }
        ultimo = &(*ultimo)->next;               /* poi e' il next del nodo nuovo */
    }

    size_t n = lista_quanti(lista);
    printf("lista:   ");
    lista_stampa(lista);
    printf("quanti:  %zu\n", n);
    printf("somma:   %lld\n", lista_somma(lista));

    int massimo;
    if (lista_massimo(lista, &massimo)) printf("massimo: %d\n", massimo);
    else printf("massimo: non c'e' (lista vuota)\n");

    printf("contiene %d: %s\n", cercato, si_no(lista_contiene(lista, cercato)));

    stampa_ennesimo(lista, 0);                   /* il primo */
    if (n > 1) stampa_ennesimo(lista, n - 1);    /* l'ultimo */
    if (n > 0) stampa_ennesimo(lista, n);        /* uno oltre la fine */

    /* uguali: con se stessa, con una copia, con la copia allungata di un nodo */
    Nodo *copia = NULL;
    if (!lista_copia(lista, &copia)) {
        fprintf(stderr, "memoria esaurita\n");
        lista_libera(&lista);
        return 1;
    }
    printf("uguale a se stessa: %s\n", si_no(lista_uguali(lista, lista)));
    printf("uguale alla copia: %s\n", si_no(lista_uguali(lista, copia)));

    if (copia != NULL) {                         /* stessa lunghezza, un valore diverso */
        copia->valore ^= 1;                      /* da pari a dispari o viceversa */
        printf("uguale alla copia con il primo valore cambiato: %s\n",
               si_no(lista_uguali(lista, copia)));
        copia->valore ^= 1;
    }

    ultimo = &copia;                             /* stessi valori, un nodo in piu' in fondo */
    while (*ultimo != NULL) ultimo = &(*ultimo)->next;
    *ultimo = nodo_new(cercato, NULL);
    if (*ultimo == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        lista_libera(&lista);
        lista_libera(&copia);
        return 1;
    }
    printf("uguale alla copia con un nodo in piu': %s (e al contrario: %s)\n",
           si_no(lista_uguali(lista, copia)), si_no(lista_uguali(copia, lista)));

    lista_libera(&copia);
    lista_libera(&lista);
    return 0;
}
