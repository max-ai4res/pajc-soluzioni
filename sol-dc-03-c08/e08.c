/*
 * Esercizio 8.8 - Insertion su una lista generica
 *
 * lista_ordina(Nodo **testa, ConfrontoCtx cmp, void *ctx) ordina una lista i
 * cui nodi tengono un void *: e' l'insertion sort del capitolo, con il
 * comparatore al posto del confronto fra interi. Non alloca e non copia: i
 * nodi si staccano uno alla volta dalla lista vecchia e si innestano in
 * quella nuova con pp, l'indirizzo del collegamento da cambiare.
 *
 * Il programma legge le parole dallo standard input (separate da spazi o a
 * capo), le mette in lista nell'ordine in cui arrivano e le vuole in ordine
 * di lunghezza e, a parita' di lunghezza, in ordine alfabetico. Lo ottiene
 * con due chiamate: prima per la chiave secondaria, l'alfabeto, poi per la
 * principale, la lunghezza. Stampa la lista e i confronti dopo ciascuna
 * passata:
 *
 *     ./bin/e08 < e08_parole.txt
 *     printf 'Max nami GRETA max Loretta greta\n' | ./bin/e08
 *
 * Con e08_parole.txt (26 parole): 190 confronti per l'alfabeto, 293 per la
 * lunghezza.
 *
 * Scelte: il contesto del comparatore e' il contatore dei confronti, come
 * cmp_int_conta. L'ordine alfabetico non distingue maiuscole e minuscole
 * (strcasecmp non e' C17: il confronto e' scritto a mano con tolower): cosi'
 * "Max" e "max" sono uguali per tutti e due i comparatori ma si riconoscono a
 * occhio, e nella stampa si vede che restano nell'ordine in cui sono
 * arrivati. Le parole possono essere lunghe quanto si vuole: il buffer di
 * lettura cresce per raddoppio. I controlli sono due. Dopo ogni passata: la
 * lista ha ancora tutti i nodi, e' in ordine secondo quel comparatore, e gli
 * uguali sono nell'ordine che avevano prima (ogni parola porta il `rango`,
 * il posto in lista prima della passata). Sul risultato finale: le lunghezze
 * non scendono, fra parole della stessa lunghezza l'ordine e' alfabetico, e
 * fra parole uguali in tutto resta l'ordine di arrivo. Il secondo controllo
 * e' quello che dice che la seconda passata non ha disfatto la prima.
 *
 * Errore tipico evitato: il minore al posto del minore o uguale. Il ciclo
 * che cerca il posto avanza finche' il nodo in lista NON e' maggiore di
 * quello da inserire (cmp <= 0), e quindi il nodo finisce DOPO tutti i suoi
 * uguali gia' inseriti. Con cmp < 0 finirebbe davanti: l'ordinamento
 * sarebbe instabile e rovescerebbe l'ordine degli uguali, cioe' la passata
 * per lunghezza lascerebbe le parole di pari lunghezza in ordine alfabetico
 * rovesciato. (L'altro errore possibile e' l'ordine delle chiamate: l'ultima
 * comanda, quindi la chiave principale va per ultima.)
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- la lista generica ---- */

typedef int (*ConfrontoCtx)(const void *a, const void *b, void *ctx);

typedef struct Nodo Nodo;
struct Nodo {
    void *dato;                  /* la lista non sa che cosa c'e' dietro */
    Nodo *next;
};

/* Insertion sort: ricollega i nodi, non alloca, e' stabile. */
static void lista_ordina(Nodo **testa, ConfrontoCtx cmp, void *ctx) {
    Nodo *ordinata = NULL;                       /* la lista nuova, in ordine */
    Nodo *p = *testa;
    while (p != NULL) {
        Nodo *prossimo = p->next;                /* stacca il primo della vecchia */
        Nodo **pp = &ordinata;
        /* avanti finche' il nodo in lista non e' maggiore: dopo i suoi uguali */
        while (*pp != NULL && cmp((*pp)->dato, p->dato, ctx) <= 0) pp = &(*pp)->next;
        p->next = *pp;                           /* e lo innesta al suo posto */
        *pp = p;
        p = prossimo;
    }
    *testa = ordinata;
}

/* ---- le parole ---- */

typedef struct {
    char *testo;
    size_t lunghezza;
    size_t arrivo;               /* il posto in cui e' stata letta */
    size_t rango;                /* il posto in lista prima dell'ultima passata */
} Parola;

/* il contesto di tutti e due i comparatori: quanti confronti */
static int per_lunghezza(const void *a, const void *b, void *ctx) {
    long *confronti = ctx;
    (*confronti)++;
    const Parola *x = a, *y = b;
    return (x->lunghezza > y->lunghezza) - (x->lunghezza < y->lunghezza);
}

/* alfabetico, senza distinguere maiuscole e minuscole */
static int per_alfabeto(const void *a, const void *b, void *ctx) {
    long *confronti = ctx;
    (*confronti)++;
    const unsigned char *x = (const unsigned char *)((const Parola *)a)->testo;
    const unsigned char *y = (const unsigned char *)((const Parola *)b)->testo;
    for (;; x++, y++) {
        int cx = tolower(*x), cy = tolower(*y);
        if (cx != cy) return (cx > cy) - (cx < cy);
        if (cx == '\0') return 0;
    }
}

/* La prossima parola di f in un blocco nuovo, che e' di chi chiama. NULL a
 * fine input o se la memoria e' finita (*errore dice quale dei due). */
