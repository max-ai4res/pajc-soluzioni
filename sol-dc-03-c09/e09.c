/*
 * Esercizio 9.9 - I punteggi
 *
 * Il primo file contiene righe "nome;punti", con lo stesso nome ripetuto piu'
 * volte. Il programma stampa, per ogni nome, quante partite ha giocato, il
 * totale e il punteggio migliore, in ordine di totale decrescente, e scrive lo
 * stesso elenco nel secondo file.
 *
 *     ./bin/e09 e09_punteggi.txt e09_classifica.txt
 *
 * Idea: i nomi non si conoscono in anticipo, quindi le statistiche stanno in
 * un array che cresce per raddoppio; ogni nome letto si cerca in sequenza
 * prima di aggiungerlo, e l'ordinamento si fa una volta sola alla fine, con
 * qsort. L'elenco e' scritto da una funzione che riceve un FILE *: la stessa
 * per lo schermo (stdout) e per il file.
 *
 * Scelte: una riga e' valida se ha un nome non vuoto di al piu' 31 caratteri
 * senza ';', un ';' e poi un intero e nient'altro. La riga si prende con
 * fgets e si divide con sscanf (larghezze scritte, valore di ritorno
 * guardato); i punti si convertono con strtol, che dice anche se dopo il
 * numero c'era altro o se il numero non stava in un long: "28abc", "trenta" e
 * il campo vuoto sono righe non valide, non zeri. Ogni riga non valida,
 * comprese quelle vuote e quelle piu' lunghe del buffer, viene riportata
 * sullo standard error con il suo numero e non entra nei conti. I punti
 * possono essere negativi. A parita' di totale l'ordine e' alfabetico, perche'
 * l'uscita non dipenda da come qsort tratta gli uguali; il comparatore usa i
 * confronti e non la sottrazione, che con numeri grandi darebbe overflow. La
 * fclose del file scritto e' controllata: e' li' che si scopre il disco pieno.
 * Codice d'uscita: 0, anche con righe scartate; 1 se un file non si apre, non
 * si legge o non si scrive, o se manca la memoria; 2 per l'uso sbagliato.
 *
 * Errore tipico evitato: il file di uscita uguale a quello d'ingresso. Aprire
 * l'uscita in "w" azzera il file all'istante: se fosse lo stesso che si sta
 * leggendo, i dati sarebbero persi prima di averli letti. Qui l'ingresso viene
 * letto tutto e chiuso PRIMA di aprire l'uscita: con due nomi uguali il
 * programma funziona, e al posto dei punteggi lascia la classifica calcolata
 * su tutti i punteggi. Per lo stesso motivo, se l'ingresso non si apre o non
 * si legge, l'uscita non viene nemmeno aperta.
 */
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOME_MAX  32
#define RIGA_MAX  128

typedef struct {
    char nome[NOME_MAX];
    size_t partite;
    long totale, migliore;
} Giocatore;

typedef struct {
    Giocatore *v;
    size_t n, cap;
} Classifica;

/* ---- la classifica ---- */

/* Conta una partita per quel nome, aggiungendolo se e' la prima. false se
 * manca la memoria. */
static bool classifica_registra(Classifica *k, const char *nome, long punti) {
    size_t i = 0;
    while (i < k->n && strcmp(k->v[i].nome, nome) != 0) i++;     /* sequenziale */
    if (i == k->n) {
        if (k->n == k->cap) {
            size_t cap = k->cap == 0 ? 8 : k->cap * 2;
            Giocatore *v = realloc(k->v, cap * sizeof *v);
            if (v == NULL) return false;
            k->v = v;
            k->cap = cap;
        }
        k->v[i] = (Giocatore){ .partite = 0, .totale = 0, .migliore = punti };
        strcpy(k->v[i].nome, nome);              /* nome ha al piu' 31 caratteri */
        k->n++;
    }
    Giocatore *g = &k->v[i];
    g->partite++;
    g->totale += punti;
    if (punti > g->migliore) g->migliore = punti;
    return true;
}

/* totale decrescente; a parita', nome crescente */
static int cmp_giocatori(const void *a, const void *b) {
    const Giocatore *x = a, *y = b;
    if (x->totale != y->totale) return (x->totale < y->totale) - (x->totale > y->totale);
    return strcmp(x->nome, y->nome);
}

