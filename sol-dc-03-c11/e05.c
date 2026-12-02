/*
 * Esercizio 11.5 - La gara degli ordinamenti
 *
 * Tre comandi:
 *
 *     ./bin/e05 genera n forma file   scrive n interi in un file binario;
 *                                     forma: caso, ordinati, contrario
 *     ./bin/e05 gara file...          ordina ogni file con selection,
 *                                     insertion, quicksort e qsort contando i
 *                                     confronti, e scrive la tabella gara.txt
 *     ./bin/e05 leggi                 rilegge gara.txt e dice, per ogni file,
 *                                     quale algoritmo ha vinto
 *
 *     ./bin/e05 genera 1000 caso caso.dat
 *     ./bin/e05 genera 1000 ordinati ordinati.dat
 *     ./bin/e05 genera 1000 contrario contrario.dat
 *     ./bin/e05 gara caso.dat ordinati.dat contrario.dat
 *     ./bin/e05 leggi
 *
 * I DUE FORMATI, e perche' sono due.
 *
 * I dati sono BINARI: tanti numeri tutti uguali di forma, che legge solo un
 * programma. Otto byte d'intestazione e poi quattro byte per numero, sempre:
 *
 *     0   4  la firma: 'G' 'A' 'R' 'A'
 *     4   4  quanti numeri seguono (n)
 *     8  4n  i numeri, int32_t
 *
 *   Tutti gli interi sono scritti un byte alla volta, dal piu' significativo
 *   (big-endian): il file e' lo stesso su ogni macchina. I negativi sono in
 *   complemento a due (la conversione int32_t <-> uint32_t).
 *
 * I risultati sono TESTO: poche righe, che una persona vuole leggere e
 * incollare in un foglio di calcolo, e che `leggi` deve poter smontare:
 *
 *     file;n;selection;insertion;quicksort;qsort     la riga d'intestazione
 *     caso.dat;1000;499500;250316;11564;9759         una riga per file
 *
 *   Il separatore e' ';'. Ogni riga ha esattamente sei campi; nessuno e'
 *   vuoto. I cinque campi numerici sono interi decimali senza segno. Il nome
 *   del file e' il primo campo e puo' contenere spazi, ma non ';' ne' a capo:
 *   `gara` rifiuta i file che ne hanno, invece di scrivere una riga che
 *   `leggi` smonterebbe male.
 *
 * Idea: i tre algoritmi sono quelli generici della dispensa (base, n, dim,
 * comparatore con contesto); il comparatore riceve nel contesto l'indirizzo
 * del contatore e lo incrementa a ogni chiamata. qsort non ha il contesto:
 * per contare i suoi confronti serve una variabile globale, ed e' l'unica.
 * Ogni algoritmo ordina una COPIA degli stessi dati, e dopo ogni ordinamento
 * si controlla che il risultato sia davvero in ordine.
 *
 * Scelte:
 *   - "a caso" usa il generatore della dispensa con un seme fisso: lo stesso
 *     comando produce sempre lo stesso file, e i numeri della gara si possono
 *     confrontare fra una macchina e l'altra (quelli di qsort no: dipendono
 *     dalla libreria);
 *   - chi legge non si fida: un file senza la firma non e' dei nostri; la
 *     quantita' dichiarata deve essere quella che c'e' davvero (un file
 *     troncato o con byte in piu' viene rifiutato), e prima di allocare la si
 *     confronta con un massimo, perche' quattro byte rovinati non facciano
 *     chiedere quattro gigabyte;
 *   - un file che non si carica viene segnalato e saltato: la gara continua
 *     con gli altri, e il codice d'uscita lo dice;
 *   - i confronti si contano in long long: selection su un milione di numeri
 *     ne fa cinquecento miliardi, che in 32 bit non stanno. (E ci mette
 *     minuti: i due algoritmi quadratici vanno provati con n fino a qualche
 *     decina di migliaia.) Il quicksort della dispensa prende il perno in
 *     mezzo: sui dati ordinati e al contrario non degenera;
 *   - gara.txt e ogni file di dati si scrivono con la ricetta del file
 *     provvisorio (.tmp, fclose controllata, rename);
 *   - `leggi` controlla la riga d'intestazione e scarta, contandole, le righe
 *     che non hanno la forma dichiarata. Vince chi ha fatto meno confronti; a
 *     pari merito li nomina tutti.
 *
 * Errore tipico evitato: la tabella che si legge ma non si rilegge. Allineata
 * con gli spazi ("%-20s %10ld ...") sarebbe piu' bella, ma un nome di file
 * con uno spazio la sposterebbe di una colonna e %s si fermerebbe a meta' del
 * nome. Qui il formato ha un separatore dichiarato, una riga d'intestazione e
 * un numero fisso di campi; in lettura il nome e' %[^;], non %s, e la riga
 * deve finire dopo il sesto campo (il %c in fondo alla sscanf non deve
 * convertire niente).
 *
 * Codice d'uscita: 0; 1 se un file non si legge o non si scrive, o un
 * ordinamento sbaglia; 2 per l'uso sbagliato.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_GARA    "gara.txt"
#define INTESTAZIONE "file;n;selection;insertion;quicksort;qsort"
#define N_MAX        1000000u    /* il massimo che genera scrive e gara accetta */
#define NOME_MAX     256         /* un nome di file in gara.txt, con il terminatore */
#define RIGA_MAX     512

