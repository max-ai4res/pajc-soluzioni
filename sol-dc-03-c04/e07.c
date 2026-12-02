/*
 * Esercizio 4.7 - Le ultime righe
 *
 * Legge righe dallo standard input fino alla fine e stampa solo le ultime N,
 * nell'ordine in cui sono arrivate. N e' il primo argomento (10 se manca).
 *
 *     $ ./bin/e07 2 < elenco.txt
 *
 * Scelte: un anello che dimentica, come Ultime nel capitolo, ma di puntatori:
 * le righe sono lunghe quanto vogliono, quindi ciascuna sta in un blocco suo
 * sullo heap, e l'anello ha N celle di tipo char *. L'anello possiede le
 * righe che contiene: le libera quando le copre e alla fine. leggi_riga legge
 * un carattere alla volta in un blocco che raddoppia, e tiene il '\n' in
 * fondo alla riga: cosi' un'ultima riga senza a capo esce senza a capo,
 * com'era. In memoria ci sono al piu' le N righe dell'anello e quella appena
 * letta, che per un istante e' la N+1-esima. Con N uguale a 0 il programma
 * legge tutto e non stampa niente.
 *
 * Errore tipico evitato: la riga coperta. Quando l'anello e' pieno la riga
 * nuova va nella cella della piu' vecchia: quella va liberata PRIMA di
 * sovrascriverne il puntatore, altrimenti si perde un blocco per ogni riga
 * letta oltre la N-esima. Con dieci righe di prova non si vede; con un
 * ingresso di qualche gigabyte il programma occupa tutta la memoria.
 */
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define N_PREDEFINITO 10

/* ---- l'anello che dimentica ---- */

typedef struct {
    char **righe;                /* cap puntatori; le righe sono dell'anello */
    size_t cap;
    size_t testa, n;             /* dove sta la piu' vecchia, e quante sono */
} Ultime;

/* false se manca la memoria. Con cap a zero non alloca niente. */
static bool ultime_init(Ultime *u, size_t cap) {
    *u = (Ultime){ .righe = NULL, .cap = cap, .testa = 0, .n = 0 };
    if (cap == 0) return true;
    u->righe = malloc(cap * sizeof *u->righe);
    return u->righe != NULL;
}

/* Mette la riga in fondo; se l'anello e' pieno copre la piu' vecchia.
 * La riga (un blocco di malloc) passa all'anello, che la liberera'. */
static void ultime_metti(Ultime *u, char *riga) {
    if (u->cap == 0) {           /* niente da ricordare */
        free(riga);
        return;
    }
    size_t dove = (u->testa + u->n) % u->cap;
    if (u->n < u->cap) {
        u->n++;                                  /* c'era posto */
    } else {
        free(u->righe[dove]);                    /* la piu' vecchia: prima si libera */
        u->testa = (u->testa + 1) % u->cap;
    }
    u->righe[dove] = riga;                       /* poi si copre il puntatore */
}

static void ultime_stampa(const Ultime *u, FILE *f) {
    for (size_t i = 0; i < u->n; i++)
        fputs(u->righe[(u->testa + i) % u->cap], f);
}

static void ultime_free(Ultime *u) {
    for (size_t i = 0; i < u->n; i++)
        free(u->righe[(u->testa + i) % u->cap]);
    free(u->righe);
    *u = (Ultime){ .righe = NULL, .cap = 0, .testa = 0, .n = 0 };
}

/* ---- la lettura ---- */

/* Legge una riga di qualunque lunghezza, '\n' compreso se c'e'. Restituisce
 * un blocco nuovo, di chi chiama (che lo libera con free), oppure NULL: alla
 * fine dell'ingresso, e allora *errore resta false, o se manca la memoria, e
 * allora *errore diventa true. */
static char *leggi_riga(FILE *f, bool *errore) {
    char *riga = NULL;
    size_t lung = 0, cap = 0;
    int ch;                      /* int, non char: deve poter valere EOF */

    while ((ch = fgetc(f)) != EOF) {
        if (lung + 2 > cap) {                    /* il carattere e il terminatore */
            size_t nuova = cap == 0 ? 64 : cap * 2;
            char *piu = realloc(riga, nuova);
            if (piu == NULL) {
                free(riga);
                *errore = true;
                return NULL;
            }
            riga = piu;
            cap = nuova;
        }
        riga[lung++] = (char)ch;
        if (ch == '\n') break;
    }
    if (riga != NULL) riga[lung] = '\0';
    return riga;                 /* NULL se non c'era piu' niente da leggere */
}

/* Il numero di righe scritto in s; false se non e' un intero senza segno. */
static bool leggi_n(const char *s, size_t *n) {
    if (*s < '0' || *s > '9') return false;      /* niente segno, niente spazi */
    char *fine;
    errno = 0;
    unsigned long long v = strtoull(s, &fine, 10);
    if (errno != 0 || *fine != '\0' || v > SIZE_MAX / sizeof(char *)) return false;
    *n = (size_t)v;
    return true;
}

int main(int argc, char *argv[]) {
    size_t n = N_PREDEFINITO;
    if (argc > 2 || (argc == 2 && !leggi_n(argv[1], &n))) {
        fprintf(stderr, "uso: %s [N]   (le ultime N righe dello standard input; %d se manca)\n",
                argv[0], N_PREDEFINITO);
        return 2;
    }

    Ultime u;
    if (!ultime_init(&u, n)) {
        fprintf(stderr, "memoria esaurita: %zu righe sono troppe\n", n);
        return 1;
    }

    bool errore = false;
    char *riga;
    while ((riga = leggi_riga(stdin, &errore)) != NULL)
        ultime_metti(&u, riga);                  /* da qui la riga e' dell'anello */

    if (errore) fprintf(stderr, "memoria esaurita durante la lettura\n");
    else ultime_stampa(&u, stdout);
    ultime_free(&u);
    return errore ? 1 : 0;
}
