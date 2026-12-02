/*
 * Esercizio 5.7 - Invertire e fondere
 *
 * lista_fondi(&a, &b) prende due liste ordinate e ne restituisce una sola,
 * ordinata, fatta con gli stessi nodi: nessuna malloc e nessuna free, cambiano
 * soltanto i collegamenti. lista_inverti e' quella del capitolo, in forma
 * ricorsiva. Il programma legge due righe di interi dallo standard input (una
 * riga vuota e' una lista vuota), costruisce le due liste con lista_ordinato,
 * le fonde, inverte il risultato e lo stampa.
 *
 *     printf '1 4 9\n2 3 10 12\n' | ./bin/e07
 *
 * Scelte. La fusione usa due volte la tecnica del capitolo. Il risultato si
 * costruisce scrivendo sempre nel suo ULTIMO collegamento (pp: prima la
 * variabile fusa, poi il next dell'ultimo nodo attaccato), quindi il primo
 * nodo non e' un caso speciale. E il nodo si stacca dalla lista di partenza
 * attraverso il suo collegamento di testa (da, che vale a oppure b):
 * *da = n->next e' la stessa riga per tutte e due. Quando una lista finisce,
 * il resto dell'altra si attacca intero con un solo assegnamento. A parita' di
 * valore passa prima il nodo di a: la fusione e' stabile. Se a e b sono lo
 * stesso indirizzo la funzione restituisce quella lista e la lascia vuota.
 *
 * L'inversione ricorsiva segue la definizione: una lista vuota o di un nodo e'
 * gia' invertita; altrimenti si inverte il resto, e il vecchio secondo nodo
 * (che il primo indica ancora, ed e' diventato l'ultimo) riceve come
 * successivo il primo. Una chiamata per nodo: su liste molto lunghe esaurisce
 * lo stack, e la versione con il ciclo del capitolo resta quella da usare.
 *
 * Errore tipico evitato: lasciare *a e *b come erano. I nodi sono passati
 * alla lista restituita, e una vecchia testa che li raggiunge ancora porta a
 * liberarli due volte. lista_fondi finisce con *a = *b = NULL, e il programma
 * lo mostra: stampa le due liste dopo la fusione e poi chiama lista_libera su
 * tutte e tre, senza errori.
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

/* Fonde due liste ordinate (crescenti) in una sola lista ordinata e la
 * restituisce. Usa gli stessi nodi: non alloca e non libera. I nodi passano
 * alla lista restituita, e *a e *b restano liste vuote. Costo: lineare nella
 * somma delle lunghezze. */
Nodo *lista_fondi(Nodo **a, Nodo **b) {
    Nodo *fusa = NULL;
    Nodo **pp = &fusa;                           /* l'ultimo collegamento del risultato */
    while (*a != NULL && *b != NULL) {
        Nodo **da = (*b)->valore < (*a)->valore ? b : a;     /* a parita', da a */
        Nodo *n = *da;
        *da = n->next;                           /* la lista di partenza lo salta */
        *pp = n;                                 /* il risultato lo riceve in fondo */
        pp = &n->next;
    }
    *pp = *a != NULL ? *a : *b;                  /* il resto di quella non finita */
    *a = NULL;                                   /* i nodi non sono piu' loro */
    *b = NULL;
    return fusa;
}

/* Rovescia la lista sul posto, in forma ricorsiva. Una chiamata per nodo. */
void lista_inverti(Nodo **testa) {
    Nodo *primo = *testa;
    if (primo == NULL || primo->next == NULL) return;    /* zero o un nodo: gia' fatta */
    Nodo *resto = primo->next;
    lista_inverti(&resto);                       /* resto: la testa del resto invertito */
    primo->next->next = primo;                   /* il vecchio secondo ora e' l'ultimo */
    primo->next = NULL;                          /* e il vecchio primo chiude la lista */
    *testa = resto;
}

/* ---- il programma ---- */

/* Legge una riga di interi e li inserisce in ordine in *testa. Si ferma al
 * primo elemento che non e' un numero. false se manca la memoria. */
static bool leggi_lista(Nodo **testa) {
    char riga[1024];
    if (fgets(riga, sizeof riga, stdin) == NULL) return true;    /* niente riga: vuota */
    char *p = riga;
    for (;;) {
        char *fine;
        long v = strtol(p, &fine, 10);
        if (fine == p) return true;              /* finiti i numeri */
        if (!lista_ordinato(testa, (int)v)) return false;
        p = fine;
    }
}

int main(void) {
    Nodo *a = NULL, *b = NULL;
    if (!leggi_lista(&a) || !leggi_lista(&b)) {
        fprintf(stderr, "memoria esaurita\n");
        lista_libera(&a);
        lista_libera(&b);
        return 1;
    }
    printf("a:         ");
    lista_stampa(a);
    printf("b:         ");
    lista_stampa(b);

    Nodo *fusa = lista_fondi(&a, &b);
    printf("fusa:      ");
    lista_stampa(fusa);
    printf("a dopo:    ");
    lista_stampa(a);                             /* vuote: i nodi sono di fusa */
    printf("b dopo:    ");
    lista_stampa(b);

    lista_inverti(&fusa);
    printf("invertita: ");
    lista_stampa(fusa);

    lista_libera(&a);                            /* non fanno niente, e va bene cosi' */
    lista_libera(&b);
    lista_libera(&fusa);
    return 0;
}
