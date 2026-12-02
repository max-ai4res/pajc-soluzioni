/*
 * Esercizio 7.7 - La rubrica ordinata
 *
 * Una rubrica e' un array di Contatto (nome e numero) letto da un file di
 * testo, una riga per contatto con nome e numero separati da spazi, e ordinato
 * per nome con qsort. Il programma legge poi le richieste dallo standard
 * input, una per riga:
 *
 *     Max      un nome esatto: cercato con bsearch, la chiave e' la stringa
 *     Lo*      un prefisso: tutti i contatti il cui nome comincia cosi'
 *     *        il prefisso vuoto: tutta la rubrica, in ordine
 *
 *     printf 'Max\nLo*\n' | ./bin/e07 e07_rubrica.txt
 *
 * Scelte: i nomi si confrontano senza distinguere maiuscole e minuscole
 * ("max" trova "Max"), con una funzione scritta a mano perche' il C standard
 * non ne ha una. Un nome e' una parola sola, senza spazi, di al piu' 31
 * caratteri; le righe del file che non hanno nome e numero si saltano con un
 * avviso. Per il prefisso primo_non_minore da' il primo contatto che non sta
 * prima del prefisso: se ci sono nomi che cominciano cosi' sono tutti di
 * seguito a partire da li', e si prosegue finche' il prefisso corrisponde. Va
 * controllato che l'indice non sia n prima di usarlo: e' la condizione del
 * ciclo. Con due contatti dello stesso nome bsearch ne restituisce uno, non
 * si sa quale: per vederli tutti si chiede il nome come prefisso.
 *
 * Errore tipico evitato: due comparatori, due ordini. Qui i comparatori sono
 * tre (elemento con elemento per qsort, stringa con elemento per bsearch, lo
 * stesso con il contesto per primo_non_minore), ma tutti e tre chiamano la
 * stessa confronta_nomi, e cosi' fa anche comincia_con: l'ordine e' definito
 * in un punto solo. Se qsort usasse strcmp e la ricerca confronta_nomi,
 * l'array non sarebbe ordinato secondo il comparatore della ricerca e alcuni
 * nomi non si troverebbero pur essendoci.
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NOME   32
#define MAX_NUMERO 20

typedef struct {
    char nome[MAX_NOME];
    char numero[MAX_NUMERO];
} Contatto;

typedef struct {
    Contatto *v;
    size_t n, cap;
} Rubrica;

typedef int (*ConfrontoCtx)(const void *a, const void *b, void *ctx);

/* ---- l'ordine dei nomi: definito qui, e solo qui ---- */

static int minuscola(char c) {
    return tolower((unsigned char)c);
}

/* come strcmp, ma senza distinguere maiuscole e minuscole */
static int confronta_nomi(const char *a, const char *b) {
    for (;; a++, b++) {
        int x = minuscola(*a), y = minuscola(*b);
        if (x != y) return (x > y) - (x < y);
        if (x == '\0') return 0;             /* finite insieme */
    }
}

/* nome comincia con prefisso, secondo lo stesso criterio */
static bool comincia_con(const char *nome, const char *prefisso) {
    for (; *prefisso != '\0'; nome++, prefisso++)
        if (minuscola(*nome) != minuscola(*prefisso)) return false;
    return true;
}

/* per qsort: due elementi */
static int cmp_contatti(const void *a, const void *b) {
    const Contatto *x = a, *y = b;
    return confronta_nomi(x->nome, y->nome);
}

/* per bsearch: la chiave e' una stringa, l'elemento un Contatto */
static int cmp_nome_contatto(const void *chiave, const void *elemento) {
    const char *nome = chiave;
    const Contatto *c = elemento;
    return confronta_nomi(nome, c->nome);
}

/* per primo_non_minore: lo stesso, con il contesto che qui non serve */
static int cmp_nome_contatto_ctx(const void *chiave, const void *elemento, void *ctx) {
    (void)ctx;
    return cmp_nome_contatto(chiave, elemento);
}

