/*
 * Esercizio 7.8 - Indovinare, e la radice
 *
 * La ricerca binaria senza array: basta una domanda a cui si risponda "troppo
 * grande" o "troppo piccolo". Il programma ha tre usi:
 *
 *     ./bin/e08                 indovina un numero fra 1 e 1000000 pensato
 *                               dall'utente, in non piu' di venti tentativi
 *     ./bin/e08 144 1000000     la radice intera di ciascun numero
 *     ./bin/e08 prove           le prove: il gioco su tutti i numeri possibili
 *                               e la radice sui casi di bordo
 *
 * Nel gioco il programma propone un numero e l'utente risponde con un
 * carattere: < se il numero pensato e' minore di quello proposto, > se e'
 * maggiore, = se e' quello. Le risposte si leggono dallo standard input,
 * separate da spazi o a capo, quindi il gioco si puo' pilotare con una pipe:
 *
 *     printf '> < =\n' | ./bin/e08
 *
 * Scelte: in entrambe le funzioni l'intervallo e' semiaperto [lo, hi), come
 * nel capitolo. Nel gioco i candidati sono [1, 1000001): un milione di numeri,
 * meno di 2^20, e poiche' ogni risposta scarta il numero proposto e almeno
 * meta' degli altri bastano venti domande. Se l'intervallo si svuota le
 * risposte erano contraddittorie, e il programma lo dice. Chi risponde e' una
 * callback (l'utente alla tastiera, oppure nelle prove una funzione che
 * conosce il numero): cosi' la stessa indovina si prova su tutto il milione.
 * radice_intera ha la forma di primo_non_minore: fra i candidati [1, 2^32)
 * cerca il primo il cui quadrato supera n, e la radice e' quello prima. 2^32
 * basta come estremo escluso perche' il suo quadrato, 2^64, supera ogni
 * uint64_t. Il "lo - 1" finale non e' la sottrazione pericolosa: lo parte da
 * 1 e non scende mai.
 *
 * Errore tipico evitato: il quadrato che non ci sta. m * m con m oltre 2^32
 * supera 2^64 e, fra uint64_t, ricomincia da zero senza avvisare: il
 * confronto m * m <= n darebbe risposte assurde per gli n grandi. Qui non si
 * moltiplica mai: si confronta m <= n / m, che per interi positivi dice la
 * stessa cosa (m non e' mai 0, perche' lo parte da 1). Anche le prove
 * controllano il risultato con le sole divisioni.
 */
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MINIMO        1u
#define MASSIMO       1000000u
#define MAX_TENTATIVI 20u

/* ---- indovinare ---- */

/* come sta il numero pensato rispetto a quello proposto */
typedef enum { MINORE, MAGGIORE, UGUALE, FINE_RISPOSTE } Risposta;

/* chi risponde alle domande: riceve il numero proposto e il suo contesto */
typedef Risposta (*Oracolo)(uint32_t proposto, void *ctx);

typedef enum { INDOVINATO, CONTRADDIZIONE, INTERROTTO } Esito;

/* Indovina un numero fra minimo e massimo compresi facendo domande a chiedi.
 * In *numero il numero (solo se INDOVINATO), in *tentativi le domande fatte. */
static Esito indovina(uint32_t minimo, uint32_t massimo, Oracolo chiedi, void *ctx,
                      uint32_t *numero, uint32_t *tentativi) {
    uint32_t lo = minimo, hi = massimo + 1;  /* i candidati sono [lo, hi) */
    *tentativi = 0;
    while (lo < hi) {
        uint32_t m = lo + (hi - lo) / 2;
        (*tentativi)++;
        switch (chiedi(m, ctx)) {
        case UGUALE:
            *numero = m;
            return INDOVINATO;
        case MAGGIORE:
            lo = m + 1;                      /* m e quelli prima sono scartati */
            break;
        case MINORE:
            hi = m;                          /* m e quelli dopo sono scartati */
            break;
        case FINE_RISPOSTE:
            return INTERROTTO;
        }
    }
    return CONTRADDIZIONE;                   /* non resta nessun candidato */
}

/* l'utente: legge <, > o = dallo standard input, saltando spazi e a capo */
static Risposta chiedi_utente(uint32_t proposto, void *ctx) {
    (void)ctx;
    for (;;) {
        printf("E' %" PRIu32 "? (<, > oppure =) ", proposto);
        fflush(stdout);
        char c;
        if (scanf(" %c", &c) != 1) return FINE_RISPOSTE;
        if (c == '<') return MINORE;
        if (c == '>') return MAGGIORE;
        if (c == '=') return UGUALE;
        printf("\nNon ho capito '%c': < se il tuo numero e' minore, > se e' maggiore.\n", c);
    }
}

/* per le prove: il contesto e' il numero pensato */
static Risposta chiedi_segreto(uint32_t proposto, void *ctx) {
    uint32_t segreto = *(const uint32_t *)ctx;
    if (segreto < proposto) return MINORE;
    if (segreto > proposto) return MAGGIORE;
    return UGUALE;
}

