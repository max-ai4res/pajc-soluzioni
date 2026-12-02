/*
 * Esercizio 8.6 - I tre algoritmi su interi
 *
 * Selection, insertion e quicksort (perno di mezzo) scritti direttamente su
 * array di int: niente void *, niente dim, niente comparatore. Il conto dei
 * confronti e degli scambi sta in una struct Conti passata per indirizzo.
 *
 *     ./bin/e06 1000        la dimensione; se manca vale 1000
 *
 * Scelte: gli algoritmi sono, riga per riga, quelli del capitolo, e per
 * poterli contare tutti i confronti passano da minore() e tutti gli scambi da
 * scambia(): sono le due sole funzioni che toccano i Conti. Come nel
 * capitolo, lo scambio di una cella con se stessa non si conta. I dati a caso
 * escono dal generatore del capitolo (seme 2026), quindi i confronti sono
 * quelli delle sue tabelle. Ogni prova e' controllata due volte: il risultato
 * e' in ordine, e contiene gli stessi elementi dell'ingresso. Il secondo
 * controllo si fa confrontando il risultato, cella per cella, con una copia
 * dell'ingresso ordinata da qsort: due array ordinati hanno gli stessi
 * elementi solo se sono uguali. (La sola somma non basterebbe: un algoritmo
 * che copia un elemento sopra un altro puo' lasciarla invariata.)
 *
 * Errore tipico evitato: ordinare lo stesso array due volte. I dati di
 * partenza si generano una volta per forma in `origine`, che nessun algoritmo
 * tocca; ogni prova lavora su una copia fresca fatta con memcpy. Se i tre
 * algoritmi lavorassero in fila sullo stesso array, il secondo e il terzo
 * riceverebbero dati gia' ordinati e la riga "a caso" di insertion direbbe
 * 999 confronti invece di 250316.
 *
 * I numeri misurati (./bin/e06 1000 e ./bin/e06 10000):
 *
 *     n = 1000          selection          insertion          quicksort
 *                    confr.  scambi     confr.  scambi     confr.  scambi
 *     a caso         499500     993     250316  249325      11564    6483
 *     ordinati       499500       0        999       0       7987     976
 *     al contrario   499500     500     499500  499500       8306    4512
 *
 *     n = 10000         selection          insertion          quicksort
 *                    confr.  scambi     confr.  scambi     confr.  scambi
 *     a caso       49995000    9994   24763592 24753605    159912   71685
 *     ordinati     49995000       0       9999        0    113631    8190
 *     al contrario 49995000    5000   49995000 49995000    117226   60784
 *
 * Che cosa dicono: selection fa n(n-1)/2 confronti comunque siano i dati, e
 * pochissimi scambi (meno di n); insertion va da n-1 a n(n-1)/2 secondo il
 * disordine, e fa quasi uno scambio per confronto; quicksort resta attorno a
 * n log n nei tre casi, con uno scambio ogni due confronti sui dati a caso.
 * Sui dati ordinati quicksort scambia anche se non c'e' niente da spostare:
 * due scambi per partizione, il perno che va in fondo e che torna al suo
 * posto.
 */
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N_PREDEFINITO 1000u
#define N_MASSIMO     1000000u

/* ---- il conto ---- */

typedef struct {
    unsigned long long confronti;
    unsigned long long scambi;
} Conti;

/* l'unico confronto fra elementi: a viene prima di b? */
static bool minore(int a, int b, Conti *conti) {
    conti->confronti++;
    return a < b;
}

/* l'unico spostamento: una cella con se stessa non e' uno scambio */
static void scambia(int *a, int *b, Conti *conti) {
    if (a == b) return;
    int t = *a; *a = *b; *b = t;
    conti->scambi++;
}

/* ---- i tre algoritmi ---- */

/* selection: cerca il minimo di cio' che resta e lo porta davanti */
static void ordina_selezione(int *v, size_t n, Conti *conti) {
    for (size_t i = 0; i + 1 < n; i++) {
        size_t min = i;
        for (size_t j = i + 1; j < n; j++)
            if (minore(v[j], v[min], conti)) min = j;
        scambia(&v[i], &v[min], conti);
    }
}

/* insertion: ogni elemento scende finche' ha a sinistra uno strettamente maggiore */
static void ordina_inserimento(int *v, size_t n, Conti *conti) {
    for (size_t i = 1; i < n; i++)
        for (size_t j = i; j > 0; j--) {
            if (!minore(v[j], v[j - 1], conti)) break;
            scambia(&v[j - 1], &v[j], conti);
        }
}

/* divide v[0..n) attorno al perno; restituisce dove il perno e' finito */
static size_t partiziona(int *v, size_t n, size_t perno, Conti *conti) {
    int *ultimo = &v[n - 1];
    scambia(&v[perno], ultimo, conti);           /* il perno da parte, in fondo */
    size_t confine = 0;                          /* v[0..confine) sono i minori */
    for (size_t j = 0; j + 1 < n; j++)
        if (minore(v[j], *ultimo, conti)) {
            scambia(&v[confine], &v[j], conti);
            confine++;
        }
    scambia(&v[confine], ultimo, conti);         /* il perno al suo posto */
    return confine;
}

