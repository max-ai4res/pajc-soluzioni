/*
 * Esercizio 11.1 - Carta e matita, poi il compilatore
 *
 * Il programma esegue le otto situazioni dell'enunciato con le funzioni della
 * dispensa, ricopiate qui sotto con gli stessi nomi (stack_push e stack_pop,
 * coda_metti e coda_togli, lista_in_testa, lista_in_coda, lista_ordinato,
 * lista_rimuovi, cerca_binaria_int, ordina_inserimento, ordina_selezione), e
 * stampa le risposte.
 *
 * LE RISPOSTE (quelle da scrivere sulla carta PRIMA di eseguire):
 *
 *  1. I quattro pop restituiscono: 2 (true), 3 (true), 1 (true), e il quarto
 *     false: lo stack e' vuoto e il parametro d'uscita non viene toccato.
 *  2. testa = 0, n = 1. L'elemento rimasto e' D, nella cella 0: la testa ha
 *     fatto il giro (0, 1, 2, 0) e D era entrato nella cella lasciata da A.
 *  3. 0 -> 3 -> 2 -> NULL. lista_ordinato mette lo 0 davanti al primo valore
 *     non minore, che e' il 3 in testa: non riordina la lista, che ordinata
 *     non era.
 *  4. Invariata: 0 -> 3 -> 2 -> NULL. avanza riceve una COPIA del puntatore
 *     alla testa e cambia la copia.
 *  5. Quattro volte, una per nodo. Alla fine pp punta al campo next
 *     dell'ultimo nodo, cioe' al collegamento che vale NULL: e' li' che viene
 *     scritto l'indirizzo del nodo nuovo.
 *  6. [0, 7) m = 3 (7: troppo grande); [0, 3) m = 1 (3: troppo piccolo);
 *     [2, 3) m = 2 (5: troppo grande); [2, 2) e' vuoto. Tre confronti (tre
 *     elementi guardati), e 4 non c'e'.
 *  7. ordina_inserimento: 6 confronti e 6 scambi (l'array al contrario e' il
 *     suo caso peggiore: ogni elemento scende fino in fondo).
 *     ordina_selezione: 6 confronti e 2 scambi (1 con 4, poi 2 con 3; il terzo
 *     giro trova il minimo gia' al suo posto, e scambia non lo conta).
 *  8. In testo 6 byte: '7' '\n' '1' '2' '3' '\n'. In binario 8 byte: due
 *     int32_t da quattro byte, qualunque sia il valore.
 *
 * Scelte: per contare i passi della domanda 5 lista_in_coda ha una gemella
 * che conta e che consegna il valore finale di pp; per la 6 la ricerca binaria
 * ha una gemella che racconta gli intervalli (il ciclo e' lo stesso, riga per
 * riga). Per la 8 i due file sono provvisori (tmpfile): la lunghezza e' la
 * posizione del cursore dopo l'ultima scrittura, e alla chiusura spariscono.
 * Aperti da tmpfile sono binari: per questo l'a capo e' un byte solo anche
 * dove un file di testo lo scriverebbe come due (Windows).
 *
 * Errore tipico evitato: eseguire prima di rispondere. Il programma serve a
 * CONTROLLARE le risposte scritte a mano, non a trovarle: una risposta
 * sbagliata sulla carta indica una funzione di cui non si e' capito un
 * dettaglio, ed e' quella da rileggere. Per lo stesso motivo il programma
 * stampa solo i fatti, senza spiegazioni: quelle stanno qui sopra.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- lo stack su array (capitolo 3) ---- */
#define STACK_CAP 8

typedef struct {
    int dati[STACK_CAP];
    size_t n;                    /* quanti elementi: la cima sta in dati[n - 1] */
} Stack;

static bool stack_push(Stack *s, int x) {
    if (s->n == STACK_CAP) return false;         /* pieno */
    s->dati[s->n++] = x;
    return true;
}

static bool stack_pop(Stack *s, int *x) {
    if (s->n == 0) return false;                 /* vuoto */
    *x = s->dati[--s->n];
    return true;
}

/* ---- l'anello (capitolo 4), qui di capacita' 3 ---- */
#define CODA_CAP 3

typedef struct {
    char dati[CODA_CAP];
    size_t testa, n;             /* dove sta il primo, e quanti sono */
} Coda;

static bool coda_metti(Coda *c, char x) {
    if (c->n == CODA_CAP) return false;          /* piena davvero */
    c->dati[(c->testa + c->n) % CODA_CAP] = x;   /* la prima libera, girando */
    c->n++;
    return true;
}

static bool coda_togli(Coda *c, char *x) {
    if (c->n == 0) return false;                 /* vuota */
    *x = c->dati[c->testa];
    c->testa = (c->testa + 1) % CODA_CAP;        /* la testa avanza, girando */
    c->n--;
    return true;
}

/* ---- la lista (capitolo 5) ---- */
typedef struct Nodo Nodo;
struct Nodo {
    int valore;
    Nodo *next;
};

