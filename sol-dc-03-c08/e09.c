/*
 * Esercizio 8.9 - Il perno, misurato
 *
 * Un quicksort su int con due parametri: come si sceglie il perno (il primo,
 * quello di mezzo, la mediana fra primo, mezzo e ultimo, uno a caso) e una
 * soglia, sotto la quale un pezzo si ordina con insertion. Il programma
 * stampa due tabelle: i confronti delle quattro scelte sulle tre forme di
 * dati del capitolo, e poi, con la scelta migliore, che cosa cambia al
 * variare della soglia da 1 a 64.
 *
 *     ./bin/e09             centomila elementi (una ventina di secondi)
 *     ./bin/e09 10000       un'altra dimensione, per provare in fretta
 *
 * Scelte: la partizione e' quella del capitolo, quindi con diecimila
 * elementi le prime due righe sono le colonne "quick (primo)" e "quick
 * (mezzo)" delle sue tabelle. I confronti della mediana di tre (due o tre per
 * partizione) si contano come gli altri. Il perno a caso ha un generatore
 * suo, con il seme rimesso a 1 a ogni prova: i numeri sono riproducibili. "La
 * scelta migliore" la decide il programma: quella con il caso peggiore piu'
 * basso fra le tre forme. Le soglie provate sono quattordici, fitte fra 1 e
 * 16 dove succede qualcosa. Un pezzo va a insertion se ha MENO elementi
 * della soglia: 1 e 2 vogliono dire nessuna soglia, e infatti danno la
 * stessa riga. Ogni prova parte da una copia fresca dei dati ed e'
 * controllata: il risultato deve essere uguale, cella per cella, all'ingresso
 * ordinato da qsort (cioe' in ordine e con gli stessi elementi).
 *
 * Lo stack: con il primo come perno e centomila elementi ordinati ogni
 * partizione stacca un elemento solo, e un quicksort con due chiamate
 * ricorsive scenderebbe di centomila livelli. Qui la ricorsione si fa solo
 * sul pezzo piu' corto, che ha al piu' meta' degli elementi; il piu' lungo
 * lo ordina il giro successivo di un ciclo while. La profondita' non supera
 * log2(n), diciassette chiamate, qualunque sia il perno. I confronti restano
 * cinque miliardi: il rimedio salva lo stack, non il tempo.
 *
 * I numeri misurati (./bin/e09, n = 100000). I confronti secondo il perno:
 *
 *     perno                a caso      ordinati  al contrario
 *     il primo            1982332    4999950000    4999950000
 *     quello di mezzo     2047144       1468946       1510627
 *     mediana di tre      1862968       1600016       2965989
 *     uno a caso          1945791       2060928       2052949
 *
 * Su dati a caso le quattro scelte si equivalgono (la mediana di tre e' la
 * migliore, del 9%). Il primo come perno sui dati ordinati, in un verso o
 * nell'altro, fa n(n-1)/2 confronti: e' selection. Il perno a caso fa lo
 * stesso lavoro su tutte e tre le forme: non ha un caso sfortunato che si
 * possa preparare. Quello di mezzo e' il migliore sulle due forme ordinate, e
 * il programma sceglie lui. La mediana di tre delude sui dati al contrario:
 * con questa partizione, che mette il perno in fondo e scambia, i pezzi che
 * restano dopo il primo giro non sono piu' ordinati al contrario, e la
 * mediana di tre valori non e' piu' quella del pezzo.
 *
 * La soglia, con il perno di mezzo (partizioni e ms: totale delle tre forme):
 *
 *            a caso              ordinati         al contrario
 *  soglia  confronti   scambi  confronti scambi  confronti   scambi  partiz.   ms
 *       1    2047144  1095058    1468946  68928    1510627   773938   196408  18.4
 *       2    2047144  1095058    1468946  68928    1510627   773938   196408  18.5
 *       3    2047144  1094204    1468946  68928    1510627   773938   132177  17.7
 *       4    2047038  1087121    1468946  65534    1511840   764612   109151  17.8
 *       6    2048506  1087688    1439572  36160    1514738   768672    72321  16.8
 *       8    2053415  1098239    1434481  32766    1524954   786252    58276  17.3
 *      10    2061958  1114142    1434481  32766    1545064   820364    50164  16.8
 *      12    2072446  1132535    1382521  19776    1589844   878952    37613  17.2
 *      16    2101870  1177014    1367248  16382    1647481   950790    29154  17.2
 *      20    2135247  1224629    1367248  16382    1673917   986012    25887  17.7
 *      24    2173180  1274934    1319268  11584    1874398  1215774    19725  17.9
 *      32    2261870  1385026    1283631   8190    2093065  1449136    14343  18.5
 *      48    2454990  1610436    1268187   7488    2632043  2022518    10847  20.9
 *      64    2672200  1853231    1191822   4094    3203585  2607926     7181  22.7
 *
 * (I tempi sono di una macchina e di una compilazione senza ottimizzazione:
 * cambiano da una prova all'altra di qualche decimo, i conti no.)
 *
 * Che cosa dicono, tutte le colonne insieme. Sui dati a caso i confronti sono
 * fermi fino a soglia 4 e poi salgono; gli scambi scendono un poco fino a 4-6
 * (meno dell'1%) e poi salgono anche loro, perche' questo insertion sposta a
 * forza di scambi. Cio' che scende davvero sono le partizioni, cioe' le
 * chiamate: da 196 mila a 72 mila gia' con soglia 6. Sui dati ordinati la
 * soglia aiuta sempre (insertion su un pezzo ordinato non scambia niente),
 * su quelli al contrario danneggia da 8 in su. Il tempo, che mette insieme
 * confronti, scambi e chiamate, ha il minimo fra 6 e 10, circa il 9% sotto
 * la riga senza soglia, e oltre 32 e' peggiore di quella. La soglia giusta
 * per questo quicksort e' piccola, fra 6 e 10; con 16 si guadagna ancora
 * qualcosa, oltre si perde.
 *
 * Errore tipico evitato: misurare cio' che non si e' chiesto. Guardando la
 * sola colonna dei confronti a caso si concluderebbe che la soglia non serve
 * (da 6 in su crescono soltanto). Per questo la tabella conta anche gli
 * scambi e le partizioni e misura il tempo, e la conclusione qui sopra viene
 * da tutte le colonne: un confronto in piu' costa poco, una chiamata in meno
 * vale di piu'.
 */
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N_PREDEFINITO 100000u
#define N_MASSIMO     1000000u
#define RIPETIZIONI   5              /* per il tempo: si tiene la piu' veloce */

