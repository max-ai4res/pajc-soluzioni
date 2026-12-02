/*
 * Esercizio 3.8 - La calcolatrice a tabella
 *
 * rpn riscritta su double, con gli operatori in una tabella: ogni riga ha il
 * nome, il numero di operandi (uno o due) e il puntatore alla funzione che lo
 * calcola. Ci sono + - * /, neg, sqrt e pow. Il programma valuta le
 * espressioni che legge, una per riga, e per quelle non valide dice perche':
 * operando mancante, operatore sconosciuto, operandi avanzati.
 *
 *     3 4 + 2 *       = 14
 *     2 10 pow        = 1024
 *     3 +             : operando mancante per '+'
 *
 * Scelte: tutte le funzioni della tabella hanno la stessa firma,
 * double f(double a, double b); quelle a un operando ignorano b. Cosi' nella
 * tabella basta un solo tipo di puntatore, e il ciclo non ha uno switch: per
 * aggiungere un operatore si scrive una riga. Un elemento e' un numero se
 * strtod lo consuma tutto (quindi "-3" e' un numero e "-" un operatore);
 * altrimenti si cerca nella tabella. Lo stack e' un array che cresce, liberato
 * a ogni uscita di rpn. Ai tre motivi dell'enunciato ne aggiungiamo due:
 * l'espressione vuota e il risultato non definito (4 0 /, -1 sqrt), che con i
 * double non si puo' riconoscere guardando il solo divisore.
 *
 * Errore tipico evitato: il primo valore tolto dallo stack e' il SECONDO
 * operando. Si toglie prima b e poi a, e si chiama f(a, b): "2 10 pow" da'
 * 1024 e non 100, "7 2 -" da' 5 e non -5. Le prove con la sola somma non se
 * ne accorgono.
 */
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- lo stack di double, su array che cresce ---- */

typedef struct {
    double *dati;
    size_t n, cap;               /* n: quanti sono, e la prima cella libera */
} Stack;

static bool stack_push(Stack *s, double x) {
    if (s->n == s->cap) {
        size_t cap = s->cap == 0 ? 8 : s->cap * 2;
        double *dati = realloc(s->dati, cap * sizeof *dati);
        if (dati == NULL) return false;
        s->dati = dati;
        s->cap = cap;
    }
    s->dati[s->n++] = x;
    return true;
}

static bool stack_pop(Stack *s, double *x) {
    if (s->n == 0) return false;
    *x = s->dati[--s->n];
    return true;
}

/* ---- la tabella degli operatori ---- */

typedef double (*Calcolo)(double a, double b);

typedef struct {
    const char *nome;
    int operandi;                /* 1 o 2 */
    Calcolo calcola;             /* con un operando solo, b non si guarda */
} Operatore;

static double op_somma(double a, double b)    { return a + b; }
static double op_meno(double a, double b)     { return a - b; }
static double op_per(double a, double b)      { return a * b; }
static double op_diviso(double a, double b)   { return a / b; }
static double op_potenza(double a, double b)  { return pow(a, b); }
static double op_neg(double a, double b)      { (void)b; return -a; }
static double op_radice(double a, double b)   { (void)b; return sqrt(a); }

static const Operatore OPERATORI[] = {
    { "+",    2, op_somma   },
    { "-",    2, op_meno    },
    { "*",    2, op_per     },
    { "/",    2, op_diviso  },
    { "pow",  2, op_potenza },
    { "neg",  1, op_neg     },
    { "sqrt", 1, op_radice  },
};
#define N_OPERATORI (sizeof OPERATORI / sizeof OPERATORI[0])

static const Operatore *cerca_operatore(const char *nome) {
    for (size_t i = 0; i < N_OPERATORI; i++)
        if (strcmp(OPERATORI[i].nome, nome) == 0) return &OPERATORI[i];
    return NULL;
}

/* ---- la valutazione ---- */