static const unsigned char FIRMA[4] = { 'G', 'A', 'R', 'A' };

/* ---- gli algoritmi della dispensa ---- */
typedef int (*ConfrontoCtx)(const void *a, const void *b, void *ctx);

/* il comparatore che conta: ctx e' l'indirizzo del contatore */
static int cmp_int_conta(const void *a, const void *b, void *ctx) {
    long long *confronti = ctx;
    (*confronti)++;
    int32_t x = *(const int32_t *)a, y = *(const int32_t *)b;
    return (x > y) - (x < y);                    /* mai x - y: puo' traboccare */
}

static void scambia(void *a, void *b, size_t dim) {
    unsigned char *x = a, *y = b;
    if (x == y) return;
    for (size_t i = 0; i < dim; i++) {
        unsigned char t = x[i]; x[i] = y[i]; y[i] = t;
    }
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

/* divide v[0..n) attorno al perno; restituisce dove il perno e' finito */
static size_t partiziona(char *v, size_t n, size_t dim, size_t perno,
                         ConfrontoCtx cmp, void *ctx) {
    char *ultimo = v + (n - 1) * dim;
    scambia(v + perno * dim, ultimo, dim);       /* il perno si mette da parte, in fondo */
    size_t confine = 0;                          /* v[0..confine) sono i minori */
    for (size_t j = 0; j + 1 < n; j++)
        if (cmp(v + j * dim, ultimo, ctx) < 0) {
            scambia(v + confine * dim, v + j * dim, dim);
            confine++;
        }
    scambia(v + confine * dim, ultimo, dim);     /* il perno al suo posto definitivo */
    return confine;
}

static void ordina_quick(void *base, size_t n, size_t dim, ConfrontoCtx cmp, void *ctx) {
    if (n < 2) return;                           /* zero o un elemento: gia' in ordine */
    char *v = base;
    size_t p = partiziona(v, n, dim, n / 2, cmp, ctx);       /* il perno: quello di mezzo */
    ordina_quick(v, p, dim, cmp, ctx);                       /* i minori */
    ordina_quick(v + (p + 1) * dim, n - p - 1, dim, cmp, ctx);   /* gli altri */
}

/* qsort non ha il contesto: per contare serve una globale */
static long long confronti_qsort = 0;

static int cmp_int_globale(const void *a, const void *b) {
    confronti_qsort++;
    int32_t x = *(const int32_t *)a, y = *(const int32_t *)b;
    return (x > y) - (x < y);
}

/* qsort con la firma degli altri tre, per stare nella stessa tabella */
static void ordina_libreria(void *base, size_t n, size_t dim, ConfrontoCtx cmp, void *ctx) {
    (void)cmp;
    confronti_qsort = 0;
    qsort(base, n, dim, cmp_int_globale);
    *(long long *)ctx = confronti_qsort;
}

typedef void (*Ordina)(void *, size_t, size_t, ConfrontoCtx, void *);

#define ALGORITMI 4
static const Ordina ORDINA[ALGORITMI] = { ordina_selezione, ordina_inserimento, ordina_quick,
                                          ordina_libreria };
static const char *const NOMI[ALGORITMI] = { "selection", "insertion", "quicksort", "qsort" };

/* ---- il file binario dei dati ---- */
static bool scrivi_u32(FILE *f, uint32_t x) {
    unsigned char b[4] = { (unsigned char)(x >> 24), (unsigned char)(x >> 16),
                           (unsigned char)(x >> 8), (unsigned char)x };
    return fwrite(b, 1, 4, f) == 4;
}

static bool leggi_u32(FILE *f, uint32_t *x) {
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4) return false;
    *x = (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
    return true;
}

static bool scrivi_dati(FILE *f, const int32_t *v, uint32_t n) {
    if (fwrite(FIRMA, 1, 4, f) != 4 || !scrivi_u32(f, n)) return false;
    for (uint32_t i = 0; i < n; i++)
        if (!scrivi_u32(f, (uint32_t)v[i])) return false;
    return true;
}

/* Apre "<percorso>.tmp", ci fa scrivere, e solo se e' andato tutto bene lo
 * mette al posto del file vero. modo: "w" o "wb". */
static bool salva(const char *percorso, const char *modo, bool (*scrivi)(FILE *, void *),
                  void *ctx) {
    char provvisorio[1024];
    int n = snprintf(provvisorio, sizeof provvisorio, "%s.tmp", percorso);
    if (n < 0 || (size_t)n >= sizeof provvisorio) {
        fprintf(stderr, "%s: nome troppo lungo\n", percorso);
        return false;
    }
    FILE *f = fopen(provvisorio, modo);
    if (f == NULL) {
        perror(provvisorio);
        return false;
    }
    bool ok = scrivi(f, ctx);
    if (fclose(f) != 0) ok = false;              /* l'ultima scrittura e' qui */
    if (ok && rename(provvisorio, percorso) != 0) ok = false;
    if (!ok) {
        perror(provvisorio);
        remove(provvisorio);                     /* il file vero, se c'era, e' intatto */
    }
    return ok;
}

typedef enum { DATI_OK, DATI_NON_APRE, DATI_NON_NOSTRO, DATI_TRONCATO, DATI_TROPPI,
               DATI_AVANZO, DATI_MEMORIA } EsitoDati;

static const char *const MOTIVI[] = {
    "", "non si apre", "non e' un file di dati della gara (manca la firma)",
    "e' incompleto: i numeri sono meno di quelli dichiarati",
    "dichiara piu' numeri del massimo ammesso",
    "contiene altri byte dopo i numeri dichiarati", "memoria esaurita"
};

/* Carica i numeri di un file. Se va bene *v e' un array di *n numeri sullo
 * heap, del chiamante (free). Altrimenti *v e' NULL. */
static EsitoDati carica_dati(const char *percorso, int32_t **v, uint32_t *n) {
    *v = NULL;
    *n = 0;
    FILE *f = fopen(percorso, "rb");
    if (f == NULL) return DATI_NON_APRE;

    EsitoDati esito = DATI_OK;
    unsigned char firma[4];
    uint32_t quanti = 0;
    int32_t *numeri = NULL;
    if (fread(firma, 1, 4, f) != 4 || memcmp(firma, FIRMA, 4) != 0) esito = DATI_NON_NOSTRO;
    else if (!leggi_u32(f, &quanti)) esito = DATI_TRONCATO;
    else if (quanti > N_MAX) esito = DATI_TROPPI;        /* prima di allocare */
    else if ((numeri = malloc((quanti > 0 ? quanti : 1) * sizeof *numeri)) == NULL)
        esito = DATI_MEMORIA;

    for (uint32_t i = 0; esito == DATI_OK && i < quanti; i++) {
        uint32_t x;
        if (leggi_u32(f, &x)) numeri[i] = (int32_t)x;
        else esito = DATI_TRONCATO;
    }
    if (esito == DATI_OK && fgetc(f) != EOF) esito = DATI_AVANZO;
    fclose(f);                                   /* un'uscita sola, una chiusura */

    if (esito != DATI_OK) {
        free(numeri);
        return esito;
    }
    *v = numeri;
    *n = quanti;
    return DATI_OK;
}

/* ---- genera ---- */
static uint32_t seme = 2026;

/* un generatore piccolo e uguale dappertutto */
static int32_t prossimo(void) {
    seme = (seme * 1103515245u + 12345u) & 0x7fffffffu;
    return (int32_t)(seme % 1000000u);
}

typedef struct {
    const int32_t *v;
    uint32_t n;
} Dati;

static bool scrivi_dati_cb(FILE *f, void *ctx) {
    const Dati *d = ctx;
    return scrivi_dati(f, d->v, d->n);
}

static int cmd_genera(const char *quanti, const char *forma, const char *percorso) {
    char *fine;
    unsigned long n = strtoul(quanti, &fine, 10);
    if (quanti[0] < '0' || quanti[0] > '9' || *fine != '\0' || n > N_MAX) {
        fprintf(stderr, "%s: n va da 0 a %u\n", quanti, N_MAX);
        return 2;
    }
    bool caso = strcmp(forma, "caso") == 0, ordinati = strcmp(forma, "ordinati") == 0;
    if (!caso && !ordinati && strcmp(forma, "contrario") != 0) {
        fprintf(stderr, "%s: la forma e' caso, ordinati o contrario\n", forma);
        return 2;
    }

    int32_t *v = malloc((n > 0 ? n : 1) * sizeof *v);
    if (v == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 1;
    }
    for (unsigned long i = 0; i < n; i++)
        v[i] = caso ? prossimo() : ordinati ? (int32_t)i : (int32_t)(n - i);

    Dati d = { .v = v, .n = (uint32_t)n };
    bool ok = salva(percorso, "wb", scrivi_dati_cb, &d);
    free(v);
    if (!ok) {
        fprintf(stderr, "%s: non scritto\n", percorso);
        return 1;
    }
    printf("%s: %lu numeri (%s), %lu byte\n", percorso, n, forma, 8 + 4 * n);
    return 0;
}

/* ---- gara ---- */
typedef struct {
    const char *file;
    uint32_t n;
    long long confronti[ALGORITMI];
} Risultato;

typedef struct {
    const Risultato *r;
    size_t quanti;
} Tabella;

static bool scrivi_tabella(FILE *f, void *ctx) {
    const Tabella *t = ctx;
    if (fprintf(f, "%s\n", INTESTAZIONE) < 0) return false;
    for (size_t i = 0; i < t->quanti; i++) {
        const Risultato *r = &t->r[i];
        if (fprintf(f, "%s;%u;%lld;%lld;%lld;%lld\n", r->file, r->n, r->confronti[0],
                    r->confronti[1], r->confronti[2], r->confronti[3]) < 0) return false;
    }
    return true;
}

static bool in_ordine(const int32_t *v, size_t n) {
    for (size_t i = 1; i < n; i++) if (v[i - 1] > v[i]) return false;
    return true;
}

/* Fa gareggiare i quattro algoritmi sugli stessi dati, ciascuno su una copia.
 * false se manca la memoria o se un algoritmo non ordina. */
static bool gareggia(const int32_t *dati, uint32_t n, Risultato *r) {
    size_t byte = (n > 0 ? n : 1) * sizeof dati[0];
    int32_t *copia = malloc(byte);
    if (copia == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return false;
    }
    bool ok = true;
    for (int a = 0; ok && a < ALGORITMI; a++) {
        memcpy(copia, dati, n * sizeof dati[0]);     /* tutti partono dagli stessi dati */
        r->confronti[a] = 0;
        ORDINA[a](copia, n, sizeof copia[0], cmp_int_conta, &r->confronti[a]);
        if (!in_ordine(copia, n)) {
            fprintf(stderr, "%s: %s NON ha ordinato\n", r->file, NOMI[a]);
            ok = false;
        }
    }
    free(copia);
    return ok;
}

static int cmd_gara(int quanti, char *file[]) {
    Risultato *r = malloc((size_t)quanti * sizeof *r);
    if (r == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 1;
    }
    size_t fatti = 0;
    int esito = 0;
    for (int i = 0; i < quanti; i++) {
        if (strpbrk(file[i], ";\n") != NULL || strlen(file[i]) >= NOME_MAX) {
            fprintf(stderr, "%s: saltato, il nome non puo' stare in %s (';', a capo o "
                    "piu' di %d caratteri)\n", file[i], FILE_GARA, NOME_MAX - 1);
            esito = 1;
            continue;
        }
        int32_t *dati;
        uint32_t n;
        EsitoDati caricato = carica_dati(file[i], &dati, &n);
        if (caricato != DATI_OK) {
            fprintf(stderr, "%s: saltato, %s\n", file[i], MOTIVI[caricato]);
            esito = 1;
            continue;
        }
        r[fatti] = (Risultato){ .file = file[i], .n = n };
        if (gareggia(dati, n, &r[fatti])) fatti++;
        else esito = 1;
        free(dati);
    }

    Tabella t = { .r = r, .quanti = fatti };
    if (salva(FILE_GARA, "w", scrivi_tabella, &t)) {
        printf("%zu file su %d in %s\n", fatti, quanti, FILE_GARA);
    } else {
        fprintf(stderr, "%s: non scritto\n", FILE_GARA);
        esito = 1;
    }
    free(r);
    return esito;
}

/* ---- leggi ---- */

/* una riga intera senza l'a capo; se e' piu' lunga del buffer butta il resto.
 * 1: letta; 0: fine del file; -1: troppo lunga */
static int leggi_riga(FILE *f, char *riga, size_t dim) {
    if (fgets(riga, (int)dim, f) == NULL) return 0;
    size_t lung = strlen(riga);
    if (lung > 0 && riga[lung - 1] == '\n') {
        riga[lung - 1] = '\0';
        return 1;
    }
    if (feof(f)) return 1;                       /* l'ultima riga, senza a capo */
    int c;
    while ((c = fgetc(f)) != EOF && c != '\n') { }   /* il resto della riga */
    return -1;
}

/* Smonta una riga della tabella. false se non ha la forma dichiarata: sei
 * campi, nessuno vuoto, niente dopo il sesto. */
static bool smonta(const char *riga, char nome[NOME_MAX], unsigned long *n,
                   long long confronti[ALGORITMI]) {
    char avanzo;
    int letti = sscanf(riga, "%255[^;];%lu;%lld;%lld;%lld;%lld%c", nome, n, &confronti[0],
                       &confronti[1], &confronti[2], &confronti[3], &avanzo);
    if (letti != 6) return false;                /* 7: c'e' altro dopo l'ultimo campo */
    for (int a = 0; a < ALGORITMI; a++)
        if (confronti[a] < 0) return false;
    return true;
}

static int cmd_leggi(void) {
    FILE *f = fopen(FILE_GARA, "r");
    if (f == NULL) {
        perror(FILE_GARA);
        return 1;
    }
    char riga[RIGA_MAX];
    if (leggi_riga(f, riga, sizeof riga) != 1 || strcmp(riga, INTESTAZIONE) != 0) {
        fprintf(stderr, "%s: la prima riga non e' \"%s\": non e' una tabella della gara\n",
                FILE_GARA, INTESTAZIONE);
        fclose(f);
        return 1;
    }
    size_t buone = 0, scartate = 0;
    int letta;
    while ((letta = leggi_riga(f, riga, sizeof riga)) != 0) {
        char nome[NOME_MAX];
        unsigned long n;
        long long confronti[ALGORITMI];
        if (letta < 0 || !smonta(riga, nome, &n, confronti)) {
            scartate++;
            continue;
        }
        buone++;
        long long minimo = confronti[0];
        for (int a = 1; a < ALGORITMI; a++)
            if (confronti[a] < minimo) minimo = confronti[a];
        printf("%s (%lu numeri): vince", nome, n);
        const char *separatore = " ";
        for (int a = 0; a < ALGORITMI; a++)
            if (confronti[a] == minimo) {            /* a pari merito, tutti */
                printf("%s%s", separatore, NOMI[a]);
                separatore = ", ";
            }
        printf(" con %lld confronti\n", minimo);
    }
    bool errore = ferror(f) != 0;                /* dopo la lettura: fine o errore? */
    if (errore) perror(FILE_GARA);
    fclose(f);
    if (buone == 0 && scartate == 0) printf("%s non contiene risultati\n", FILE_GARA);
    if (scartate > 0)
        fprintf(stderr, "%s: %zu righe scartate, non hanno sei campi\n", FILE_GARA, scartate);
    return errore || scartate > 0 ? 1 : 0;
}

int main(int argc, char *argv[]) {
    if (argc == 5 && strcmp(argv[1], "genera") == 0)
        return cmd_genera(argv[2], argv[3], argv[4]);
    if (argc >= 3 && strcmp(argv[1], "gara") == 0)
        return cmd_gara(argc - 2, argv + 2);
    if (argc == 2 && strcmp(argv[1], "leggi") == 0)
        return cmd_leggi();
    fprintf(stderr, "uso: %s genera n forma file   (forma: caso, ordinati, contrario)\n"
            "     %s gara file...\n"
            "     %s leggi\n", argv[0], argv[0], argv[0]);
    return 2;
}