/* ---- il conto ---- */

typedef struct {
    unsigned long long confronti;
    unsigned long long scambi;
    unsigned long long partizioni;   /* quante volte si e' diviso un pezzo */
} Conti;

static bool minore(int a, int b, Conti *conti) {
    conti->confronti++;
    return a < b;
}

static void scambia(int *a, int *b, Conti *conti) {
    if (a == b) return;
    int t = *a; *a = *b; *b = t;
    conti->scambi++;
}

/* ---- la scelta del perno ---- */

typedef enum { PRIMO, MEZZO, MEDIANA, A_CASO, N_PERNI } Perno;

static const char *const NOME_PERNO[N_PERNI] = { "il primo", "quello di mezzo",
                                                 "mediana di tre", "uno a caso" };

/* un generatore tutto suo, per non disturbare quello dei dati */
static uint32_t seme_perno = 1;

static size_t indice_a_caso(size_t n) {
    seme_perno = (seme_perno * 1103515245u + 12345u) & 0x7fffffffu;
    return (seme_perno >> 8) % n;    /* le cifre alte: le basse si ripetono presto */
}

/* L'indice del perno di v[0..n), n >= 2. La mediana di tre costa due o tre
 * confronti, che sono confronti fra elementi come gli altri e si contano. */
static size_t scegli_perno(const int *v, size_t n, Perno perno, Conti *conti) {
    switch (perno) {
    case PRIMO:
        return 0;
    case MEZZO:
        return n / 2;
    case A_CASO:
        return indice_a_caso(n);
    case MEDIANA:
    default: {
        size_t a = 0, m = n / 2, z = n - 1, t;
        if (minore(v[m], v[a], conti)) { t = a; a = m; m = t; }      /* v[a] <= v[m] */
        if (minore(v[z], v[m], conti)) {                             /* z non e' il massimo */
            m = z;
            if (minore(v[m], v[a], conti)) m = a;
        }
        return m;
    }
    }
}

/* ---- quicksort ---- */