/* quicksort con il perno di mezzo */
static void ordina_quick(int *v, size_t n, Conti *conti) {
    if (n < 2) return;                           /* zero o uno: gia' in ordine */
    size_t p = partiziona(v, n, n / 2, conti);
    ordina_quick(v, p, conti);                   /* i minori */
    ordina_quick(v + p + 1, n - p - 1, conti);   /* gli altri */
}

/* ---- i dati di prova ---- */

static uint32_t seme = 2026;

/* il generatore del capitolo: gli stessi numeri delle sue tabelle */
static int prossimo(void) {
    seme = (seme * 1103515245u + 12345u) & 0x7fffffffu;
    return (int)(seme % 1000000u);
}

typedef enum { A_CASO, ORDINATI, AL_CONTRARIO, N_FORME } Forma;

static const char *const NOME_FORMA[N_FORME] = { "a caso", "ordinati", "al contrario" };

static void riempi(int *v, size_t n, Forma forma) {
    seme = 2026;
    for (size_t i = 0; i < n; i++)
        v[i] = forma == A_CASO ? prossimo() : forma == ORDINATI ? (int)i : (int)(n - i);
}

/* ---- le prove ---- */

typedef void (*Ordina)(int *v, size_t n, Conti *conti);

typedef struct {
    const char *nome;
    Ordina ordina;
} Algoritmo;

static const Algoritmo ALGORITMI[] = {
    { "selection", ordina_selezione },
    { "insertion", ordina_inserimento },
    { "quicksort", ordina_quick },
};
#define N_ALGORITMI (sizeof ALGORITMI / sizeof ALGORITMI[0])

static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static bool in_ordine(const int *v, size_t n) {
    for (size_t i = 1; i < n; i++)
        if (v[i - 1] > v[i]) return false;
    return true;
}

/* Una prova: `lavoro` riceve una copia fresca di `origine`, l'algoritmo la
 * ordina, e il risultato si confronta con `atteso` (origine ordinata da qsort). */
static bool prova(const Algoritmo *alg, const int *origine, const int *atteso,
                  int *lavoro, size_t n, Conti *conti) {
    memcpy(lavoro, origine, n * sizeof lavoro[0]);       /* mai l'array di prima */
    conti->confronti = 0;
    conti->scambi = 0;
    alg->ordina(lavoro, n, conti);
    if (!in_ordine(lavoro, n)) {
        printf("ERRORE: %s non ha ordinato\n", alg->nome);
        return false;
    }
    if (memcmp(lavoro, atteso, n * sizeof lavoro[0]) != 0) {
        printf("ERRORE: %s ha cambiato gli elementi\n", alg->nome);
        return false;
    }
    return true;
}

/* un intero fra 1 e N_MASSIMO scritto in base dieci, e niente altro */
static bool leggi_dimensione(const char *testo, size_t *n) {
    if (testo[0] < '0' || testo[0] > '9') return false;
    char *fine;
    errno = 0;
    unsigned long long valore = strtoull(testo, &fine, 10);
    if (errno != 0 || *fine != '\0' || valore < 1 || valore > N_MASSIMO) return false;
    *n = (size_t)valore;
    return true;
}

int main(int argc, char *argv[]) {
    size_t n = N_PREDEFINITO;
    if (argc > 2 || (argc == 2 && !leggi_dimensione(argv[1], &n))) {
        fprintf(stderr, "uso: %s [n]   con n fra 1 e %u\n", argv[0], N_MASSIMO);
        return 2;
    }

    int *origine = malloc(n * sizeof *origine);
    int *atteso = malloc(n * sizeof *atteso);
    int *lavoro = malloc(n * sizeof *lavoro);
    if (origine == NULL || atteso == NULL || lavoro == NULL) {
        fprintf(stderr, "memoria finita\n");
        free(origine); free(atteso); free(lavoro);
        return 1;
    }

    printf("n = %zu\n%-13s", n, "");
    for (size_t a = 0; a < N_ALGORITMI; a++) printf(" %25s", ALGORITMI[a].nome);
    printf("\n%-13s", "");
    for (size_t a = 0; a < N_ALGORITMI; a++) printf(" %13s %11s", "confronti", "scambi");
    printf("\n");

    bool tutto_bene = true;
    for (int f = A_CASO; f < N_FORME; f++) {
        riempi(origine, n, (Forma)f);
        memcpy(atteso, origine, n * sizeof atteso[0]);
        qsort(atteso, n, sizeof atteso[0], cmp_int);

        printf("%-13s", NOME_FORMA[f]);
        for (size_t a = 0; a < N_ALGORITMI; a++) {
            Conti conti;
            if (!prova(&ALGORITMI[a], origine, atteso, lavoro, n, &conti)) tutto_bene = false;
            printf(" %13llu %11llu", conti.confronti, conti.scambi);
        }
        printf("\n");
    }
    printf("%s\n", tutto_bene
           ? "ogni risultato e' ordinato e ha gli stessi elementi dell'ingresso"
           : "CI SONO ERRORI");

    free(origine);
    free(atteso);
    free(lavoro);
    return tutto_bene ? 0 : 1;
}
