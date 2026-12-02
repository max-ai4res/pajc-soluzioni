/*
 * Esercizio 11.4 - L'indice analitico
 *
 * Dato un file di testo, il programma ne scrive l'indice in un secondo file:
 * le parole in ordine alfabetico, ciascuna con i numeri delle righe in cui
 * compare, senza ripetizioni e in ordine crescente. Una voce per riga:
 *
 *     ./bin/e04 e04_testo.txt e04_indice.txt
 *
 *     anello: 5, 6, 8, 9
 *     lista: 1, 2, 7, 9
 *
 * Le parole piu' corte di quattro lettere si ignorano; maiuscole e minuscole
 * non si distinguono (l'indice e' tutto in minuscolo).
 *
 * Idea: il modulo e04_indice (tipo opaco, prove in e04_test) e' una lista
 * ordinata di voci, e ogni voce contiene la parola e la lista dei suoi numeri
 * di riga. Per trovare la voce, o il punto in cui inserirla, si avanza con
 * pp, l'indirizzo di un collegamento: lo stesso ciclo serve la lista vuota,
 * l'inserimento in testa, in mezzo e in coda, senza casi speciali. Il main
 * legge il testo, lo spezza in parole e le consegna al modulo una alla volta
 * con il numero della riga.
 *
 * Scelte:
 *   - una parola e' una sequenza di lettere secondo isalpha: nella
 *     localizzazione "C" sono le lettere ASCII, quindi cifre, punteggiatura,
 *     apostrofi e trattini separano ("dell'anello" sono due parole, e la
 *     prima e' di quattro lettere). Un testo con lettere accentate in UTF-8
 *     verrebbe spezzato sugli accenti: il testo di prova non ne ha;
 *   - il testo si legge un carattere alla volta, in una variabile int, e la
 *     parola cresce in un buffer che raddoppia: cosi' non c'e' un limite ne'
 *     alla lunghezza delle righe ne' a quella delle parole, e nessuna parola
 *     viene tagliata sul bordo di un buffer. Il numero di riga avanza a ogni
 *     '\n'; l'ultima riga conta anche se non finisce con l'a capo;
 *   - le minuscole le fa il main, prima di consegnare la parola: il modulo
 *     confronta con strcmp e non sa niente di maiuscole;
 *   - l'indice si scrive con la ricetta del file provvisorio: tutto in
 *     "<file>.tmp", ogni fprintf e la fclose controllate, e solo se e' andato
 *     tutto bene rename sul file vero; altrimenti remove del provvisorio. Un
 *     indice a meta' non compare mai con il nome definitivo;
 *   - il secondo file non puo' essere il primo: verrebbe svuotato prima di
 *     essere letto.
 *
 * Errore tipico evitato: la stessa riga due volte. Una parola che compare
 * tre volte nella riga 12 da' un solo 12. Le righe di una parola arrivano in
 * ordine crescente, quindi basta confrontare con l'ULTIMO numero inserito; e
 * per non percorrere la lista delle righe a ogni parola, ogni voce tiene un
 * puntatore al suo ultimo nodo: il confronto e l'aggiunta in fondo costano
 * una costante. (Per vederlo: nel testo di prova "lista" compare tre volte
 * nella riga 2 e "anello" due volte nella 6.)
 *
 * Codice d'uscita: 0 se tutto e' andato bene; 1 se un file non si legge o non
 * si scrive, o manca la memoria; 2 per l'uso sbagliato.
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "e04_indice.h"

#define LETTERE_MIN 4            /* le parole piu' corte si ignorano */

/* una parola in costruzione: un buffer che cresce per raddoppio */
typedef struct {
    char *lettere;
    size_t n, cap;
} Parola;

/* aggiunge una lettera, lasciando sempre posto per il terminatore */
static bool parola_aggiungi(Parola *p, char lettera) {
    if (p->n + 1 >= p->cap) {
        size_t cap = p->cap == 0 ? 16 : p->cap * 2;
        char *lettere = realloc(p->lettere, cap);
        if (lettere == NULL) return false;
        p->lettere = lettere;
        p->cap = cap;
    }
    p->lettere[p->n++] = lettera;
    return true;
}

/* Legge il testo e riempie l'indice. false se manca la memoria o la lettura
 * fallisce (lo dice ferror). */
static bool indicizza(FILE *f, Indice *ix) {
    Parola p = { .lettere = NULL, .n = 0, .cap = 0 };
    size_t riga = 1;
    bool ok = true;
    int c;                                       /* int: deve contenere anche EOF */
    do {
        c = fgetc(f);
        if (c != EOF && isalpha(c)) {            /* la parola continua */
            ok = parola_aggiungi(&p, (char)tolower(c));
        } else {                                 /* un separatore, o la fine */
            if (p.n >= LETTERE_MIN) {
                p.lettere[p.n] = '\0';
                ok = indice_aggiungi(ix, p.lettere, riga);
            }
            p.n = 0;                             /* il buffer si riusa */
            if (c == '\n') riga++;
        }
    } while (ok && c != EOF);
    free(p.lettere);
    return ok && !ferror(f);
}

/* scrive l'indice in un file provvisorio e solo alla fine lo mette al posto
 * di quello vero */
static bool salva(const Indice *ix, const char *percorso) {
    char provvisorio[1024];
    int n = snprintf(provvisorio, sizeof provvisorio, "%s.tmp", percorso);
    if (n < 0 || (size_t)n >= sizeof provvisorio) {
        fprintf(stderr, "%s: nome troppo lungo\n", percorso);
        return false;
    }
    FILE *f = fopen(provvisorio, "w");
    if (f == NULL) {
        perror(provvisorio);
        return false;
    }
    bool ok = indice_scrivi(ix, f);
    if (fclose(f) != 0) ok = false;              /* l'ultima scrittura e' qui */
    if (ok && rename(provvisorio, percorso) != 0) ok = false;
    if (!ok) {
        perror(provvisorio);
        remove(provvisorio);                     /* il file vero, se c'era, e' intatto */
    }
    return ok;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "uso: %s testo.txt indice.txt\n", argv[0]);
        return 2;
    }
    if (strcmp(argv[1], argv[2]) == 0) {
        fprintf(stderr, "l'indice non puo' essere scritto sopra il testo\n");
        return 2;
    }

    FILE *testo = fopen(argv[1], "r");
    if (testo == NULL) {
        perror(argv[1]);
        return 1;
    }
    Indice *ix = indice_new();
    bool ok = ix != NULL && indicizza(testo, ix);
    if (!ok) {
        if (ferror(testo)) perror(argv[1]);
        else fprintf(stderr, "memoria esaurita\n");
    }
    fclose(testo);                               /* letto: non serve piu' */

    if (ok) {
        ok = salva(ix, argv[2]);
        if (ok) printf("%zu voci scritte in %s\n", indice_voci(ix), argv[2]);
        else fprintf(stderr, "%s: indice non scritto\n", argv[2]);
    }
    indice_free(ix);                             /* accetta NULL */
    return ok ? 0 : 1;
}