static int gioca(void) {
    printf("Pensa un numero fra %u e %u: lo indovino in al piu' %u tentativi.\n",
           MINIMO, MASSIMO, MAX_TENTATIVI);
    printf("Rispondi < se il tuo numero e' minore del mio, > se e' maggiore, = se e' lui.\n");
    uint32_t numero, tentativi;
    switch (indovina(MINIMO, MASSIMO, chiedi_utente, NULL, &numero, &tentativi)) {
    case INDOVINATO:
        printf("\nIndovinato: %" PRIu32 ", in %" PRIu32 " tentativi.\n", numero, tentativi);
        return 0;
    case CONTRADDIZIONE:
        printf("\nLe risposte si contraddicono: non resta nessun numero possibile "
               "(dopo %" PRIu32 " tentativi).\n", tentativi);
        return 1;
    case INTERROTTO:
        break;
    }
    printf("\nRisposte finite prima di indovinare (%" PRIu32 " tentativi).\n", tentativi);
    return 1;
}

/* ---- la radice ---- */

/* Il piu' grande intero il cui quadrato non supera n. */
static uint64_t radice_intera(uint64_t n) {
    /* fra i candidati [lo, hi) si cerca il primo con il quadrato maggiore di n:
     * a sinistra di lo i quadrati non superano n, da hi in poi lo superano */
    uint64_t lo = 1, hi = UINT64_C(1) << 32;
    while (lo < hi) {
        uint64_t m = lo + (hi - lo) / 2;
        if (m <= n / m) lo = m + 1;          /* m * m <= n, senza moltiplicare */
        else hi = m;                         /* puo' essere lui */
    }
    return lo - 1;                           /* lo >= 1: non va mai sotto zero */
}

/* r e' la radice intera di n? Controllato con le sole divisioni. */
static bool radice_giusta(uint64_t n, uint64_t r) {
    bool non_supera = r == 0 || r <= n / r;                  /* r * r <= n */
    bool successivo_supera = r + 1 > n / (r + 1);            /* (r+1)^2 > n */
    return non_supera && successivo_supera;
}

/* un intero senza segno a 64 bit scritto in base dieci, e niente altro */
static bool leggi_u64(const char *testo, uint64_t *n) {
    if (testo[0] < '0' || testo[0] > '9') return false;      /* niente segni */
    char *fine;
    errno = 0;
    unsigned long long valore = strtoull(testo, &fine, 10);
    if (errno != 0 || *fine != '\0') return false;           /* ERANGE: oltre 2^64 - 1 */
    *n = (uint64_t)valore;
    return true;
}

/* ---- le prove ---- */

static bool prova_gioco(void) {
    uint32_t massimo_tentativi = 0;
    for (uint32_t segreto = MINIMO; segreto <= MASSIMO; segreto++) {
        uint32_t numero = 0, tentativi;
        Esito e = indovina(MINIMO, MASSIMO, chiedi_segreto, &segreto, &numero, &tentativi);
        if (e != INDOVINATO || numero != segreto || tentativi > MAX_TENTATIVI) {
            printf("gioco: SBAGLIATO con %" PRIu32 " (%" PRIu32 " tentativi)\n",
                   segreto, tentativi);
            return false;
        }
        if (tentativi > massimo_tentativi) massimo_tentativi = tentativi;
    }
    printf("gioco: tutti i numeri da %u a %u indovinati, al piu' %" PRIu32 " tentativi\n",
           MINIMO, MASSIMO, massimo_tentativi);
    return true;
}

static bool prova_una_radice(uint64_t n, uint64_t attesa) {
    uint64_t r = radice_intera(n);
    bool ok = r == attesa && radice_giusta(n, r);
    printf("  radice_intera(%20" PRIu64 ") = %10" PRIu64 "  %s\n", n, r,
           ok ? "ok" : "SBAGLIATO");
    return ok;
}

static bool prova_radice(void) {
    bool ok = true;
    printf("radice, i casi di bordo:\n");
    ok &= prova_una_radice(0, 0);
    ok &= prova_una_radice(1, 1);
    ok &= prova_una_radice(2, 1);
    ok &= prova_una_radice(3, 1);

    /* intorno ai quadrati perfetti: k*k - 1, k*k, k*k + 1 (k < 2^32: k*k ci sta) */
    const uint64_t k[] = { 2, 3, 10, 1000, 65535, 65536, 65537, 2147483648u,
                           4294967294u, 4294967295u };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; i++) {
        uint64_t q = k[i] * k[i];
        ok &= prova_una_radice(q - 1, k[i] - 1);
        ok &= prova_una_radice(q, k[i]);
        ok &= prova_una_radice(q + 1, k[i]);
    }
    ok &= prova_una_radice(UINT64_MAX, 4294967295u);         /* 2^64 - 1 */

    /* a tappeto sui piccoli, contro la definizione */
    for (uint64_t n = 0; n <= 100000; n++) {
        if (!radice_giusta(n, radice_intera(n))) {
            printf("  radice_intera(%" PRIu64 ") SBAGLIATO\n", n);
            ok = false;
        }
    }
    printf("radice: %s\n", ok ? "tutte giuste (anche da 0 a 100000)" : "CI SONO ERRORI");
    return ok;
}

int main(int argc, char *argv[]) {
    if (argc == 1) return gioca();

    if (argc == 2 && strcmp(argv[1], "prove") == 0) {
        bool gioco = prova_gioco();
        bool radice = prova_radice();
        return gioco && radice ? 0 : 1;
    }

    int esito = 0;
    for (int i = 1; i < argc; i++) {
        uint64_t n;
        if (!leggi_u64(argv[i], &n)) {
            fprintf(stderr, "%s: non e' un intero fra 0 e %" PRIu64 "\n", argv[i], UINT64_MAX);
            esito = 2;
            continue;
        }
        printf("radice_intera(%" PRIu64 ") = %" PRIu64 "\n", n, radice_intera(n));
    }
    return esito;
}
