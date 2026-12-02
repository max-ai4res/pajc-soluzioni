/*
 * Esercizio 3.6 - Le parole al contrario
 *
 * Uno stack di stringhe su array che cresce (Pila), con pila_push, pila_pop e
 * pila_free. Il programma legge righe dallo standard input e stampa ciascuna
 * con le parole in ordine inverso: "ci vediamo dopo" diventa "dopo vediamo ci".
 *
 * Idea: le parole della riga si mettono sullo stack una dopo l'altra, poi si
 * tolgono finche' ce n'e': lo stack le restituisce rovesciate.
 *
 * Scelte: il possesso e' scritto nei commenti delle funzioni. pila_push fa una
 * copia della stringa, e la copia e' dello stack; pila_pop la consegna a chi
 * chiama, che da quel momento deve liberarla; pila_free libera quelle rimaste.
 * La riga si legge in un buffer che cresce (leggi_riga), cosi' non c'e' una
 * lunghezza massima; il buffer e' uno solo, riusato per tutte le righe.
 *
 * Errore tipico evitato: strtok restituisce puntatori DENTRO il buffer della
 * riga, che alla lettura successiva viene sovrascritto. Uno stack che conserva
 * quei puntatori funziona finche' si svuota prima di rileggere, e stampa parole
 * della riga sbagliata appena qualcosa resta sullo stack. Qui push copia sempre:
 * cio' che sta sullo stack non dipende piu' dal buffer.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char **dati;                 /* le stringhe: ciascuna e' dello stack */
    size_t n, cap;               /* n: quante sono, e la prima cella libera */
} Pila;

/* Mette sullo stack una COPIA di s: quella di chi chiama resta sua.
 * false se manca la memoria (lo stack non cambia). */
bool pila_push(Pila *p, const char *s) {
    if (p->n == p->cap) {
        size_t cap = p->cap == 0 ? 4 : p->cap * 2;
        char **dati = realloc(p->dati, cap * sizeof *dati);
        if (dati == NULL) return false;
        p->dati = dati;
        p->cap = cap;
    }
    size_t lung = strlen(s) + 1;
    char *copia = malloc(lung);
    if (copia == NULL) return false;
    memcpy(copia, s, lung);
    p->dati[p->n++] = copia;
    return true;
}

/* Toglie la stringa in cima e la consegna in *s: da qui e' di chi chiama, che
 * deve liberarla con free. false se lo stack e' vuoto. */
bool pila_pop(Pila *p, char **s) {
    if (p->n == 0) return false;
    *s = p->dati[--p->n];
    return true;
}

/* Libera le stringhe rimaste e l'array. Lo stack torna vuoto e riusabile. */
void pila_free(Pila *p) {
    while (p->n > 0) free(p->dati[--p->n]);
    free(p->dati);
    *p = (Pila){ .dati = NULL, .n = 0, .cap = 0 };
}

/* Legge una riga in *buf, che cresce quanto serve (e' di chi chiama), senza
 * l'a capo. false a fine input, o se manca la memoria. */
static bool leggi_riga(FILE *f, char **buf, size_t *cap) {
    size_t n = 0;
    int c;                                   /* int, non char: EOF non e' un carattere */
    while ((c = fgetc(f)) != EOF && c != '\n') {
        if (n + 1 >= *cap) {
            size_t nuova = *cap == 0 ? 64 : *cap * 2;
            char *b = realloc(*buf, nuova);
            if (b == NULL) return false;
            *buf = b;
            *cap = nuova;
        }
        (*buf)[n++] = (char)c;
    }
    if (c == EOF && n == 0) return false;
    if (*buf == NULL) {                      /* prima riga, ed e' vuota */
        *buf = malloc(64);
        if (*buf == NULL) return false;
        *cap = 64;
    }
    (*buf)[n] = '\0';
    return true;
}

int main(void) {
    Pila parole = { .dati = NULL, .n = 0, .cap = 0 };
    char *riga = NULL;
    size_t cap = 0;
    int esito = 0;

    while (esito == 0 && leggi_riga(stdin, &riga, &cap)) {
        for (char *t = strtok(riga, " \t\r"); t != NULL; t = strtok(NULL, " \t\r")) {
            if (!pila_push(&parole, t)) {    /* t indica il buffer: push copia */
                fprintf(stderr, "memoria esaurita\n");
                esito = 1;
                break;
            }
        }
        if (esito != 0) break;
        char *parola;
        const char *separatore = "";
        while (pila_pop(&parole, &parola)) {
            printf("%s%s", separatore, parola);
            separatore = " ";
            free(parola);                    /* dopo pop la stringa e' nostra */
        }
        printf("\n");
    }

    pila_free(&parole);
    free(riga);
    return esito;
}
