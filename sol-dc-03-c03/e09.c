/*
 * Esercizio 3.9 - Da infissa a postfissa
 *
 * in_postfissa traduce un'espressione nella notazione consueta (quattro
 * operazioni, parentesi tonde, precedenze abituali) nella notazione polacca
 * inversa. Il programma legge un'espressione per riga, stampa la traduzione
 * e, valutandola con rpn, il risultato.
 *
 *     3 + 4 * 2       ->  3 4 2 * +       = 11
 *     (3 + 4) * 2     ->  3 4 + 2 *       = 14
 *     8 - 3 - 2       ->  8 3 - 2 -       = 3
 *
 * Idea: i numeri vanno subito in uscita, gli operatori aspettano su uno stack.
 * Quando arriva un operatore, prima di metterlo sullo stack si mandano in
 * uscita quelli in cima con precedenza maggiore O UGUALE. Una tonda aperta va
 * sullo stack e fa da fondo provvisorio; una chiusa manda in uscita tutto fino
 * alla sua aperta, che si butta. A fine espressione si svuota lo stack.
 *
 * Scelte: gli spazi sono facoltativi ("3+4*2" va bene). I numeri sono senza
 * segno, interi o con il punto, e passano in uscita come sono scritti; il meno
 * unario non c'e' ("-3" e' un operando mancante). Lo stack degli operatori e'
 * un array di char lungo quanto l'espressione: non puo' contenere piu'
 * operatori di quanti caratteri ha il testo, quindi non serve farlo crescere.
 * Per la stessa ragione l'uscita sta in 2 * lunghezza + 1 caratteri. Una
 * variabile dice se ci si aspetta un operando o un operatore: basta a
 * riconoscere "3 + * 4", "3 4" e "()" durante la traduzione, cosi' la
 * postfissa prodotta e' sempre ben formata e a rpn resta da segnalare solo la
 * divisione per zero. rpn lavora su double, con lo switch del capitolo.
 *
 * Errore tipico evitato: con il confronto stretto (precedenza maggiore, senza
 * "o uguale") 8 - 3 - 2 diventa 8 3 2 - -, che vale 7. Gli operatori della
 * stessa precedenza si eseguono da sinistra: quello in cima allo stack e'
 * arrivato prima e deve uscire prima. E' il >= nel ciclo di in_postfissa.
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    OK,
    MANCA_OPERANDO,              /* "3 +", "3 + * 4", "()", "-3" */
    MANCA_OPERATORE,             /* "3 4", "2 (3 + 4)" */
    APERTA_MAI_CHIUSA,           /* "(3 + 4" */
    CHIUSA_SENZA_APERTA,         /* "3 + 4)" */
    CARATTERE_IGNOTO,            /* "3 $ 4" */
    NUMERO_SBAGLIATO,            /* "1.2.3", un punto da solo */
    DIVISIONE_PER_ZERO,          /* solo da rpn */
    SENZA_MEMORIA
} Esito;

static int precedenza(char op) {
    return op == '*' || op == '/' ? 2 : 1;       /* + e - valgono 1 */
}

static bool e_operatore(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/';
}

/* Traduce infissa in notazione polacca inversa. La traduzione va in
 * *postfissa, una stringa allocata qui che diventa di chi chiama (free); gli
 * elementi sono separati da uno spazio. In caso di errore *postfissa e' NULL
 * e non c'e' niente da liberare. */
