/*
 * Esercizio 6.6 - Tre tipi, una lista
 *
 * Una lista generica (lista_new, lista_aggiungi, lista_per_ognuno,
 * lista_trova, lista_free) usata nello stesso programma con tre tipi che la
 * lista non conosce: interi allocati sullo heap, stringhe letterali e Persona
 * con il nome sullo heap. Per ciascuna lista il programma stampa gli elementi
 * e ne cerca uno che c'e' e uno che non c'e'.
 *
 *     ./bin/e06
 *
 * Scelte. La lista e' quella del capitolo, ridotta alle cinque funzioni
 * chieste: il nodo tiene un void *, la Lista tiene testa, coda e la funzione
 * con cui liberare un dato. Le tre liste differiscono solo per quella
 * funzione, ed e' li' che si dichiara di chi sono i dati:
 *
 *     interi     lista_new(free)           un blocco per intero: basta free
 *     parole     lista_new(NULL)           letterali: non sono di nessuno
 *     persone    lista_new(persona_free)   due blocchi per persona
 *
 * Tutto cio' che il programma sa dei tre tipi sta nelle callback, e ognuna
 * comincia con la riga in cui il void * torna ad avere un tipo. Il contesto fa
 * da cattura: un accumulatore per la somma, il valore o il nome cercato.
 * lista_trova presta: il puntatore restituito resta della lista e non si
 * libera. Se lista_aggiungi fallisce il dato non e' entrato nella lista, ed e'
 * ancora di chi l'ha creato: metti() lo libera con la stessa funzione che la
 * lista avrebbe usato.
 *
 * Errore tipico evitato: creare la lista delle persone con lista_new(free).
 * Una Persona con il nome sullo heap sono due blocchi: free libera la struct
 * e perde il nome, uno per persona. Qui c'e' persona_free, che libera prima il
 * nome e poi la persona e ha la firma di una Libera, void (*)(void *). Vale
 * anche il contrario: le stringhe letterali non vengono da malloc, e la loro
 * lista si crea con NULL, perche' free su un letterale e' un errore.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- la lista generica ---- */

typedef void (*Libera)(void *dato);                      /* come si libera */
typedef void (*Visita)(void *dato, void *ctx);           /* che cosa farne */
typedef bool (*Criterio)(const void *dato, void *ctx);   /* e' quello cercato? */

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

/* Il primo dato che soddisfa il criterio, in prestito; NULL se non c'e'. */
void *lista_trova(const Lista *l, Criterio criterio, void *ctx) {
    for (const Nodo *p = l->testa; p != NULL; p = p->next)
        if (criterio(p->dato, ctx)) return p->dato;
    return NULL;
}

/* ---- primo tipo: interi sullo heap ---- */

static int *intero_new(int valore) {
    int *p = malloc(sizeof *p);
    if (p != NULL) *p = valore;
    return p;
}

/* ctx: l'indirizzo di un accumulatore per la somma */
static void stampa_intero(void *dato, void *ctx) {
    const int *v = dato;
    int *somma = ctx;
    printf(" %d", *v);
    *somma += *v;
}

/* ctx: l'indirizzo del valore cercato */
static bool vale(const void *dato, void *ctx) {
    const int *v = dato;
    return *v == *(const int *)ctx;
}

/* ---- secondo tipo: stringhe letterali ---- */

static void stampa_parola(void *dato, void *ctx) {
    (void)ctx;
    const char *s = dato;
    printf(" %s", s);
}

/* ctx: l'iniziale cercata */
static bool comincia_con(const void *dato, void *ctx) {
    const char *s = dato;
    return s[0] == *(const char *)ctx;
}

/* ---- terzo tipo: Persona, con il nome sullo heap ---- */

typedef struct {
    char *nome;                  /* sullo heap: e' della persona */
    int eta;
} Persona;

/* una copia di s sullo heap, o NULL (strdup non e' C17) */
static char *str_dup(const char *s) {
    size_t lung = strlen(s) + 1;
    char *copia = malloc(lung);
    if (copia != NULL) memcpy(copia, s, lung);
    return copia;
}

