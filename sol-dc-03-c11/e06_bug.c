/*
 * e06_bug.c - la segreteria (esercizio 11.6: questo e' il programma CON I
 * CINQUE DIFETTI; la versione corretta, con il diario, e' e06.c)
 *
 * Riceve messaggi dallo standard input, li tiene in un buffer circolare di
 * capacita' fissa, li consegna a richiesta e alla chiusura salva quelli
 * rimasti in un file binario. Un comando per riga:
 *
 *     metti testo...   mette un messaggio in attesa
 *     consegna         consegna il messaggio piu' vecchio
 *     stato            dice quanti messaggi aspettano
 *     fine             salva e termina (anche alla fine dell'ingresso)
 *
 * Il file: la firma "SEGR", quanti messaggi (4 byte, big-endian), poi per
 * ogni messaggio il numero (4 byte), la lunghezza del testo (2 byte) e il
 * testo senza terminatore.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAP       32             /* quanti messaggi tiene il buffer */
#define RIGA_MAX  256
#define FILE_DATI "e06_segreteria.dat"

typedef struct {
    uint32_t numero;             /* il numero d'ordine: 1, 2, 3... */
    char *testo;                 /* sullo heap: e' del messaggio */
} Messaggio;

typedef struct {
    Messaggio **celle;           /* i messaggi in attesa: sono del buffer */
    size_t cap;
    size_t testa;                /* la cella del piu' vecchio */
    size_t fine;                 /* la prima cella libera */
} Buffer;

/* ---- il messaggio ---- */
static Messaggio *messaggio_new(uint32_t numero, const char *testo) {
    Messaggio *m = malloc(sizeof *m);
    char *copia = malloc(strlen(testo) + 1);
    if (m == NULL || copia == NULL) {
        free(m);
        free(copia);
        return NULL;
    }
    strcpy(copia, testo);
    m->numero = numero;
    m->testo = copia;
    return m;
}

static void messaggio_free(Messaggio *m) {
    free(m->testo);
    free(m);
}

/* ---- il buffer circolare ---- */
static bool buffer_init(Buffer *b, size_t cap) {
    b->celle = malloc(cap);
    if (b->celle == NULL) return false;
    b->cap = cap;
    b->testa = 0;
    b->fine = 0;
    return true;
}

static bool buffer_vuoto(const Buffer *b) {
    return b->testa == b->fine;
}

static size_t buffer_quanti(const Buffer *b) {
    return (b->fine + b->cap - b->testa) % b->cap;
}

/* false se il buffer e' pieno: il messaggio resta di chi chiama */
static bool buffer_metti(Buffer *b, Messaggio *m) {
    if (b->fine + 1 == b->testa) return false;       /* pieno */
    b->celle[b->fine] = m;
    b->fine = (b->fine + 1) % b->cap;
    return true;
}

/* il piu' vecchio, che passa a chi chiama; NULL se il buffer e' vuoto */
static Messaggio *buffer_togli(Buffer *b) {
    if (buffer_vuoto(b)) return NULL;
    Messaggio *m = b->celle[b->testa];
    b->testa = (b->testa + 1) % b->cap;
    return m;
}

static void buffer_free(Buffer *b) {
    Messaggio *m;
    while ((m = buffer_togli(b)) != NULL) messaggio_free(m);
    free(b->celle);
}

/* ---- l'ingresso ---- */

/* una riga senza l'a capo, troncata se non sta nel buffer; false alla fine
 * dell'ingresso */
static bool leggi_riga(char *riga, size_t dim) {
    size_t n = 0;
    char c;
    while ((c = getchar()) != EOF && c != '\n')
        if (n + 1 < dim) riga[n++] = c;
    riga[n] = '\0';
    return c != EOF || n > 0;
}

/* ---- il file ---- */
static bool scrivi_u32(FILE *f, uint32_t x) {
    unsigned char b[4] = { (unsigned char)(x >> 24), (unsigned char)(x >> 16),
                           (unsigned char)(x >> 8), (unsigned char)x };
    return fwrite(b, 1, 4, f) == 4;
}

static bool salva(const Buffer *b, const char *percorso) {
    FILE *f = fopen(percorso, "wb");
    if (f == NULL) return false;
    bool ok = fwrite("SEGR", 1, 4, f) == 4 && scrivi_u32(f, (uint32_t)buffer_quanti(b));
    for (size_t i = b->testa; ok && i != b->fine; i = (i + 1) % b->cap)
        ok = fwrite(b->celle[i], sizeof(Messaggio), 1, f) == 1;
    if (fclose(f) != 0) ok = false;              /* l'ultima scrittura e' qui */
    return ok;
}

/* ---- i comandi ---- */
static void cmd_metti(Buffer *b, const char *testo, uint32_t *prossimo) {
    Messaggio *m = messaggio_new(*prossimo, testo);
    if (m == NULL) {
        printf("memoria esaurita\n");
        return;
    }
    if (!buffer_metti(b, m)) {
        printf("buffer pieno: messaggio rifiutato\n");
        messaggio_free(m);                       /* rifiutato: e' ancora nostro */
        return;
    }
    printf("in attesa il numero %u (%zu in tutto)\n", m->numero, buffer_quanti(b));
    (*prossimo)++;
}

static void cmd_consegna(Buffer *b) {
    Messaggio *m = buffer_togli(b);
    if (m == NULL) {
        printf("niente da consegnare\n");
        return;
    }
    printf("%u: %s\n", m->numero, m->testo);
    messaggio_free(m);
    if (buffer_vuoto(b)) printf("consegnati tutti, fino al numero %u\n", m->numero);
}

int main(void) {
    Buffer b;
    if (!buffer_init(&b, CAP)) return 1;
    uint32_t prossimo = 1;
    char riga[RIGA_MAX];
    while (leggi_riga(riga, sizeof riga)) {
        if (strncmp(riga, "metti ", 6) == 0 && riga[6] != '\0') cmd_metti(&b, riga + 6, &prossimo);
        else if (strcmp(riga, "consegna") == 0) cmd_consegna(&b);
        else if (strcmp(riga, "stato") == 0) printf("%zu in attesa\n", buffer_quanti(&b));
        else if (strcmp(riga, "fine") == 0) break;
        else if (riga[0] != '\0') printf("non capisco: %s\n", riga);
    }
    int esito = 0;
    if (salva(&b, FILE_DATI)) {
        printf("salvati %zu messaggi in %s\n", buffer_quanti(&b), FILE_DATI);
    } else {
        printf("non riesco a salvare in %s\n", FILE_DATI);
        esito = 1;
    }
    buffer_free(&b);
    return esito;
}