Esito in_postfissa(const char *infissa, char **postfissa) {
    size_t lung = strlen(infissa);
    char *uscita = malloc(2 * lung + 1);
    char *stack = malloc(lung + 1);              /* operatori e tonde aperte */
    size_t n = 0;                                /* quanti sono sullo stack */
    size_t u = 0;                                /* quanti caratteri in uscita */
    bool attendo_operando = true;
    Esito esito = uscita == NULL || stack == NULL ? SENZA_MEMORIA : OK;

    *postfissa = NULL;
    for (const char *p = infissa; esito == OK && *p != '\0'; ) {
        char c = *p;
        if (isspace((unsigned char)c)) {
            p++;
        } else if (isdigit((unsigned char)c) || c == '.') {
            if (!attendo_operando) { esito = MANCA_OPERATORE; break; }
            size_t cifre = 0, punti = 0;
            while (isdigit((unsigned char)*p) || *p == '.') {
                if (*p == '.') punti++; else cifre++;
                uscita[u++] = *p++;              /* il numero va subito in uscita */
            }
            if (cifre == 0 || punti > 1) { esito = NUMERO_SBAGLIATO; break; }
            uscita[u++] = ' ';
            attendo_operando = false;
        } else if (e_operatore(c)) {
            if (attendo_operando) { esito = MANCA_OPERANDO; break; }
            /* escono quelli in cima con precedenza maggiore O UGUALE */
            while (n > 0 && stack[n - 1] != '('
                   && precedenza(stack[n - 1]) >= precedenza(c)) {
                uscita[u++] = stack[--n];
                uscita[u++] = ' ';
            }
            stack[n++] = c;
            attendo_operando = true;
            p++;
        } else if (c == '(') {
            if (!attendo_operando) { esito = MANCA_OPERATORE; break; }
            stack[n++] = c;
            p++;
        } else if (c == ')') {
            if (attendo_operando) { esito = MANCA_OPERANDO; break; }
            while (n > 0 && stack[n - 1] != '(') {
                uscita[u++] = stack[--n];
                uscita[u++] = ' ';
            }
            if (n == 0) { esito = CHIUSA_SENZA_APERTA; break; }
            n--;                                 /* la tonda aperta si butta */
            p++;
        } else {
            esito = CARATTERE_IGNOTO;
        }
    }

    if (esito == OK && attendo_operando) esito = MANCA_OPERANDO;
    while (esito == OK && n > 0) {               /* gli operatori rimasti */
        if (stack[n - 1] == '(') { esito = APERTA_MAI_CHIUSA; break; }
        uscita[u++] = stack[--n];
        uscita[u++] = ' ';
    }

    free(stack);
    if (esito != OK) {
        free(uscita);
        return esito;
    }
    uscita[u > 0 ? u - 1 : 0] = '\0';            /* via l'ultimo spazio */
    *postfissa = uscita;
    return OK;
}

/* Valuta un'espressione postfissa con gli elementi separati da spazi, come
 * quelle prodotte da in_postfissa. Non modifica l'espressione. */
Esito rpn(const char *postfissa, double *risultato) {
    /* i valori sullo stack non superano il numero degli elementi */
    double *stack = malloc((strlen(postfissa) / 2 + 1) * sizeof *stack);
    size_t n = 0;
    Esito esito = stack == NULL ? SENZA_MEMORIA : OK;

    for (const char *p = postfissa; esito == OK && *p != '\0'; ) {
        if (*p == ' ') {
            p++;
        } else if (isdigit((unsigned char)*p) || *p == '.') {
            char *fine;
            stack[n++] = strtod(p, &fine);
            if (fine == p) esito = NUMERO_SBAGLIATO;     /* un punto da solo */
            p = fine;
        } else {
            if (n < 2) { esito = MANCA_OPERANDO; break; }
            double b = stack[--n];               /* il primo tolto e' il secondo operando */
            double a = stack[--n];
            switch (*p++) {
            case '+': stack[n++] = a + b; break;
            case '-': stack[n++] = a - b; break;
            case '*': stack[n++] = a * b; break;
            case '/': if (b == 0) esito = DIVISIONE_PER_ZERO;
                      else stack[n++] = a / b;
                      break;
            default:  esito = CARATTERE_IGNOTO; break;
            }
        }
    }
    if (esito == OK && n != 1) esito = n == 0 ? MANCA_OPERANDO : MANCA_OPERATORE;
    if (esito == OK) *risultato = stack[0];
    free(stack);
    return esito;
}

static const char *messaggio(Esito e) {
    switch (e) {
    case OK:                  return "va bene";
    case MANCA_OPERANDO:      return "manca un operando";
    case MANCA_OPERATORE:     return "manca un operatore";
    case APERTA_MAI_CHIUSA:   return "tonda aperta mai chiusa";
    case CHIUSA_SENZA_APERTA: return "tonda chiusa senza aperta";
    case CARATTERE_IGNOTO:    return "carattere non riconosciuto";
    case NUMERO_SBAGLIATO:    return "numero scritto male";
    case DIVISIONE_PER_ZERO:  return "divisione per zero";
    case SENZA_MEMORIA:       return "memoria esaurita";
    }
    return "?";
}

int main(void) {
    char riga[256];
    while (fgets(riga, sizeof riga, stdin) != NULL) {
        riga[strcspn(riga, "\r\n")] = '\0';
        if (riga[strspn(riga, " \t")] == '\0') continue;         /* riga vuota */

        char *postfissa;
        Esito esito = in_postfissa(riga, &postfissa);
        if (esito != OK) {
            printf("%-16s : %s\n", riga, messaggio(esito));
            continue;
        }
        double r;
        esito = rpn(postfissa, &r);
        if (esito == OK) printf("%-16s ->  %-16s = %.10g\n", riga, postfissa, r);
        else printf("%-16s ->  %-16s : %s\n", riga, postfissa, messaggio(esito));
        free(postfissa);                         /* la traduzione e' nostra */
    }
    return 0;
}