/* l'indice del primo elemento non minore della chiave; n se sono tutti minori */
static size_t primo_non_minore(const void *chiave, const void *base, size_t n,
                               size_t dim, ConfrontoCtx cmp, void *ctx) {
    const char *v = base;
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t m = lo + (hi - lo) / 2;
        if (cmp(chiave, v + m * dim, ctx) > 0) lo = m + 1;   /* v[m] e' minore */
        else hi = m;                                         /* puo' essere lui */
    }
    return lo;
}

/* ---- la rubrica ---- */

static bool rubrica_aggiungi(Rubrica *r, const Contatto *c) {
    if (r->n == r->cap) {
        size_t cap = r->cap == 0 ? 8 : r->cap * 2;
        Contatto *v = realloc(r->v, cap * sizeof *v);
        if (v == NULL) return false;
        r->v = v;
        r->cap = cap;
    }
    r->v[r->n++] = *c;
    return true;
}

/* Legge i contatti da f, una riga ciascuno. false se manca la memoria. */
static bool rubrica_leggi(Rubrica *r, FILE *f) {
    char riga[128];
    size_t numero_riga = 0;
    while (fgets(riga, sizeof riga, f) != NULL) {
        numero_riga++;
        Contatto c;
        int letti = sscanf(riga, "%31s %19s", c.nome, c.numero);
        if (letti == EOF) continue;                          /* riga vuota */
        if (letti != 2) {
            fprintf(stderr, "riga %zu saltata: servono nome e numero\n", numero_riga);
            continue;
        }
        if (!rubrica_aggiungi(r, &c)) return false;
    }
    return true;
}

static void stampa_contatto(const Contatto *c) {
    printf("  %-20s %s\n", c->nome, c->numero);
}

static void cerca_nome(const Rubrica *r, const char *nome) {
    const Contatto *c = bsearch(nome, r->v, r->n, sizeof r->v[0], cmp_nome_contatto);
    if (c == NULL) {
        printf("%s: non c'e'\n", nome);
        return;
    }
    printf("%s:\n", nome);
    stampa_contatto(c);
}

static void cerca_prefisso(const Rubrica *r, const char *prefisso) {
    size_t primo = primo_non_minore(prefisso, r->v, r->n, sizeof r->v[0],
                                    cmp_nome_contatto_ctx, NULL);
    size_t i = primo;                        /* puo' essere n: lo dice il ciclo */
    printf("%s*:\n", prefisso);
    while (i < r->n && comincia_con(r->v[i].nome, prefisso)) {
        stampa_contatto(&r->v[i]);
        i++;
    }
    if (i == primo) printf("  nessun contatto\n");
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "uso: %s rubrica.txt   (le richieste dallo standard input)\n",
                argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[1], "r");
    if (f == NULL) {
        perror(argv[1]);
        return 2;
    }
    Rubrica r = { .v = NULL, .n = 0, .cap = 0 };
    bool letta = rubrica_leggi(&r, f);
    fclose(f);
    if (!letta) {
        fprintf(stderr, "memoria esaurita\n");
        free(r.v);
        return 2;
    }

    if (r.n > 0) qsort(r.v, r.n, sizeof r.v[0], cmp_contatti);
    printf("%zu contatti in rubrica\n", r.n);

    char riga[128], richiesta[64];
    while (fgets(riga, sizeof riga, stdin) != NULL) {
        if (sscanf(riga, "%63s", richiesta) != 1) continue;  /* riga vuota */
        size_t lunga = strlen(richiesta);
        if (richiesta[lunga - 1] == '*') {
            richiesta[lunga - 1] = '\0';                     /* via l'asterisco */
            cerca_prefisso(&r, richiesta);
        } else {
            cerca_nome(&r, richiesta);
        }
    }
    free(r.v);
    return 0;
}
