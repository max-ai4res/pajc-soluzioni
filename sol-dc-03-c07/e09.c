/*
 * Esercizio 7.9 - Il correttore
 *
 * Il programma riceve due file: un dizionario, con una parola per riga in
 * ordine qualunque, e un testo.
 *
 *     ./bin/e09 e09_dizionario.txt e09_testo.txt
 *
 * Carica il dizionario in memoria, lo ordina una volta con qsort, e cerca ogni
 * parola del testo con la ricerca binaria. Stampa le parole che nel dizionario
 * non ci sono, ciascuna una volta sola e in ordine alfabetico, con il numero
 * di volte in cui compare; alla fine dice quante parole ha controllato e
 * quanti confronti ha fatto in media per cercarne una nel dizionario.
 *
 * Scelte: una parola e' cio' che fscanf legge con %63s (una sequenza senza
 * spazi, spezzata se supera i 63 caratteri), poi normalizzata: via i caratteri
 * che non sono lettere all'inizio e alla fine, e tutto in minuscolo. Lo stesso
 * trattamento tocca alle parole del dizionario PRIMA di ordinarle, cosi'
 * dizionario e testo parlano la stessa lingua. Cio' che dopo la normalizzazione
 * e' vuoto (un trattino da solo, un numero) non e' una parola e non si conta.
 * Dizionario ed elenco delle sbagliate sono lo stesso tipo, un array di Voce
 * (parola e conteggio) che cresce per raddoppio; nel dizionario il conteggio
 * non serve. I confronti li conta il comparatore, nel contatore che riceve
 * dal contesto: nella media entrano solo quelli della ricerca nel dizionario.
 * Il comparatore di qsort e quello delle ricerche usano entrambi strcmp: lo
 * stesso ordine. I testi sono senza lettere accentate (isalpha, fuori
 * dall'ASCII, non le riconosce).
 *
 * Errore tipico evitato: ordinare a ogni parola. Le parole sbagliate stanno
 * in un array sempre ordinato: primo_non_minore dice in pochi confronti dove
 * sta, o dove andrebbe, la parola; se c'e' gia' si incrementa il conteggio,
 * altrimenti memmove sposta di un posto quelle che seguono e la parola entra
 * li'. Nessun qsort dopo il primo: l'array e' gia' ordinato tranne l'ultimo
 * arrivato, e riordinarlo tutto a ogni parola sbagliata sarebbe lavoro buttato.
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PAROLA 64

typedef struct {
    char parola[MAX_PAROLA];
    size_t volte;                /* quante volte nel testo (per le sbagliate) */
} Voce;

typedef struct {
    Voce *v;
    size_t n, cap;
} Elenco;

typedef int (*ConfrontoCtx)(const void *a, const void *b, void *ctx);

/* ---- confronti e ricerche ---- */

/* per qsort: due voci */
static int cmp_voci(const void *a, const void *b) {
    const Voce *x = a, *y = b;
    return strcmp(x->parola, y->parola);
}

/* per le ricerche: la chiave e' una stringa, l'elemento una Voce; conta nel
 * contatore del contesto, se c'e' */
static int cmp_parola_voce(const void *chiave, const void *elemento, void *ctx) {
    long *confronti = ctx;
    if (confronti != NULL) (*confronti)++;
    const char *parola = chiave;
    const Voce *voce = elemento;
    return strcmp(parola, voce->parola);
}

/* la ricerca binaria per qualunque tipo: come bsearch, piu' il contesto */
static void *cerca_binaria(const void *chiave, const void *base, size_t n, size_t dim,
                           ConfrontoCtx cmp, void *ctx) {
    const char *v = base;
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t m = lo + (hi - lo) / 2;
        int c = cmp(chiave, v + m * dim, ctx);       /* un confronto, a tre vie */
        if (c == 0) return (void *)(v + m * dim);
        if (c > 0) lo = m + 1;
        else hi = m;
    }
    return NULL;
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

/* ---- le parole ---- */

/* Normalizza sul posto: toglie cio' che non e' una lettera all'inizio e alla
 * fine, porta in minuscolo. false se non resta niente. */
static bool normalizza(char *s) {
    size_t inizio = 0, fine = strlen(s);     /* la parola e' in [inizio, fine) */
    while (inizio < fine && !isalpha((unsigned char)s[inizio])) inizio++;
    while (fine > inizio && !isalpha((unsigned char)s[fine - 1])) fine--;
    size_t lunga = fine - inizio;
    memmove(s, s + inizio, lunga);
    s[lunga] = '\0';
    for (size_t i = 0; i < lunga; i++) s[i] = (char)tolower((unsigned char)s[i]);
    return lunga > 0;
}

/* ---- l'elenco ---- */

