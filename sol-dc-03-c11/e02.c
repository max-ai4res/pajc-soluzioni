/*
 * Esercizio 11.2 - Il navigatore
 *
 * La cronologia di un navigatore web, con i tasti indietro e avanti. I
 * comandi arrivano dallo standard input, uno per riga:
 *
 *     vai indirizzo    visita una pagina nuova
 *     indietro         torna alla pagina precedente
 *     avanti           rifa' un passo annullato
 *     dove             stampa la pagina corrente
 *     storia           stampa tutta la cronologia; '>' segna la pagina corrente
 *
 *     printf 'vai unibs.it\nvai pajc.it\nindietro\nstoria\n' | ./bin/e02
 *
 * Idea: due stack di stringhe (il modulo e02_stack, tipo opaco, prove in
 * e02_test). Lo stack "indietro" contiene le pagine visitate fino a quella
 * corrente, che e' la sua cima; lo stack "avanti" contiene le pagine da cui
 * si e' tornati indietro, la piu' vicina in cima. Tornare indietro sposta la
 * cima del primo sul secondo, andare avanti fa il contrario: una pop e una
 * push, costo costante. La cronologia completa e' il primo stack dal fondo
 * alla cima seguito dal secondo dalla cima al fondo.
 *
 * Scelte:
 *   - gli indirizzi stanno sullo heap e hanno un solo proprietario alla
 *     volta: la riga letta e' del main, la copia dell'indirizzo passa allo
 *     stack con la push, e nello spostamento da uno stack all'altro passa di
 *     mano il puntatore, senza copiare niente;
 *   - le righe si leggono con fgets in un buffer che cresce per raddoppio:
 *     un indirizzo puo' essere lungo quanto vuole (strdup e getline non sono
 *     C17, e qui non servono);
 *   - un indirizzo e' una parola sola, senza spazi: "vai a b" e' un errore
 *     d'uso, non una pagina che si chiama "a b";
 *   - indietro sulla prima pagina (o senza pagine) e avanti senza niente
 *     davanti non sono errori del programma: lo dicono e non cambiano nulla;
 *   - nello spostamento la push sul secondo stack puo' fallire per mancanza
 *     di memoria, quando la pagina e' gia' stata tolta dal primo: allora la
 *     si rimette dov'era (il contratto garantisce che quella push riesce) e
 *     la cronologia resta intatta.
 *
 * Errore tipico evitato: le pagine "avanti" dimenticate. Visitare una pagina
 * nuova cancella cio' che stava avanti, e quelle stringhe vanno LIBERATE una
 * per una: lo fa stack_svuota, che e' un'operazione del modulo proprio
 * perche' da fuori l'unico modo sarebbe "azzerare il contatore", cioe'
 * perderle tutte. Si vede solo con uno strumento:
 *     leaks --atExit -- ./bin/e02 < comandi.txt        (macOS)
 *     valgrind --leak-check=full ./bin/e02 < comandi.txt   (Linux)
 *
 * Codice d'uscita: 0; 1 se manca la memoria.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "e02_stack.h"

/* Legge una riga intera, lunga quanto serve, senza l'a capo. La stringa e'
 * sullo heap ed e' del chiamante. 1: letta; 0: fine dell'ingresso; -1: manca
 * la memoria. */
static int leggi_riga(FILE *f, char **riga) {
    size_t cap = 64, lung = 0;
    char *buf = malloc(cap);
    if (buf == NULL) return -1;
    buf[0] = '\0';
    while (fgets(buf + lung, (int)(cap - lung), f) != NULL) {
        lung += strlen(buf + lung);
        if (lung > 0 && buf[lung - 1] == '\n') {     /* la riga e' finita */
            buf[lung - 1] = '\0';
            *riga = buf;
            return 1;
        }
        if (lung + 1 == cap) {                       /* buffer pieno: la riga continua */
            char *piu = realloc(buf, cap * 2);
            if (piu == NULL) { free(buf); return -1; }
            buf = piu;
            cap *= 2;
        }
    }
    if (lung == 0) { free(buf); return 0; }          /* niente da leggere */
    *riga = buf;                                     /* l'ultima riga, senza a capo */
    return 1;
}

/* una copia sullo heap, del chiamante; NULL se manca la memoria */
static char *copia(const char *s) {
    char *c = malloc(strlen(s) + 1);
    if (c != NULL) strcpy(c, s);
    return c;
}