/* insertion, per i pezzi corti */
static void ordina_inserimento(int *v, size_t n, Conti *conti) {
    for (size_t i = 1; i < n; i++)
        for (size_t j = i; j > 0; j--) {
            if (!minore(v[j], v[j - 1], conti)) break;
            scambia(&v[j - 1], &v[j], conti);
        }
}

/* la partizione del capitolo: divide v[0..n) attorno al perno */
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
    conti->partizioni++;
    return confine;
}

/* Quicksort con il perno e la soglia come parametri: i pezzi con meno di
 * `soglia` elementi vanno a insertion (soglia 1 o 2: mai). La ricorsione
 * scende solo nel pezzo piu' corto, che e' al piu' meta' di n: la profondita'
 * non supera log2(n) anche quando la partizione e' la peggiore possibile. Il
 * pezzo piu' lungo lo ordina il giro successivo del ciclo. */
static void ordina_quick(int *v, size_t n, Perno perno, size_t soglia, Conti *conti) {
    while (n >= 2) {
        if (n < soglia) {
            ordina_inserimento(v, n, conti);
            return;
        }
        size_t p = partiziona(v, n, scegli_perno(v, n, perno, conti), conti);
        size_t sinistra = p, destra = n - p - 1;
        if (sinistra < destra) {
            ordina_quick(v, sinistra, perno, soglia, conti);     /* il corto: ricorsione */
            v += p + 1;                                          /* il lungo: si continua */
            n = destra;
        } else {
            ordina_quick(v + p + 1, destra, perno, soglia, conti);
            n = sinistra;
        }
    }
}

/* ---- i dati di prova ---- */

static uint32_t seme = 2026;

/* il generatore del capitolo */
static int prossimo(void) {
    seme = (seme * 1103515245u + 12345u) & 0x7fffffffu;
    return (int)(seme % 1000000u);
}

typedef enum { DATI_A_CASO, ORDINATI, AL_CONTRARIO, N_FORME } Forma;

static const char *const NOME_FORMA[N_FORME] = { "a caso", "ordinati", "al contrario" };

static void riempi(int *v, size_t n, Forma forma) {
    seme = 2026;
    for (size_t i = 0; i < n; i++)
        v[i] = forma == DATI_A_CASO ? prossimo() : forma == ORDINATI ? (int)i : (int)(n - i);
}

/* ---- le prove ---- */

static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

/* i dati di partenza delle tre forme, la loro versione ordinata da qsort e
 * l'array su cui si lavora: ogni prova parte da una copia fresca */
typedef struct {
    size_t n;
    int *origine[N_FORME];
    int *atteso[N_FORME];
    int *lavoro;
} Banco;

static void banco_libera(Banco *b) {
    for (int f = 0; f < N_FORME; f++) { free(b->origine[f]); free(b->atteso[f]); }
    free(b->lavoro);
}

static bool banco_prepara(Banco *b, size_t n) {
    b->n = n;
    b->lavoro = malloc(n * sizeof *b->lavoro);
    for (int f = 0; f < N_FORME; f++) {
        b->origine[f] = malloc(n * sizeof *b->origine[f]);
        b->atteso[f] = malloc(n * sizeof *b->atteso[f]);
    }
    bool ok = b->lavoro != NULL;
    for (int f = 0; f < N_FORME; f++) ok = ok && b->origine[f] != NULL && b->atteso[f] != NULL;
    if (!ok) { banco_libera(b); return false; }
    for (int f = 0; f < N_FORME; f++) {
        riempi(b->origine[f], n, (Forma)f);
        memcpy(b->atteso[f], b->origine[f], n * sizeof(int));
        qsort(b->atteso[f], n, sizeof(int), cmp_int);
    }
    return true;
}

/* Una prova. Il risultato deve essere in ordine e avere gli elementi
 * dell'ingresso: tutte e due le cose insieme vogliono dire essere uguale,
 * cella per cella, all'ingresso ordinato da qsort. */
static bool prova(Banco *b, Forma forma, Perno perno, size_t soglia, Conti *conti) {
    memcpy(b->lavoro, b->origine[forma], b->n * sizeof(int));
    *conti = (Conti){ 0, 0, 0 };
    seme_perno = 1;                              /* i perni a caso: sempre gli stessi */
    ordina_quick(b->lavoro, b->n, perno, soglia, conti);
    for (size_t i = 1; i < b->n; i++)
        if (b->lavoro[i - 1] > b->lavoro[i]) {
            printf("ERRORE: non e' ordinato (%s, %s, soglia %zu)\n", NOME_PERNO[perno],
                   NOME_FORMA[forma], soglia);
            return false;
        }
    if (memcmp(b->lavoro, b->atteso[forma], b->n * sizeof(int)) != 0) {
        printf("ERRORE: elementi cambiati (%s, %s, soglia %zu)\n", NOME_PERNO[perno],
               NOME_FORMA[forma], soglia);
        return false;
    }
    return true;
}