typedef enum {
    RPN_OK,
    RPN_VUOTA,                   /* nessun elemento */
    RPN_MANCA_OPERANDO,          /* un operatore non trova i suoi operandi */
    RPN_SCONOSCIUTO,             /* ne' un numero ne' un nome della tabella */
    RPN_AVANZANO,                /* alla fine resta piu' di un valore */
    RPN_NON_DEFINITO,            /* divisione per zero, radice di un negativo */
    RPN_MEMORIA
} EsitoRpn;

#define DOVE_MAX 32

/* Un elemento dell'espressione: un numero va sullo stack, un operatore toglie
 * i suoi operandi e rimette il risultato. */
static EsitoRpn applica(Stack *s, const char *elemento) {
    char *fine;
    double x = strtod(elemento, &fine);
    if (fine != elemento && *fine == '\0' && isfinite(x))    /* e' tutto un numero */
        return stack_push(s, x) ? RPN_OK : RPN_MEMORIA;

    const Operatore *op = cerca_operatore(elemento);
    if (op == NULL) return RPN_SCONOSCIUTO;

    double a, b = 0;
    if (op->operandi == 2 && !stack_pop(s, &b)) return RPN_MANCA_OPERANDO;   /* prima il secondo */
    if (!stack_pop(s, &a)) return RPN_MANCA_OPERANDO;                        /* poi il primo */
    double r = op->calcola(a, b);
    if (!isfinite(r)) return RPN_NON_DEFINITO;
    return stack_push(s, r) ? RPN_OK : RPN_MEMORIA;
}

/* Valuta l'espressione (che viene spezzata sul posto: e' di chi chiama, e
 * dopo la chiamata non e' piu' intera). Il valore va in *risultato. In caso
 * di errore su un elemento lo copia in dove, se dove non e' NULL. */
EsitoRpn rpn(char *espressione, double *risultato, char dove[DOVE_MAX]) {
    Stack s = { .dati = NULL, .n = 0, .cap = 0 };
    EsitoRpn esito = RPN_OK;

    for (char *t = strtok(espressione, " \t\r"); t != NULL; t = strtok(NULL, " \t\r")) {
        esito = applica(&s, t);
        if (esito != RPN_OK) {
            if (dove != NULL) snprintf(dove, DOVE_MAX, "%s", t);
            break;
        }
    }
    if (esito == RPN_OK) {
        if (!stack_pop(&s, risultato)) esito = RPN_VUOTA;
        else if (s.n != 0) esito = RPN_AVANZANO;     /* deve restarne uno solo */
    }
    free(s.dati);
    return esito;
}

int main(void) {
    char riga[256];
    while (fgets(riga, sizeof riga, stdin) != NULL) {
        riga[strcspn(riga, "\n")] = '\0';
        if (riga[strspn(riga, " \t\r")] == '\0') continue;       /* riga vuota */

        char testo[sizeof riga];                     /* rpn spezza la sua copia */
        snprintf(testo, sizeof testo, "%s", riga);
        char dove[DOVE_MAX] = "";
        double r;
        switch (rpn(testo, &r, dove)) {
        case RPN_OK:
            printf("%-20s = %.10g\n", riga, r);
            break;
        case RPN_VUOTA:
            printf("%-20s : espressione vuota\n", riga);
            break;
        case RPN_MANCA_OPERANDO:
            printf("%-20s : operando mancante per '%s'\n", riga, dove);
            break;
        case RPN_SCONOSCIUTO:
            printf("%-20s : operatore sconosciuto '%s'\n", riga, dove);
            break;
        case RPN_AVANZANO:
            printf("%-20s : operandi avanzati (manca un operatore)\n", riga);
            break;
        case RPN_NON_DEFINITO:
            printf("%-20s : risultato non definito per '%s'\n", riga, dove);
            break;
        case RPN_MEMORIA:
            fprintf(stderr, "memoria esaurita\n");
            return 1;
        }
    }
    return 0;
}
