/*
 * Esercizio 5.9 - La rubrica in ordine
 *
 * Una rubrica tenuta in ordine alfabetico su una lista concatenata. Il modulo
 * e' in tre file: il contratto (e09_rubrica.h, tipo opaco), le prove
 * (e09_test.c, `make test`) e l'implementazione (e09_rubrica.c). Questo main
 * esegue i comandi letti dallo standard input, uno per riga:
 *
 *     + nome numero     aggiunge, o sostituisce il numero se il nome c'e' gia'
 *     - nome            toglie
 *     ? nome            cerca
 *     elenco            tutte le voci, in ordine alfabetico
 *
 *     printf '+ Nami 030 333\n+ Greta 030 444\nelenco\n' | ./bin/e09
 *
 * Scelte. Chi usa il modulo non vede nodi ne' doppi puntatori: il Nodo ** e'
 * dentro il sorgente, in una sola funzione, posto(), che restituisce il
 * collegamento in cui il nome sta (se c'e') o va inserito (se non c'e').
 * Aggiungere e togliere partono tutti e due da li', e nessuno dei due ha un
 * caso per il primo nodo. L'ordine non distingue maiuscole e minuscole (con
 * strcmp "Max" verrebbe prima di "greta", che alfabetico non e'), ma "Greta" e
 * "greta" restano due voci. La rubrica tiene copie delle stringhe: il main le
 * passa i pezzi del suo buffer di riga, che al giro dopo viene riscritto.
 * rubrica_cerca restituisce il numero come const char *, che resta della
 * rubrica; l'elenco si fa con una callback e un contesto, qui un contatore
 * per numerare le righe. Nei comandi il nome e' una parola sola e il numero e'
 * il resto della riga, cosi' puo' contenere spazi ("030 123 456").
 *
 * Errore tipico evitato: liberare il nodo e non i suoi testi. Una voce sono
 * tre blocchi (nodo, nome, numero), e free(nodo) da solo ne perde due. Nel
 * modulo c'e' una funzione sola, nodo_libera, chiamata da ogni punto in cui
 * un nodo sparisce: rubrica_togli, rubrica_free e nodo_new quando resta a
 * meta'. Il quarto punto e' la sostituzione: il numero vecchio e' un blocco a
 * se' e va liberato, DOPO aver ottenuto la copia del nuovo (se la memoria
 * manca la voce resta com'era).
 */
#include <stdio.h>
#include <string.h>

#include "e09_rubrica.h"

#define SPAZI " \t\r\n"

/* la callback dell'elenco: ctx e' un contatore delle righe stampate */
static void stampa_voce(const char *nome, const char *numero, void *ctx) {
    size_t *riga = ctx;
    printf("%3zu. %-12s %s\n", ++*riga, nome, numero);
}

/* Toglie gli spazi in fondo a s, sul posto. */
static void taglia_fondo(char *s) {
    size_t n = strlen(s);
    while (n > 0 && strchr(SPAZI, s[n - 1]) != NULL) s[--n] = '\0';
}

int main(void) {
    Rubrica *rubrica = rubrica_new();
    if (rubrica == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 1;
    }

    char riga[256];
    while (fgets(riga, sizeof riga, stdin) != NULL) {
        taglia_fondo(riga);
        char *comando = riga + strspn(riga, SPAZI);
        if (*comando == '\0') continue;                      /* riga vuota */

        /* comando, nome, e il resto: tre pezzi dello stesso buffer */
        char *nome = comando + strcspn(comando, SPAZI);
        if (*nome != '\0') *nome++ = '\0';
        nome += strspn(nome, SPAZI);
        char *numero = nome + strcspn(nome, SPAZI);
        if (*numero != '\0') *numero++ = '\0';
        numero += strspn(numero, SPAZI);

        if (strcmp(comando, "elenco") == 0 && *nome == '\0') {
            size_t righe = 0;
            rubrica_per_ognuno(rubrica, stampa_voce, &righe);
            printf("voci: %zu\n", rubrica_quanti(rubrica));
        } else if (strcmp(comando, "+") == 0 && *nome != '\0' && *numero != '\0') {
            bool nuovo = rubrica_cerca(rubrica, nome) == NULL;
            if (!rubrica_aggiungi(rubrica, nome, numero)) {
                fprintf(stderr, "memoria esaurita\n");
                rubrica_free(rubrica);
                return 1;
            }
            printf("%s %s: %s\n", nuovo ? "aggiunto" : "sostituito", nome, numero);
        } else if (strcmp(comando, "-") == 0 && *nome != '\0' && *numero == '\0') {
            if (rubrica_togli(rubrica, nome)) printf("tolto %s\n", nome);
            else printf("%s non c'e'\n", nome);
        } else if (strcmp(comando, "?") == 0 && *nome != '\0' && *numero == '\0') {
            const char *trovato = rubrica_cerca(rubrica, nome);
            if (trovato != NULL) printf("%s: %s\n", nome, trovato);
            else printf("%s non c'e'\n", nome);
        } else {
            printf("comandi: + nome numero | - nome | ? nome | elenco\n");
        }
    }

    rubrica_free(rubrica);
    return 0;
}