/* false se una scrittura e' fallita */
static bool classifica_scrivi(const Classifica *k, FILE *f) {
    for (size_t i = 0; i < k->n; i++) {
        const Giocatore *g = &k->v[i];
        if (fprintf(f, "%-12s partite %3zu, totale %5ld, migliore %4ld\n", g->nome,
                    g->partite, g->totale, g->migliore) < 0) return false;
    }
    return true;
}

/* ---- la lettura ---- */

/* una riga intera senza l'a capo; se e' piu' lunga del buffer butta il resto.
 * 1: letta; 0: fine del file; -1: troppo lunga */
static int leggi_riga(FILE *f, char *riga, size_t dim) {
    if (fgets(riga, (int)dim, f) == NULL) return 0;
    size_t lung = strlen(riga);
    if (lung > 0 && riga[lung - 1] == '\n') {
        riga[lung - 1] = '\0';
        return 1;
    }
    if (feof(f)) return 1;                       /* l'ultima riga, senza a capo */
    int c;
    while ((c = fgetc(f)) != EOF && c != '\n') { }   /* il resto della riga */
    return -1;
}

/* un intero, o niente: tutta la stringa deve essere il numero */
static bool in_intero(const char *testo, long *valore) {
    char *fine;
    errno = 0;
    long v = strtol(testo, &fine, 10);
    if (fine == testo || *fine != '\0' || errno == ERANGE) return false;
    *valore = v;
    return true;
}

/* Smonta "nome;punti". false se la riga non e' valida. */
static bool smonta(const char *riga, char nome[NOME_MAX], long *punti) {
    char campo[RIGA_MAX];                        /* largo quanto la riga: non si tronca */
    if (sscanf(riga, "%31[^;];%127[^\n]", nome, campo) != 2) return false;
    return in_intero(campo, punti);
}

/* Legge tutto il file dei punteggi nella classifica e lo chiude. Le righe non
 * valide vanno sullo standard error con il loro numero. false se il file non
 * si apre o non si legge, o se manca la memoria. */
static bool leggi_punteggi(Classifica *k, const char *percorso, size_t *scartate) {
    FILE *f = fopen(percorso, "r");
    if (f == NULL) {
        perror(percorso);
        return false;
    }
    bool ok = true;
    char riga[RIGA_MAX];
    size_t numero = 0;
    int letta;
    while (ok && (letta = leggi_riga(f, riga, sizeof riga)) != 0) {
        numero++;                                /* una riga intera, non un pezzo */
        char nome[NOME_MAX];
        long punti;
        if (letta < 0) {
            fprintf(stderr, "%s:%zu: riga troppo lunga, scartata\n", percorso, numero);
            (*scartate)++;
        } else if (!smonta(riga, nome, &punti)) {
            fprintf(stderr, "%s:%zu: riga non valida, scartata: \"%s\"\n", percorso, numero,
                    riga);
            (*scartate)++;
        } else if (!classifica_registra(k, nome, punti)) {
            fprintf(stderr, "memoria esaurita\n");
            ok = false;
        }
    }
    if (ferror(f)) {                             /* dopo la lettura: fine o errore? */
        perror(percorso);
        ok = false;
    }
    fclose(f);                                   /* chiuso comunque si esca */
    return ok;
}

/* scrive la classifica nel file; false se qualcosa va storto */
static bool salva_classifica(const Classifica *k, const char *percorso) {
    FILE *f = fopen(percorso, "w");              /* "w" azzera: l'ingresso e' gia' letto */
    if (f == NULL) {
        perror(percorso);
        return false;
    }
    bool ok = classifica_scrivi(k, f);
    if (fclose(f) != 0) ok = false;              /* l'ultima scrittura e' qui */
    if (!ok) fprintf(stderr, "%s: scrittura non riuscita\n", percorso);
    return ok;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "uso: %s punteggi.txt classifica.txt\n", argv[0]);
        return 2;
    }
    Classifica k = { .v = NULL, .n = 0, .cap = 0 };
    size_t scartate = 0;
    int esito = 1;

    /* prima tutto l'ingresso, letto e chiuso; solo dopo si apre l'uscita */
    if (leggi_punteggi(&k, argv[1], &scartate)) {
        if (k.n > 0) qsort(k.v, k.n, sizeof k.v[0], cmp_giocatori);
        classifica_scrivi(&k, stdout);
        if (scartate > 0) fprintf(stderr, "%zu righe scartate\n", scartate);
        if (salva_classifica(&k, argv[2])) esito = 0;
    }
    free(k.v);
    return esito;
}