/* Sposta la cima di "da" in cima ad "a". false se manca la memoria: allora
 * non e' cambiato niente. "da" non deve essere vuoto. */
static bool sposta(Stack *da, Stack *a) {
    char *pagina = stack_pop(da);
    if (stack_push(a, pagina)) return true;
    stack_push(da, pagina);      /* di nuovo dov'era: dopo una pop riesce sempre */
    return false;
}

/* false se manca la memoria: la cronologia resta com'era */
static bool cmd_vai(Stack *indietro, Stack *avanti, const char *indirizzo) {
    char *pagina = copia(indirizzo);
    if (pagina == NULL) return false;
    if (!stack_push(indietro, pagina)) {
        free(pagina);                            /* rifiutata: e' ancora nostra */
        return false;
    }
    stack_svuota(avanti);        /* le pagine "avanti" non esistono piu': liberate */
    printf("pagina: %s\n", indirizzo);
    return true;
}

static void cmd_storia(const Stack *indietro, const Stack *avanti) {
    size_t n = stack_quanti(indietro), m = stack_quanti(avanti);
    if (n == 0) {
        printf("la cronologia e' vuota\n");
        return;
    }
    for (size_t i = 0; i < n; i++)               /* dalla piu' vecchia alla corrente */
        printf("%c %s\n", i + 1 == n ? '>' : ' ', stack_prendi(indietro, i));
    for (size_t i = m; i > 0; i--)               /* poi le "avanti", dalla piu' vicina */
        printf("  %s\n", stack_prendi(avanti, i - 1));
}

/* Esegue una riga di comando (la modifica: strtok). false se manca la memoria. */
static bool esegui(Stack *indietro, Stack *avanti, char *riga) {
    const char *spazi = " \t\r";
    const char *comando = strtok(riga, spazi);
    const char *indirizzo = strtok(NULL, spazi);
    const char *altro = strtok(NULL, spazi);
    if (comando == NULL) return true;            /* riga vuota */

    if (strcmp(comando, "vai") == 0) {
        if (indirizzo == NULL || altro != NULL) {
            fprintf(stderr, "uso: vai indirizzo   (una parola sola)\n");
            return true;
        }
        return cmd_vai(indietro, avanti, indirizzo);
    }
    if (indirizzo != NULL) {
        fprintf(stderr, "%s: non vuole argomenti\n", comando);
    } else if (strcmp(comando, "indietro") == 0) {
        if (stack_quanti(indietro) < 2) {        /* la corrente resta sempre li' */
            printf("non c'e' una pagina precedente\n");
        } else {
            if (!sposta(indietro, avanti)) return false;
            printf("pagina: %s\n", stack_top(indietro));
        }
    } else if (strcmp(comando, "avanti") == 0) {
        if (stack_quanti(avanti) == 0) {
            printf("non c'e' una pagina successiva\n");
        } else {
            if (!sposta(avanti, indietro)) return false;
            printf("pagina: %s\n", stack_top(indietro));
        }
    } else if (strcmp(comando, "dove") == 0) {
        const char *corrente = stack_top(indietro);
        if (corrente == NULL) printf("nessuna pagina\n");
        else printf("pagina: %s\n", corrente);
    } else if (strcmp(comando, "storia") == 0) {
        cmd_storia(indietro, avanti);
    } else {
        fprintf(stderr, "%s: comando sconosciuto (vai, indietro, avanti, dove, storia)\n",
                comando);
    }
    return true;
}

int main(void) {
    Stack *indietro = stack_new();   /* le pagine visitate; in cima la corrente */
    Stack *avanti = stack_new();     /* quelle da cui si e' tornati indietro */
    bool memoria = indietro != NULL && avanti != NULL;

    char *riga = NULL;
    int letta = 0;
    while (memoria && (letta = leggi_riga(stdin, &riga)) == 1) {
        memoria = esegui(indietro, avanti, riga);
        free(riga);                              /* la riga e' nostra: gli stack hanno copie */
    }
    if (letta < 0) memoria = false;
    if (!memoria) fprintf(stderr, "memoria esaurita\n");

    stack_free(indietro);            /* liberano anche le pagine rimaste */
    stack_free(avanti);
    return memoria ? 0 : 1;
}
