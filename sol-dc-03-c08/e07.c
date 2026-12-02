/*
 * Esercizio 8.7 - Due chiavi, due passate
 *
 * Cinquanta persone (nome ed eta') vanno messe in ordine di eta' e, a parita'
 * di eta', in ordine di nome. Il programma lo fa in tre modi sugli stessi
 * dati, stampa i tre risultati e dice quali coincidono:
 *
 *     1. due passate con insertion (per nome, poi per eta');
 *     2. due passate con selection (per nome, poi per eta');
 *     3. una passata di qsort con un comparatore a due livelli.
 *
 *     ./bin/e07
 *
 * Che cosa si vede: 1 e 3 coincidono, 2 no. Tutti e tre i risultati sono in
 * ordine di eta', ma solo 1 e 3 hanno i nomi in ordine dentro ogni eta'.
 * Insertion e' stabile: la seconda passata non scavalca mai un uguale, e fra
 * i coetanei resta l'ordine di nome lasciato dalla prima. Selection non lo
 * e': lo scambio che porta il minimo davanti fa saltare all'elemento spostato
 * i suoi coetanei, e l'ordine di nome si perde (con questi dati, in sei
 * eta' su otto). Il comparatore a due livelli non ha bisogno della stabilita':
 * per lui due persone sono uguali solo se hanno la stessa eta' e lo stesso
 * nome, e allora sono indistinguibili. E' la forma obbligata con qsort, che
 * la stabilita' non la promette.
 *
 * Scelte: i nomi sono quattro (Greta, Loretta, Max, Nami) e le eta' otto, da
 * 18 a 25: fra cinquanta persone ci sono per forza molti omonimi coetanei, ed
 * e' voluto, perche' sono proprio gli uguali a mettere alla prova la
 * stabilita'. "Coincidono" vuol dire: stesso nome e stessa eta' in ogni
 * posizione. I numeri escono dal generatore del capitolo (seme 2026), ma se
 * ne usano le cifre alte: le cifre basse di un generatore di questo tipo si
 * ripetono con periodo brevissimo (prossimo() % 4 fa sempre lo stesso giro di
 * quattro valori). Il programma controlla da solo cio' che afferma: ogni
 * risultato e' in ordine di eta', e dice per ciascuno se e' in ordine anche
 * di nome fra i coetanei.
 *
 * Errore tipico evitato: l'ordine delle due passate. Si ordina PRIMA per la
 * chiave meno importante (il nome) e POI per la piu' importante (l'eta'):
 * l'ultima passata e' quella che comanda, la prima sopravvive solo fra gli
 * uguali della seconda. Al contrario (prima eta', poi nome) si ottiene
 * l'elenco in ordine di nome, con le eta' in ordine solo fra gli omonimi.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N_PERSONE  50u
#define ETA_MINIMA 18
#define ETA_MASSIMA 25

typedef struct {
    char nome[12];
    int eta;
} Persona;

typedef int (*Confronto)(const Persona *a, const Persona *b);

/* ---- i comparatori ---- */

static int per_nome(const Persona *a, const Persona *b) {
    return strcmp(a->nome, b->nome);
}

static int per_eta(const Persona *a, const Persona *b) {
    return (a->eta > b->eta) - (a->eta < b->eta);
}

/* due livelli in una funzione: prima l'eta'; solo se e' uguale, il nome */
static int per_eta_e_nome(const Persona *a, const Persona *b) {
    int c = per_eta(a, b);
    return c != 0 ? c : per_nome(a, b);
}

/* lo stesso, con la firma che vuole qsort */
static int per_eta_e_nome_qsort(const void *a, const void *b) {
    return per_eta_e_nome(a, b);
}

/* ---- i due algoritmi ---- */

/* insertion: stabile, perche' un elemento scende solo se quello a sinistra
 * e' strettamente maggiore, e quindi non scavalca mai un suo uguale */
static void inserimento(Persona *v, size_t n, Confronto cmp) {
    for (size_t i = 1; i < n; i++)
        for (size_t j = i; j > 0 && cmp(&v[j - 1], &v[j]) > 0; j--) {
            Persona t = v[j - 1]; v[j - 1] = v[j]; v[j] = t;
        }
}

/* selection: non stabile, lo scambio fa saltare a v[i] i suoi uguali */
static void selezione(Persona *v, size_t n, Confronto cmp) {
    for (size_t i = 0; i + 1 < n; i++) {
        size_t min = i;
        for (size_t j = i + 1; j < n; j++)
            if (cmp(&v[j], &v[min]) < 0) min = j;
        Persona t = v[i]; v[i] = v[min]; v[min] = t;
    }
}

