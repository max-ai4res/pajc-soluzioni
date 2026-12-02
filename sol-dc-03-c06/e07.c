/*
 * Esercizio 6.7 - Ordinare inserendo, e trasformare
 *
 * Due funzioni in piu' per la lista generica. lista_ordina(l, cmp, ctx)
 * riordina la lista sul posto senza allocare; lista_mappa(l, trasforma, ctx,
 * libera) restituisce una lista nuova con i risultati di trasforma applicata a
 * ogni dato. Il programma legge parole dallo standard input, le ordina per
 * lunghezza, poi in ordine alfabetico, e costruisce con lista_mappa la lista
 * delle loro lunghezze.
 *
 *     printf 'pera fico banana uva mela kiwi\n' | ./bin/e07
 *
 * Scelte. lista_ordina e' l'ordinamento per inserimento fatto con i
 * collegamenti: stacca il primo nodo della lista vecchia e lo innesta al suo
 * posto in una catena nuova, cercando il collegamento con un Nodo **pp come in
 * lista_inserisci. Nessuna malloc e nessuna free: i nodi sono gli stessi, i
 * dati non si muovono, cambiano solo i next (e alla fine testa e coda della
 * Lista). Il nodo va DOPO quelli uguali a lui (si avanza finche' cmp <= 0),
 * cosi' l'ordinamento e' stabile: fra le parole della stessa lunghezza resta
 * l'ordine che avevano. Il costo e' quadratico nel caso peggiore, che qui e'
 * la lista gia' ordinata; il contesto dei due comparatori e' un contatore dei
 * confronti, e il programma lo stampa.
 *
 * lista_mappa non sa che cosa produce la callback, quindi non sa come
 * liberarlo: lo riceve come quarto parametro e lo passa alla lista nuova. Se
 * trasforma restituisce NULL o manca la memoria per un nodo, la funzione
 * libera cio' che ha costruito fin li' (con quella stessa libera) e
 * restituisce NULL: o la lista intera o niente. L'ordine alfabetico e' quello
 * di strcmp, in cui le maiuscole vengono prima delle minuscole. Le parole
 * sono lette con un limite di 63 caratteri: una piu' lunga viene spezzata.
 *
 * Errore tipico evitato: non sapere di chi sono i risultati di mappa. La
 * callback lunghezza_new alloca un size_t per ogni parola: sono blocchi nuovi,
 * della lista nuova, che viene creata con free e li libera da sola. Una
 * callback che restituisse l'indirizzo del dato di partenza (la parola
 * stessa) darebbe due liste che indicano gli stessi blocchi: in quel caso la
 * lista nuova va chiesta con libera NULL, perche' una sola delle due puo'
 * possederli, altrimenti ogni parola viene liberata due volte.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- la lista generica ---- */

typedef void (*Libera)(void *dato);                      /* come si libera */
typedef void (*Visita)(void *dato, void *ctx);           /* che cosa farne */
typedef int  (*ConfrontoCtx)(const void *a, const void *b, void *ctx);
typedef void *(*Trasforma)(const void *dato, void *ctx); /* un dato nuovo, o NULL */

typedef struct Nodo Nodo;
struct Nodo {
    void *dato;
    Nodo *next;
};

typedef struct {
    Nodo *testa, *coda;
    size_t n;
    Libera libera;               /* NULL: i dati non sono della lista */
} Lista;

/* Una lista vuota, o NULL se manca la memoria. libera dice come distruggere
 * un dato; NULL: i dati non sono della lista, che non li tocca. */
Lista *lista_new(Libera libera) {
    Lista *l = malloc(sizeof *l);
    if (l == NULL) return NULL;
    *l = (Lista){ .testa = NULL, .coda = NULL, .n = 0, .libera = libera };
    return l;
}

/* Libera i nodi e, se la lista li possiede, i dati. Accetta NULL. */
void lista_free(Lista *l) {
    if (l == NULL) return;
    Nodo *p = l->testa;
    while (p != NULL) {
        Nodo *prossimo = p->next;
        if (l->libera != NULL) l->libera(p->dato);
        free(p);
        p = prossimo;
    }
    free(l);
}

/* Aggiunge in fondo. Il dato non puo' essere NULL. false se manca la memoria:
 * in quel caso il dato resta di chi chiama. Costo: costante. */
bool lista_aggiungi(Lista *l, void *dato) {
    Nodo *nuovo = malloc(sizeof *nuovo);
    if (nuovo == NULL) return false;
    nuovo->dato = dato;
    nuovo->next = NULL;
    Nodo **pp = l->coda == NULL ? &l->testa : &l->coda->next;
    *pp = nuovo;
    l->coda = nuovo;
    l->n++;
    return true;
}

/* Chiama f su ogni dato, dal primo all'ultimo. */
void lista_per_ognuno(const Lista *l, Visita f, void *ctx) {
    for (const Nodo *p = l->testa; p != NULL; p = p->next) f(p->dato, ctx);
}

size_t lista_quanti(const Lista *l) {
    return l->n;
}

/* ---- le due funzioni dell'esercizio ---- */