static char *leggi_parola(FILE *f, bool *errore) {
    int c;
    do c = fgetc(f); while (c != EOF && isspace(c));     /* int: EOF non e' un char */
    if (c == EOF) return NULL;

    size_t capacita = 16, n = 0;
    char *testo = malloc(capacita);
    if (testo == NULL) { *errore = true; return NULL; }
    while (c != EOF && !isspace(c)) {
        if (n + 1 == capacita) {                 /* serve posto anche per lo zero */
            char *piu_grande = realloc(testo, capacita * 2);
            if (piu_grande == NULL) { free(testo); *errore = true; return NULL; }
            testo = piu_grande;
            capacita *= 2;
        }
        testo[n++] = (char)c;
        c = fgetc(f);
    }
    testo[n] = '\0';
    return testo;
}

/* Aggiunge una parola in fondo: *coda e' l'indirizzo dell'ultimo collegamento.
 * La lista diventa proprietaria di testo; se fallisce lo libera lei. */
static bool aggiungi(Nodo ***coda, char *testo) {
    Parola *parola = malloc(sizeof *parola);
    Nodo *nodo = malloc(sizeof *nodo);
    if (parola == NULL || nodo == NULL) {
        free(parola); free(nodo); free(testo);
        return false;
    }
    parola->testo = testo;
    parola->lunghezza = strlen(testo);
    parola->arrivo = 0;                          /* lo scrive main, a lista letta */
    parola->rango = 0;
    nodo->dato = parola;
    nodo->next = NULL;
    **coda = nodo;
    *coda = &nodo->next;
    return true;
}

static void libera(Nodo *testa) {
    while (testa != NULL) {
        Nodo *via = testa;
        testa = via->next;
        Parola *parola = via->dato;
        free(parola->testo);
        free(parola);
        free(via);
    }
}

static void stampa(const Nodo *testa) {
    for (const Nodo *p = testa; p != NULL; p = p->next)
        printf("%s%s", ((const Parola *)p->dato)->testo, p->next != NULL ? " " : "");
    printf("\n");
}

/* ---- le passate, controllate ---- */

/* scrive in ogni parola il posto che ha adesso; restituisce quante sono */
static size_t numera(Nodo *testa) {
    size_t n = 0;
    for (Nodo *p = testa; p != NULL; p = p->next) ((Parola *)p->dato)->rango = n++;
    return n;
}

/* Dopo una passata: ci sono ancora `attesi` nodi, in ordine secondo cmp, e
 * gli uguali sono nell'ordine di prima (rango crescente). */
static bool controlla(const Nodo *testa, size_t attesi, ConfrontoCtx cmp) {
    long a_vuoto = 0;                            /* questi confronti non si contano */
    size_t n = 0;
    for (const Nodo *p = testa; p != NULL; p = p->next) {
        n++;
        if (p->next == NULL) continue;
        const Parola *x = p->dato, *y = p->next->dato;
        int c = cmp(x, y, &a_vuoto);
        if (c > 0) {
            printf("ERRORE: non e' ordinata (%s prima di %s)\n", x->testo, y->testo);
            return false;
        }
        if (c == 0 && x->rango > y->rango) {
            printf("ERRORE: non e' stabile (%s e %s scambiati)\n", x->testo, y->testo);
            return false;
        }
    }
    if (n != attesi) {
        printf("ERRORE: i nodi erano %zu e sono %zu\n", attesi, n);
        return false;
    }
    return true;
}

/* Il risultato finale: per lunghezza; a parita' di lunghezza, alfabetico; fra
 * parole uguali in tutto, nell'ordine di arrivo. */
static bool controlla_finale(const Nodo *testa) {
    long a_vuoto = 0;
    for (const Nodo *p = testa; p != NULL && p->next != NULL; p = p->next) {
        const Parola *x = p->dato, *y = p->next->dato;
        int c = per_lunghezza(x, y, &a_vuoto);
        if (c == 0) c = per_alfabeto(x, y, &a_vuoto);
        if (c > 0 || (c == 0 && x->arrivo > y->arrivo)) {
            printf("ERRORE: %s prima di %s\n", x->testo, y->testo);
            return false;
        }
    }
    return true;
}

static bool passata(Nodo **testa, const char *che_cosa, ConfrontoCtx cmp) {
    size_t n = numera(*testa);
    long confronti = 0;
    lista_ordina(testa, cmp, &confronti);
    printf("\n%s (%ld confronti):\n", che_cosa, confronti);
    stampa(*testa);
    return controlla(*testa, n, cmp);
}

int main(void) {
    Nodo *lista = NULL;
    Nodo **coda = &lista;
    bool errore = false;
    char *testo;
    while ((testo = leggi_parola(stdin, &errore)) != NULL)
        if (!aggiungi(&coda, testo)) { errore = true; break; }
    if (errore) {
        fprintf(stderr, "memoria finita\n");
        libera(lista);
        return 1;
    }

    printf("in arrivo (%zu parole):\n", numera(lista));
    for (Nodo *p = lista; p != NULL; p = p->next) {
        Parola *parola = p->dato;
        parola->arrivo = parola->rango;          /* numera() l'ha appena scritto */
    }
    stampa(lista);

    /* prima la chiave secondaria, poi la principale: l'ultima passata comanda */
    bool ok = passata(&lista, "prima passata, in ordine alfabetico", per_alfabeto);
    ok = passata(&lista, "seconda passata, per lunghezza", per_lunghezza) && ok;
    ok = controlla_finale(lista) && ok;
    if (ok)
        printf("\nil risultato: per lunghezza, a parita' in ordine alfabetico, "
               "e gli uguali nell'ordine di arrivo\n");

    libera(lista);
    return ok ? 0 : 1;
}