static Persona *persona_new(const char *nome, int eta) {
    Persona *p = malloc(sizeof *p);
    if (p == NULL) return NULL;
    p->nome = str_dup(nome);
    if (p->nome == NULL) {
        free(p);
        return NULL;
    }
    p->eta = eta;
    return p;
}

/* Due blocchi: prima il nome, poi la persona. Ha la firma di una Libera. */
static void persona_free(void *dato) {
    Persona *p = dato;
    if (p == NULL) return;
    free(p->nome);
    free(p);
}

static void stampa_persona(void *dato, void *ctx) {
    (void)ctx;
    const Persona *p = dato;
    printf(" %s(%d)", p->nome, p->eta);
}

/* ctx: il nome cercato */
static bool si_chiama(const void *dato, void *ctx) {
    const Persona *p = dato;
    return strcmp(p->nome, ctx) == 0;
}

/* ---- il programma ---- */

/* Mette dato in fondo a l. Se non ci riesce (dato NULL perche' la sua
 * creazione e' fallita, o nodo non allocato) il dato non e' entrato nella
 * lista: e' ancora nostro, e lo liberiamo qui. */
static bool metti(Lista *l, void *dato, Libera libera) {
    if (dato == NULL) return false;
    if (lista_aggiungi(l, dato)) return true;
    if (libera != NULL) libera(dato);
    return false;
}

static void cerca_intero(const Lista *interi, int cercato) {
    const int *v = lista_trova(interi, vale, &cercato);          /* in prestito */
    if (v != NULL) printf("  cerco %d: c'e'\n", *v);
    else printf("  cerco %d: non c'e'\n", cercato);
}

static void cerca_iniziale(const Lista *parole, char iniziale) {
    const char *s = lista_trova(parole, comincia_con, &iniziale);
    if (s != NULL) printf("  la prima con la %c: %s\n", iniziale, s);
    else printf("  la prima con la %c: non c'e'\n", iniziale);
}

static void cerca_persona(const Lista *persone, const char *nome) {
    /* il contesto e' un void *: il const si toglie qui, si_chiama non scrive */
    const Persona *p = lista_trova(persone, si_chiama, (void *)nome);
    if (p != NULL) printf("  cerco %s: %d anni\n", p->nome, p->eta);
    else printf("  cerco %s: non c'e'\n", nome);
}

int main(void) {
    Lista *interi = lista_new(free);             /* un blocco per dato */
    Lista *parole = lista_new(NULL);             /* letterali: in prestito */
    Lista *persone = lista_new(persona_free);    /* due blocchi per dato */
    bool ok = interi != NULL && parole != NULL && persone != NULL;

    static const int valori[] = { 7, 3, 12, 5 };
    for (size_t i = 0; ok && i < sizeof valori / sizeof valori[0]; i++)
        ok = metti(interi, intero_new(valori[i]), free);

    ok = ok && metti(parole, "lista", NULL) && metti(parole, "nodo", NULL)
            && metti(parole, "coda", NULL) && metti(parole, "testa", NULL);

    ok = ok && metti(persone, persona_new("Greta", 23), persona_free)
            && metti(persone, persona_new("Max", 19), persona_free)
            && metti(persone, persona_new("Loretta", 31), persona_free);

    if (!ok) {
        fprintf(stderr, "memoria esaurita\n");
        lista_free(interi);                      /* accettano NULL */
        lista_free(parole);
        lista_free(persone);
        return 1;
    }

    int somma = 0;
    printf("interi: ");
    lista_per_ognuno(interi, stampa_intero, &somma);
    printf("   (somma %d)\n", somma);
    cerca_intero(interi, 12);
    cerca_intero(interi, 4);

    printf("parole: ");
    lista_per_ognuno(parole, stampa_parola, NULL);
    printf("\n");
    cerca_iniziale(parole, 'c');
    cerca_iniziale(parole, 'z');

    printf("persone:");
    lista_per_ognuno(persone, stampa_persona, NULL);
    printf("\n");
    cerca_persona(persone, "Loretta");
    cerca_persona(persone, "Nami");

    lista_free(interi);                          /* nodi e interi */
    lista_free(parole);                          /* solo i nodi */
    lista_free(persone);                         /* nodi, nomi e persone */
    return 0;
}