static Nodo *nodo_new(int valore, Nodo *next) {
    Nodo *n = malloc(sizeof *n);
    if (n == NULL) return NULL;
    n->valore = valore;
    n->next = next;
    return n;
}

static void lista_stampa(const Nodo *testa) {
    for (const Nodo *p = testa; p != NULL; p = p->next)
        printf("%d -> ", p->valore);
    printf("NULL\n");
}

static bool lista_in_testa(Nodo **testa, int valore) {
    Nodo *nuovo = nodo_new(valore, *testa);      /* punta al vecchio primo */
    if (nuovo == NULL) return false;
    *testa = nuovo;                              /* la variabile di chi chiama */
    return true;
}

static bool lista_in_coda(Nodo **testa, int valore) {
    Nodo **pp = testa;
    while (*pp != NULL) pp = &(*pp)->next;       /* fino a quello che vale NULL */
    *pp = nodo_new(valore, NULL);
    return *pp != NULL;
}

/* la stessa, che conta gli avanzamenti e consegna pp com'e' alla fine del ciclo */
static bool lista_in_coda_contata(Nodo **testa, int valore, size_t *passi, Nodo ***dove) {
    Nodo **pp = testa;
    *passi = 0;
    while (*pp != NULL) {
        pp = &(*pp)->next;
        (*passi)++;
    }
    *dove = pp;
    *pp = nodo_new(valore, NULL);
    return *pp != NULL;
}

static bool lista_ordinato(Nodo **testa, int valore) {
    Nodo **pp = testa;
    while (*pp != NULL && (*pp)->valore < valore) pp = &(*pp)->next;
    Nodo *nuovo = nodo_new(valore, *pp);         /* davanti al primo non minore */
    if (nuovo == NULL) return false;
    *pp = nuovo;
    return true;
}

static bool lista_rimuovi(Nodo **testa, int valore) {
    Nodo **pp = testa;
    while (*pp != NULL && (*pp)->valore != valore) pp = &(*pp)->next;
    if (*pp == NULL) return false;               /* non c'e' */
    Nodo *via = *pp;
    *pp = via->next;                             /* il collegamento lo salta */
    free(via);
    return true;
}

static void lista_libera(Nodo **testa) {
    Nodo *p = *testa;
    while (p != NULL) {
        Nodo *prossimo = p->next;                /* prima si salva il prossimo */
        free(p);
        p = prossimo;
    }
    *testa = NULL;
}

/* la funzione della domanda 4 */
static void avanza(Nodo *t) {
    t = t->next;                 /* cambia la copia: fuori non si vede */
    (void)t;
}

/* ---- la ricerca binaria (capitolo 7) ---- */
static bool cerca_binaria_int(const int *v, size_t n, int x, size_t *dove) {
    size_t lo = 0, hi = n;                   /* si cerca in [lo, hi) */
    while (lo < hi) {
        size_t m = lo + (hi - lo) / 2;       /* la cella di mezzo */
        if (v[m] == x) { *dove = m; return true; }
        if (v[m] < x) lo = m + 1;            /* x, se c'e', sta a destra di m */
        else hi = m;                         /* x, se c'e', sta a sinistra di m */
    }
    return false;                            /* l'intervallo e' vuoto */
}

/* la stessa, che racconta che cosa fa e conta gli elementi guardati */
static bool binaria_raccontata(const int *v, size_t n, int x, long *confronti) {
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t m = lo + (hi - lo) / 2;
        printf("     [%zu, %zu)  m = %zu  v[m] = %d\n", lo, hi, m, v[m]);
        (*confronti)++;
        if (v[m] == x) return true;
        if (v[m] < x) lo = m + 1;
        else hi = m;
    }
    printf("     [%zu, %zu)  vuoto\n", lo, hi);
    return false;
}

/* ---- gli ordinamenti (capitolo 8) ---- */
typedef int (*ConfrontoCtx)(const void *a, const void *b, void *ctx);

