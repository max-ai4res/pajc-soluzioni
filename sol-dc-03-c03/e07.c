/*
 * Esercizio 3.7 - Parentesi di tre tipi
 *
 * bilanciate estesa alle graffe: quando il testo non e' bilanciato dice il
 * tipo del primo errore (chiusa senza aperta, chiusa del tipo sbagliato,
 * aperta mai chiusa) e la sua posizione, riga e colonna contate da 1. Il
 * programma controlla il sorgente C il cui nome arriva dalla riga di comando:
 *
 *     ./bin/e07 e07_buono.txt
 *     ./bin/e07 e07_rotto.txt
 *
 * Esce con 0 se le parentesi sono bilanciate, 1 se non lo sono, 2 se il file
 * non si apre.
 *
 * Scelte: lo stack e' un array che cresce, perche' la profondita' non si
 * conosce in anticipo. Per "aperta mai chiusa" la posizione e' quella
 * dell'ultima parentesi rimasta aperta, cioe' la cima dello stack a fine file:
 * e' la piu' interna, quella a cui manca la chiusura piu' vicina. Per "chiusa
 * del tipo sbagliato" la posizione e' quella della chiusa, e si riporta anche
 * dov'era l'aperta che ha incontrato. Una tabulazione conta una colonna.
 *
 * Errori tipici evitati: (1) sullo stack non va il solo carattere ma una
 * piccola struct con il carattere E la sua posizione, altrimenti a fine file
 * si sa che una parentesi e' rimasta aperta ma non dove; (2) le parentesi
 * dentro una stringa, una costante carattere o un commento non contano: il
 * ciclo tiene uno stato (codice, stringa, carattere, commento di riga, commento
 * a blocco) e guarda le parentesi solo nel codice. Senza, printf("(") sarebbe
 * un errore.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum {
    BILANCIATE,
    CHIUSA_SENZA_APERTA,
    CHIUSA_SBAGLIATA,
    APERTA_MAI_CHIUSA,
    SENZA_MEMORIA
} Esito;

typedef struct {
    char c;                      /* la parentesi */
    size_t riga, col;            /* dove si trova, contando da 1 */
} Segno;

typedef struct {
    Esito tipo;
    Segno dove;                  /* la parentesi dell'errore */
    Segno aperta;                /* solo CHIUSA_SBAGLIATA: l'aperta incontrata */
} Errore;

/* ---- lo stack di Segno, su array che cresce ---- */

typedef struct {
    Segno *dati;
    size_t n, cap;               /* n: quanti sono, e la prima cella libera */
} Stack;

static bool stack_push(Stack *s, Segno x) {
    if (s->n == s->cap) {
        size_t cap = s->cap == 0 ? 8 : s->cap * 2;
        Segno *dati = realloc(s->dati, cap * sizeof *dati);
        if (dati == NULL) return false;
        s->dati = dati;
        s->cap = cap;
    }
    s->dati[s->n++] = x;
    return true;
}

static bool stack_pop(Stack *s, Segno *x) {
    if (s->n == 0) return false;
    *x = s->dati[--s->n];
    return true;
}

/* ---- la lettura, che tiene il conto di riga e colonna ---- */

typedef struct {
    FILE *f;
    size_t riga, col;            /* posizione dell'ultimo carattere letto */
    bool a_capo;                 /* l'ultimo letto era '\n' */
} Lettore;

/* int, non char: EOF deve restare distinto da ogni carattere */
static int leggi(Lettore *l) {
    int c = fgetc(l->f);
    if (c == EOF) return EOF;
    if (l->a_capo) {
        l->riga++;
        l->col = 0;
        l->a_capo = false;
    }
    l->col++;
    if (c == '\n') l->a_capo = true;
    return c;
}

/* il prossimo carattere, senza consumarlo */
static int guarda(Lettore *l) {
    int c = fgetc(l->f);
    if (c != EOF) ungetc(c, l->f);
    return c;
}

static char chiusa_di(char aperta) {
    return aperta == '(' ? ')' : aperta == '[' ? ']' : '}';
}

