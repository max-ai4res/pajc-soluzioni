/*
 * Esercizio 9.7 - Cercare una parola
 *
 * Riceve una parola e uno o piu' nomi di file, e stampa ogni riga che
 * contiene la parola, preceduta dal nome del file e dal numero della riga,
 * come grep -n. Con -i non distingue maiuscole e minuscole.
 *
 *     ./bin/e07 lista e07_testo.txt e07_altro.txt
 *     ./bin/e07 -i greta e07_testo.txt
 *
 * Idea: le righe possono essere di qualunque lunghezza, quindi nessun buffer
 * fisso basta. leggi_riga compone la riga in un blocco che cresce per
 * raddoppio: chiama fgets sullo spazio rimasto, e se il pezzo letto non
 * finisce con l'a capo allarga il blocco e continua dallo stesso punto. Solo
 * quando la riga e' intera la si conta e vi si cerca la parola. Il blocco e'
 * uno solo per tutto il programma, riusato da una riga all'altra e da un file
 * all'altro, e liberato alla fine.
 *
 * Scelte: la parola e' una sequenza di caratteri cercata cosi' com'e', anche
 * dentro un'altra parola ("lista" si trova in "listato"), come grep -F; la
 * ricerca e' la piu' semplice, un confronto per ogni posizione della riga, e
 * strcasecmp non e' C standard: il confronto senza maiuscole e' scritto a
 * mano con tolower. Il nome del file si stampa sempre, anche con un file
 * solo (grep lo fa con -H). Senza nomi di file si legge lo standard input.
 * La fine del file si scopre dal NULL di fgets, mai con while (!feof(f));
 * l'ultima riga senza a capo e' una riga come le altre. Codice d'uscita come
 * grep: 0 se almeno una riga e' stata trovata, 1 se nessuna, 2 se un file non
 * si e' aperto o e' mancata la memoria (un file che non si apre viene
 * segnalato con perror e non ferma gli altri).
 *
 * Errore tipico evitato: numerare i pezzi. Con un buffer fisso una riga lunga
 * arriva in due o tre pezzi: se il contatore sale a ogni fgets, da li' in poi
 * tutti i numeri sono sbagliati, e una parola a cavallo fra due pezzi non
 * viene trovata. Qui il contatore sale una volta per ogni riga restituita da
 * leggi_riga, cioe' quando e' arrivato l'a capo (o la fine del file), e la
 * ricerca avviene sulla riga ricomposta. In e07_testo.txt la riga 3 e' lunga
 * 300 caratteri, con "lista" a cavallo del primo pezzo e del secondo: il
 * blocco parte da 64.
 */
#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAP_INIZIALE 64

/* il blocco che cresce, in cui si compone una riga */
typedef struct {
    char *testo;
    size_t cap;
} Riga;

typedef enum { RIGA_LETTA, RIGA_FINE, RIGA_SENZA_MEMORIA } EsitoRiga;

/* Legge da f una riga intera, di qualunque lunghezza, senza l'a capo.
 * RIGA_FINE quando non c'e' piu' niente da leggere (o per un errore di
 * lettura: lo dice ferror). Il blocco in r cresce quando serve e resta di chi
 * chiama, che lo libera alla fine. */
static EsitoRiga leggi_riga(FILE *f, Riga *r) {
    size_t lung = 0;                             /* i caratteri gia' composti */
    for (;;) {
        if (r->cap - lung < 2) {                 /* non c'e' posto per un pezzo */
            size_t cap = r->cap == 0 ? CAP_INIZIALE : r->cap * 2;
            char *testo = realloc(r->testo, cap);
            if (testo == NULL) return RIGA_SENZA_MEMORIA;
            r->testo = testo;
            r->cap = cap;
        }
        size_t spazio = r->cap - lung;
        if (spazio > INT_MAX) spazio = INT_MAX;  /* fgets vuole un int */
        if (fgets(r->testo + lung, (int)spazio, f) == NULL)
            return lung > 0 ? RIGA_LETTA : RIGA_FINE;    /* l'ultima, senza a capo */
        lung += strlen(r->testo + lung);
        if (lung > 0 && r->testo[lung - 1] == '\n') {
            r->testo[lung - 1] = '\0';           /* via l'a capo: la riga e' intera */
            return RIGA_LETTA;
        }
        /* niente a capo: la riga continua (o il file e' finito, e lo dira'
         * la prossima fgets) */
    }
}

static bool stesso_carattere(char a, char b, bool ignora_maiuscole) {
    if (!ignora_maiuscole) return a == b;
    return tolower((unsigned char)a) == tolower((unsigned char)b);
}

/* la riga contiene la parola? */
static bool contiene(const char *riga, const char *parola, bool ignora_maiuscole) {
    if (parola[0] == '\0') return true;          /* la parola vuota sta ovunque */
    for (; *riga != '\0'; riga++) {
        size_t i = 0;                            /* il terminatore della riga ferma il ciclo */
        while (parola[i] != '\0' && stesso_carattere(riga[i], parola[i], ignora_maiuscole)) i++;
        if (parola[i] == '\0') return true;
    }
    return false;
}

/* Stampa le righe di f che contengono la parola e le conta in *trovate.
 * false se e' mancata la memoria o la lettura si e' interrotta per un errore.
 * Non chiude f. */
static bool cerca(FILE *f, const char *nome, const char *parola, bool ignora_maiuscole,
                  Riga *r, size_t *trovate) {
    size_t numero = 0;
    EsitoRiga esito;
    while ((esito = leggi_riga(f, r)) == RIGA_LETTA) {
        numero++;                                /* una riga intera, non un pezzo */
        if (contiene(r->testo, parola, ignora_maiuscole)) {
            printf("%s:%zu:%s\n", nome, numero, r->testo);
            (*trovate)++;
        }
    }
    if (esito == RIGA_SENZA_MEMORIA) {
        fprintf(stderr, "%s: memoria esaurita alla riga %zu\n", nome, numero + 1);
        return false;
    }
    if (ferror(f)) {
        perror(nome);
        return false;
    }
    return true;
}

int main(int argc, char *argv[]) {
    int primo = 1;
    bool ignora_maiuscole = false;
    if (argc > 1 && strcmp(argv[1], "-i") == 0) {
        ignora_maiuscole = true;
        primo = 2;
    }
    if (argc <= primo) {
        fprintf(stderr, "uso: %s [-i] parola [file ...]\n", argv[0]);
        return 2;
    }
    const char *parola = argv[primo];

    Riga r = { .testo = NULL, .cap = 0 };
    size_t trovate = 0;
    bool errori = false;
    if (primo + 1 == argc) {
        if (!cerca(stdin, "(standard input)", parola, ignora_maiuscole, &r, &trovate))
            errori = true;
    }
    for (int i = primo + 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "r");
        if (f == NULL) {
            perror(argv[i]);                     /* e si prosegue con gli altri */
            errori = true;
            continue;
        }
        if (!cerca(f, argv[i], parola, ignora_maiuscole, &r, &trovate)) errori = true;
        fclose(f);
    }
    free(r.testo);
    if (errori) return 2;
    return trovate > 0 ? 0 : 1;
}