static int cmp_int_conta(const void *a, const void *b, void *ctx) {
    long *confronti = ctx;
    (*confronti)++;
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static long scambi = 0;          /* solo per le misure di questo file */

static void scambia(void *a, void *b, size_t dim) {
    unsigned char *x = a, *y = b;
    if (x == y) return;
    for (size_t i = 0; i < dim; i++) {
        unsigned char t = x[i]; x[i] = y[i]; y[i] = t;
    }
    scambi++;
}

static void ordina_selezione(void *base, size_t n, size_t dim, ConfrontoCtx cmp, void *ctx) {
    char *v = base;
    for (size_t i = 0; i + 1 < n; i++) {
        size_t min = i;
        for (size_t j = i + 1; j < n; j++)
            if (cmp(v + j * dim, v + min * dim, ctx) < 0) min = j;
        scambia(v + i * dim, v + min * dim, dim);
    }
}

static void ordina_inserimento(void *base, size_t n, size_t dim, ConfrontoCtx cmp, void *ctx) {
    char *v = base;
    for (size_t i = 1; i < n; i++)
        for (size_t j = i; j > 0; j--) {
            if (cmp(v + (j - 1) * dim, v + j * dim, ctx) <= 0) break;
            scambia(v + (j - 1) * dim, v + j * dim, dim);
        }
}

/* ---- le otto situazioni ---- */
static const char *esito(bool b) {
    return b ? "true" : "false";
}

static void domanda1(void) {
    printf("1. lo stack\n");
    Stack s = { .n = 0 };
    stack_push(&s, 1);
    stack_push(&s, 2);
    int x = -1;
    bool ok = stack_pop(&s, &x);
    printf("     pop: %d (%s)\n", x, esito(ok));
    stack_push(&s, 3);
    for (int i = 0; i < 3; i++) {
        ok = stack_pop(&s, &x);
        if (ok) printf("     pop: %d (%s)\n", x, esito(ok));
        else printf("     pop: (%s) il parametro d'uscita vale ancora %d\n", esito(ok), x);
    }
}

static void domanda2(void) {
    printf("2. l'anello di capacita' %d\n", CODA_CAP);
    Coda c = { .testa = 0, .n = 0 };
    char x;
    coda_metti(&c, 'A'); coda_metti(&c, 'B'); coda_metti(&c, 'C');
    coda_togli(&c, &x);
    coda_metti(&c, 'D');
    coda_togli(&c, &x);
    coda_togli(&c, &x);
    printf("     testa = %zu, n = %zu\n", c.testa, c.n);
    for (size_t i = 0; i < c.n; i++) {
        size_t k = (c.testa + i) % CODA_CAP;
        printf("     l'elemento rimasto e' %c, nella cella %zu\n", c.dati[k], k);
    }
}

/* le domande 3, 4 e 5 lavorano sulla stessa lista */
static void domande345(void) {
    printf("3. la lista\n");
    Nodo *l = NULL;
    lista_in_testa(&l, 1);
    lista_in_coda(&l, 2);
    lista_in_testa(&l, 3);
    lista_rimuovi(&l, 1);
    lista_ordinato(&l, 0);
    printf("     "); lista_stampa(l);

    printf("4. dopo avanza(l)\n");
    avanza(l);
    printf("     "); lista_stampa(l);

    printf("5. lista_in_coda su quattro nodi\n");
    lista_in_coda(&l, 9);                        /* il quarto nodo */
    Nodo *ultimo = l;
    while (ultimo->next != NULL) ultimo = ultimo->next;
    size_t passi;
    Nodo **pp;
    lista_in_coda_contata(&l, 10, &passi, &pp);
    printf("     pp = &(*pp)->next eseguito %zu volte\n", passi);
    printf("     pp punta al next dell'ultimo dei quattro nodi: %s\n",
           esito(pp == &ultimo->next));
    printf("     pp punta alla variabile testa: %s\n", esito(pp == &l));
    lista_libera(&l);
}

static void domanda6(void) {
    printf("6. cerca 4 in 1 3 5 7 9 11 13\n");
    int v[] = { 1, 3, 5, 7, 9, 11, 13 };
    size_t n = sizeof v / sizeof v[0], dove;
    long confronti = 0;
    binaria_raccontata(v, n, 4, &confronti);
    printf("     %ld confronti; cerca_binaria_int: %s\n", confronti,
           esito(cerca_binaria_int(v, n, 4, &dove)));
}

static void domanda7(void) {
    printf("7. ordinare 4 3 2 1\n");
    int a[] = { 4, 3, 2, 1 }, b[] = { 4, 3, 2, 1 };
    long confronti = 0;
    scambi = 0;
    ordina_inserimento(a, 4, sizeof a[0], cmp_int_conta, &confronti);
    printf("     ordina_inserimento: %ld confronti, %ld scambi  ->  %d %d %d %d\n",
           confronti, scambi, a[0], a[1], a[2], a[3]);
    confronti = 0;
    scambi = 0;
    ordina_selezione(b, 4, sizeof b[0], cmp_int_conta, &confronti);
    printf("     ordina_selezione:   %ld confronti, %ld scambi  ->  %d %d %d %d\n",
           confronti, scambi, b[0], b[1], b[2], b[3]);
}

static bool domanda8(void) {
    printf("8. 7 e 123 in un file\n");
    int numeri[] = { 7, 123 };

    FILE *f = tmpfile();
    if (f == NULL) { perror("tmpfile"); return false; }
    for (size_t i = 0; i < 2; i++) fprintf(f, "%d\n", numeri[i]);
    long testo = ftell(f);                       /* il cursore e' in fondo */
    fclose(f);

    f = tmpfile();
    if (f == NULL) { perror("tmpfile"); return false; }
    for (size_t i = 0; i < 2; i++) {
        int32_t x = numeri[i];
        fwrite(&x, sizeof x, 1, f);
    }
    long binario = ftell(f);
    fclose(f);

    printf("     con fprintf: %ld byte\n", testo);
    printf("     con fwrite di due int32_t: %ld byte\n", binario);
    return testo >= 0 && binario >= 0;
}

int main(void) {
    domanda1();
    domanda2();
    domande345();
    domanda6();
    domanda7();
    return domanda8() ? 0 : 1;
}