/* Controlla le parentesi tonde, quadre e graffe del sorgente C letto da f,
 * ignorando stringhe, costanti carattere e commenti. Restituisce BILANCIATE
 * oppure il tipo del primo errore, descritto in *e. Non chiude f. */
Esito bilanciate(FILE *f, Errore *e) {
    enum { CODICE, STRINGA, CARATTERE, COMMENTO_RIGA, COMMENTO_BLOCCO } stato = CODICE;
    Lettore l = { .f = f, .riga = 1, .col = 0, .a_capo = false };
    Stack s = { .dati = NULL, .n = 0, .cap = 0 };
    bool barra = false;          /* il carattere prima era una '\' attiva */
    Esito esito = BILANCIATE;
    int c;

    while (esito == BILANCIATE && (c = leggi(&l)) != EOF) {
        switch (stato) {
        case STRINGA:
        case CARATTERE:
            if (barra) barra = false;                    /* \" e \' non chiudono */
            else if (c == '\\') barra = true;
            else if (c == (stato == STRINGA ? '"' : '\'') || c == '\n') stato = CODICE;
            break;
        case COMMENTO_RIGA:
            if (c == '\n' && !barra) stato = CODICE;     /* \ a fine riga: continua */
            barra = c == '\\';
            break;
        case COMMENTO_BLOCCO:
            if (c == '*' && guarda(&l) == '/') {
                leggi(&l);
                stato = CODICE;
            }
            break;
        case CODICE:
            if (c == '"') {
                stato = STRINGA;
            } else if (c == '\'') {
                stato = CARATTERE;
            } else if (c == '/' && guarda(&l) == '/') {
                leggi(&l);
                stato = COMMENTO_RIGA;
            } else if (c == '/' && guarda(&l) == '*') {
                leggi(&l);
                stato = COMMENTO_BLOCCO;
            } else if (c == '(' || c == '[' || c == '{') {
                Segno aperta = { .c = (char)c, .riga = l.riga, .col = l.col };
                if (!stack_push(&s, aperta)) esito = SENZA_MEMORIA;
            } else if (c == ')' || c == ']' || c == '}') {
                Segno chiusa = { .c = (char)c, .riga = l.riga, .col = l.col };
                Segno aperta;
                if (!stack_pop(&s, &aperta)) {           /* niente da chiudere */
                    esito = CHIUSA_SENZA_APERTA;
                    e->dove = chiusa;
                } else if (chiusa_di(aperta.c) != c) {   /* chiude un'altra */
                    esito = CHIUSA_SBAGLIATA;
                    e->dove = chiusa;
                    e->aperta = aperta;
                }
            }
            break;
        }
    }

    Segno rimasta;
    if (esito == BILANCIATE && stack_pop(&s, &rimasta)) {    /* la cima: l'ultima aperta */
        esito = APERTA_MAI_CHIUSA;
        e->dove = rimasta;
    }
    e->tipo = esito;
    free(s.dati);
    return esito;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "uso: %s sorgente.c\n", argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[1], "r");
    if (f == NULL) {
        perror(argv[1]);
        return 2;
    }
    Errore e;
    Esito esito = bilanciate(f, &e);
    fclose(f);

    switch (esito) {
    case BILANCIATE:
        printf("%s: parentesi bilanciate\n", argv[1]);
        return 0;
    case CHIUSA_SENZA_APERTA:
        printf("%s:%zu:%zu: '%c' chiusa senza aperta\n",
               argv[1], e.dove.riga, e.dove.col, e.dove.c);
        return 1;
    case CHIUSA_SBAGLIATA:
        printf("%s:%zu:%zu: '%c' chiusa del tipo sbagliato: l'ultima aperta e' '%c' (riga %zu, colonna %zu)\n",
               argv[1], e.dove.riga, e.dove.col, e.dove.c,
               e.aperta.c, e.aperta.riga, e.aperta.col);
        return 1;
    case APERTA_MAI_CHIUSA:
        printf("%s:%zu:%zu: '%c' aperta mai chiusa\n",
               argv[1], e.dove.riga, e.dove.col, e.dove.c);
        return 1;
    case SENZA_MEMORIA:
        break;
    }
    fprintf(stderr, "memoria esaurita\n");
    return 2;
}