/* il tempo, in millisecondi, per ordinare le tre forme: la migliore di
 * RIPETIZIONI, perche' le altre misurano anche cio' che fa il resto del sistema */
static double tempo_ms(Banco *b, Perno perno, size_t soglia) {
    double migliore = 0;
    for (int r = 0; r < RIPETIZIONI; r++) {
        Conti conti = { 0, 0, 0 };
        double totale = 0;
        for (int f = 0; f < N_FORME; f++) {
            memcpy(b->lavoro, b->origine[f], b->n * sizeof(int));    /* fuori dal tempo */
            seme_perno = 1;
            clock_t inizio = clock();
            ordina_quick(b->lavoro, b->n, perno, soglia, &conti);
            totale += (double)(clock() - inizio) * 1000.0 / CLOCKS_PER_SEC;
        }
        if (r == 0 || totale < migliore) migliore = totale;
    }
    return migliore;
}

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
    Banco banco;
    if (!banco_prepara(&banco, n)) {
        fprintf(stderr, "memoria finita\n");
        return 1;
    }
    bool tutto_bene = true;

    /* --- prima tabella: le quattro scelte del perno, senza soglia --- */
    printf("n = %zu\n\nI confronti secondo il perno (nessuna soglia)\n%-16s", n, "perno");
    for (int f = 0; f < N_FORME; f++) printf(" %14s", NOME_FORMA[f]);
    printf("\n");
    Perno migliore = PRIMO;
    unsigned long long peggio_del_migliore = 0;
    for (int p = 0; p < N_PERNI; p++) {
        unsigned long long peggio = 0;           /* il caso peggiore di questa scelta */
        printf("%-16s", NOME_PERNO[p]);
        for (int f = 0; f < N_FORME; f++) {
            Conti conti;
            if (!prova(&banco, (Forma)f, (Perno)p, 1, &conti)) tutto_bene = false;
            printf(" %14llu", conti.confronti);
            if (conti.confronti > peggio) peggio = conti.confronti;
        }
        printf("\n");
        fflush(stdout);
        if (p == 0 || peggio < peggio_del_migliore) {
            migliore = (Perno)p;
            peggio_del_migliore = peggio;
        }
    }
    printf("la scelta migliore (il caso peggiore piu' basso): %s\n", NOME_PERNO[migliore]);

    /* --- seconda tabella: la soglia, con la scelta migliore --- */
    static const size_t SOGLIE[] = { 1, 2, 3, 4, 6, 8, 10, 12, 16, 20, 24, 32, 48, 64 };
    printf("\nLa soglia, con il perno \"%s\"\n%6s", NOME_PERNO[migliore], "");
    for (int f = 0; f < N_FORME; f++) printf(" %21s", NOME_FORMA[f]);
    printf("\n%6s", "soglia");
    for (int f = 0; f < N_FORME; f++) printf(" %10s %10s", "confronti", "scambi");
    printf(" %10s %8s\n", "partizioni", "ms");
    for (size_t s = 0; s < sizeof SOGLIE / sizeof SOGLIE[0]; s++) {
        unsigned long long partizioni = 0;
        printf("%6zu", SOGLIE[s]);
        for (int f = 0; f < N_FORME; f++) {
            Conti conti;
            if (!prova(&banco, (Forma)f, migliore, SOGLIE[s], &conti)) tutto_bene = false;
            printf(" %10llu %10llu", conti.confronti, conti.scambi);
            partizioni += conti.partizioni;
        }
        printf(" %10llu %8.2f\n", partizioni, tempo_ms(&banco, migliore, SOGLIE[s]));
    }
    printf("(partizioni e ms: il totale sulle tre forme; ms e' la migliore di %d prove)\n",
           RIPETIZIONI);
    printf("%s\n", tutto_bene
           ? "ogni risultato e' ordinato e ha gli stessi elementi dell'ingresso"
           : "CI SONO ERRORI");

    banco_libera(&banco);
    return tutto_bene ? 0 : 1;
}