/* ---- i dati ---- */

static uint32_t seme = 2026;

static int prossimo(void) {
    seme = (seme * 1103515245u + 12345u) & 0x7fffffffu;
    return (int)(seme % 1000000u);
}

/* un numero fra 0 e quanti - 1, dalle cifre alte di prossimo() */
static int a_caso_fra(int quanti) {
    return prossimo() / 1000 % quanti;
}

static void genera(Persona *v, size_t n) {
    static const char *const NOMI[] = { "Greta", "Loretta", "Max", "Nami" };
    const int n_nomi = (int)(sizeof NOMI / sizeof NOMI[0]);
    seme = 2026;
    for (size_t i = 0; i < n; i++) {
        strcpy(v[i].nome, NOMI[a_caso_fra(n_nomi)]);     /* tutti piu' corti di 12 */
        v[i].eta = ETA_MINIMA + a_caso_fra(ETA_MASSIMA - ETA_MINIMA + 1);
    }
}

/* ---- stampa e controlli ---- */

static void stampa(const char *che_cosa, const Persona *v, size_t n) {
    printf("%s\n", che_cosa);
    for (size_t i = 0; i < n; i++) {
        char voce[20];
        snprintf(voce, sizeof voce, "%s(%d)", v[i].nome, v[i].eta);
        printf("  %-12s%s", voce, (i + 1) % 5 == 0 || i + 1 == n ? "\n" : "");
    }
}

/* v e' in ordine secondo cmp? */
static bool in_ordine(const Persona *v, size_t n, Confronto cmp) {
    for (size_t i = 1; i < n; i++)
        if (cmp(&v[i - 1], &v[i]) > 0) return false;
    return true;
}

/* stesso nome e stessa eta' in ogni posizione */
static bool coincidono(const Persona *a, const Persona *b, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (a[i].eta != b[i].eta || strcmp(a[i].nome, b[i].nome) != 0) return false;
    return true;
}

static void dice_coincidono(const char *primo, const char *secondo, bool uguali) {
    printf("  %-22s e %-22s %s\n", primo, secondo, uguali ? "coincidono" : "sono DIVERSI");
}

static bool giudica(const char *che_cosa, const Persona *v, size_t n) {
    bool eta = in_ordine(v, n, per_eta);
    bool tutto = in_ordine(v, n, per_eta_e_nome);
    printf("  %-22s per eta': %-3s  per nome fra i coetanei: %s\n", che_cosa,
           eta ? "si'" : "NO", tutto ? "si'" : "no");
    return eta;
}

int main(void) {
    Persona dati[N_PERSONE], a[N_PERSONE], b[N_PERSONE], c[N_PERSONE];
    genera(dati, N_PERSONE);
    memcpy(a, dati, sizeof a);           /* ogni metodo parte dagli stessi dati */
    memcpy(b, dati, sizeof b);
    memcpy(c, dati, sizeof c);

    inserimento(a, N_PERSONE, per_nome);         /* prima la chiave secondaria... */
    inserimento(a, N_PERSONE, per_eta);          /* ...poi la principale */

    selezione(b, N_PERSONE, per_nome);
    selezione(b, N_PERSONE, per_eta);

    qsort(c, N_PERSONE, sizeof c[0], per_eta_e_nome_qsort);

    stampa("in partenza:", dati, N_PERSONE);
    stampa("\n1. insertion, due passate (nome, poi eta'):", a, N_PERSONE);
    stampa("\n2. selection, due passate (nome, poi eta'):", b, N_PERSONE);
    stampa("\n3. qsort, comparatore a due livelli:", c, N_PERSONE);

    printf("\nin ordine?\n");
    bool ordinati = true;
    ordinati &= giudica("1. insertion", a, N_PERSONE);
    ordinati &= giudica("2. selection", b, N_PERSONE);
    ordinati &= giudica("3. qsort", c, N_PERSONE);

    printf("\nquali coincidono?\n");
    bool ins_qsort = coincidono(a, c, N_PERSONE);
    dice_coincidono("1. insertion", "3. qsort", ins_qsort);
    dice_coincidono("1. insertion", "2. selection", coincidono(a, b, N_PERSONE));
    dice_coincidono("2. selection", "3. qsort", coincidono(b, c, N_PERSONE));

    /* l'esito: tutti in ordine di eta', e i due metodi corretti d'accordo.
     * Che selection sia diverso non e' un errore del programma: e' la risposta. */
    if (!ordinati || !ins_qsort) {
        printf("ERRORE: un risultato non e' in ordine, o insertion e qsort non coincidono\n");
        return 1;
    }
    return 0;
}