/* fa in modo che ci sia posto per un elemento in piu' */
static bool elenco_fai_posto(Elenco *e) {
    if (e->n < e->cap) return true;
    size_t cap = e->cap == 0 ? 16 : e->cap * 2;
    Voce *v = realloc(e->v, cap * sizeof *v);
    if (v == NULL) return false;
    e->v = v;
    e->cap = cap;
    return true;
}

/* in fondo, senza badare all'ordine: per caricare il dizionario */
static bool elenco_accoda(Elenco *e, const char *parola) {
    if (!elenco_fai_posto(e)) return false;
    strcpy(e->v[e->n].parola, parola);
    e->v[e->n].volte = 0;
    e->n++;
    return true;
}

/* In un elenco tenuto ordinato: se la parola c'e' ne conta una in piu',
 * altrimenti la mette al suo posto con una volta. false se manca la memoria. */
static bool elenco_conta(Elenco *e, const char *parola) {
    size_t dove = primo_non_minore(parola, e->v, e->n, sizeof e->v[0],
                                   cmp_parola_voce, NULL);
    if (dove < e->n && strcmp(e->v[dove].parola, parola) == 0) {
        e->v[dove].volte++;
        return true;
    }
    if (!elenco_fai_posto(e)) return false;
    memmove(e->v + dove + 1, e->v + dove, (e->n - dove) * sizeof e->v[0]);  /* fa posto */
    strcpy(e->v[dove].parola, parola);
    e->v[dove].volte = 1;
    e->n++;
    return true;
}

/* ---- il programma ---- */

/* carica le parole del dizionario, gia' normalizzate; false se manca la memoria */
static bool carica_dizionario(Elenco *dizionario, FILE *f) {
    char parola[MAX_PAROLA];
    while (fscanf(f, "%63s", parola) == 1) {
        if (!normalizza(parola)) continue;
        if (!elenco_accoda(dizionario, parola)) return false;
    }
    return true;
}

/* Cerca nel dizionario ogni parola del testo e raccoglie in sbagliate quelle
 * che mancano. In *controllate le parole cercate, in *confronti i confronti
 * fatti nel dizionario. false se manca la memoria. */
static bool controlla_testo(const Elenco *dizionario, FILE *f, Elenco *sbagliate,
                            size_t *controllate, long *confronti) {
    char parola[MAX_PAROLA];
    while (fscanf(f, "%63s", parola) == 1) {
        if (!normalizza(parola)) continue;
        (*controllate)++;
        if (cerca_binaria(parola, dizionario->v, dizionario->n, sizeof dizionario->v[0],
                          cmp_parola_voce, confronti) != NULL)
            continue;                                        /* c'e': a posto */
        if (!elenco_conta(sbagliate, parola)) return false;
    }
    return true;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "uso: %s dizionario.txt testo.txt\n", argv[0]);
        return 2;
    }
    FILE *f_dizionario = fopen(argv[1], "r");
    if (f_dizionario == NULL) {
        perror(argv[1]);
        return 2;
    }
    FILE *f_testo = fopen(argv[2], "r");
    if (f_testo == NULL) {
        perror(argv[2]);
        fclose(f_dizionario);
        return 2;
    }

    Elenco dizionario = { .v = NULL, .n = 0, .cap = 0 };
    Elenco sbagliate = { .v = NULL, .n = 0, .cap = 0 };
    size_t controllate = 0;
    long confronti = 0;

    bool ok = carica_dizionario(&dizionario, f_dizionario);
    if (ok) {
        /* una volta sola, e con lo stesso ordine (strcmp) che usera' la ricerca */
        if (dizionario.n > 0)
            qsort(dizionario.v, dizionario.n, sizeof dizionario.v[0], cmp_voci);
        ok = controlla_testo(&dizionario, f_testo, &sbagliate, &controllate, &confronti);
    }
    fclose(f_dizionario);
    fclose(f_testo);
    if (!ok) {
        fprintf(stderr, "memoria esaurita\n");
        free(dizionario.v);
        free(sbagliate.v);
        return 2;
    }

    printf("parole che non sono nel dizionario (%zu voci):\n", dizionario.n);
    for (size_t i = 0; i < sbagliate.n; i++)
        printf("  %-20s %zu\n", sbagliate.v[i].parola, sbagliate.v[i].volte);
    if (sbagliate.n == 0) printf("  nessuna\n");

    printf("%zu parole controllate, %zu diverse non trovate\n", controllate, sbagliate.n);
    if (controllate > 0)                     /* niente parole, niente media */
        printf("%ld confronti nel dizionario: in media %.2f per parola\n",
               confronti, (double)confronti / (double)controllate);
    free(dizionario.v);
    free(sbagliate.v);
    return 0;
}