/* Riordina la lista sul posto secondo cmp, dal minore al maggiore. Non alloca
 * e non libera: usa gli stessi nodi e cambia solo i collegamenti. Stabile: i
 * dati uguali secondo cmp restano nell'ordine in cui erano. Costo: quadratico
 * nel caso peggiore (lista gia' ordinata), lineare se e' ordinata al
 * contrario. */
void lista_ordina(Lista *l, ConfrontoCtx cmp, void *ctx) {
    Nodo *resto = l->testa;                      /* cio' che resta da sistemare */
    Nodo *ordinata = NULL;                       /* la lista nuova: stessi nodi */
    Nodo *ultimo = NULL;
    while (resto != NULL) {
        Nodo *n = resto;                         /* stacca il primo */
        resto = n->next;
        Nodo **pp = &ordinata;                   /* cerca il suo collegamento */
        while (*pp != NULL && cmp((*pp)->dato, n->dato, ctx) <= 0) pp = &(*pp)->next;
        n->next = *pp;                           /* e lo innesta li' */
        *pp = n;
        if (n->next == NULL) ultimo = n;         /* e' finito in fondo */
    }
    l->testa = ordinata;
    l->coda = ultimo;                            /* NULL se la lista e' vuota */
}

/* Una lista nuova con trasforma(dato, ctx) per ogni dato di l, nello stesso
 * ordine. I risultati sono della lista nuova, che li liberera' con libera
 * (NULL se trasforma restituisce dati che sono di qualcun altro). La lista l
 * non cambia. NULL se manca la memoria o se trasforma restituisce NULL: in
 * quel caso i risultati gia' ottenuti sono stati liberati. La lista
 * restituita e' di chi chiama: lista_free. */
Lista *lista_mappa(const Lista *l, Trasforma trasforma, void *ctx, Libera libera) {
    Lista *nuova = lista_new(libera);
    if (nuova == NULL) return NULL;
    for (const Nodo *p = l->testa; p != NULL; p = p->next) {
        void *risultato = trasforma(p->dato, ctx);
        if (risultato == NULL || !lista_aggiungi(nuova, risultato)) {
            /* il risultato non e' entrato nella lista: va liberato a parte */
            if (risultato != NULL && libera != NULL) libera(risultato);
            lista_free(nuova);
            return NULL;
        }
    }
    return nuova;
}

/* ---- le callback: qui si sa che nelle liste ci sono parole e lunghezze ---- */

/* il contesto dei comparatori: un contatore dei confronti */
static int per_lunghezza(const void *a, const void *b, void *ctx) {
    size_t *confronti = ctx;
    ++*confronti;
    size_t x = strlen(a), y = strlen(b);
    return (x > y) - (x < y);
}

static int alfabetico(const void *a, const void *b, void *ctx) {
    size_t *confronti = ctx;
    ++*confronti;
    return strcmp(a, b);
}

/* la trasformazione: un size_t NUOVO sullo heap con la lunghezza della parola */
static void *lunghezza_new(const void *dato, void *ctx) {
    (void)ctx;
    const char *parola = dato;
    size_t *lung = malloc(sizeof *lung);
    if (lung != NULL) *lung = strlen(parola);
    return lung;
}

static void stampa_parola(void *dato, void *ctx) {
    (void)ctx;
    const char *parola = dato;
    printf(" %s", parola);
}

static void stampa_lunghezza(void *dato, void *ctx) {
    (void)ctx;
    const size_t *lung = dato;
    printf(" %zu", *lung);
}

/* ---- il programma ---- */

/* una copia di s sullo heap, o NULL (strdup non e' C17) */
static char *str_dup(const char *s) {
    size_t lung = strlen(s) + 1;
    char *copia = malloc(lung);
    if (copia != NULL) memcpy(copia, s, lung);
    return copia;
}

static void stampa(const char *titolo, const Lista *parole) {
    printf("%s", titolo);
    lista_per_ognuno(parole, stampa_parola, NULL);
    printf("\n");
}

int main(void) {
    Lista *parole = lista_new(free);             /* le copie sono della lista */
    if (parole == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 1;
    }

    char parola[64];
    while (scanf("%63s", parola) == 1) {
        char *copia = str_dup(parola);
        if (copia == NULL || !lista_aggiungi(parole, copia)) {
            free(copia);                         /* non e' entrata: e' ancora nostra */
            fprintf(stderr, "memoria esaurita\n");
            lista_free(parole);
            return 1;
        }
    }
    printf("parole: %zu\n", lista_quanti(parole));
    stampa("lette:         ", parole);

    size_t confronti = 0;
    lista_ordina(parole, per_lunghezza, &confronti);
    stampa("per lunghezza: ", parole);
    printf("               (%zu confronti)\n", confronti);

    confronti = 0;
    lista_ordina(parole, alfabetico, &confronti);
    stampa("alfabetico:    ", parole);
    printf("               (%zu confronti)\n", confronti);

    /* i risultati sono blocchi nuovi: la lista nuova li possiede, con free */
    Lista *lunghezze = lista_mappa(parole, lunghezza_new, NULL, free);
    if (lunghezze == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        lista_free(parole);
        return 1;
    }
    printf("lunghezze:     ");
    lista_per_ognuno(lunghezze, stampa_lunghezza, NULL);
    printf("\n");

    lista_free(lunghezze);                       /* nodi e size_t */
    lista_free(parole);                          /* nodi e parole */
    return 0;
}
