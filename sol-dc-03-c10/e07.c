/*
 * Esercizio 10.7 - fdump con le opzioni
 *
 * fdump stampa un file in esadecimale, sedici byte per riga: la posizione del
 * primo byte, i valori a gruppi di quattro, gli stessi byte come caratteri.
 * Questa versione ha due opzioni:
 *
 *     -s inizio    la posizione da cui cominciare, raggiunta con fseek
 *     -n quanti    il numero di byte da mostrare
 *
 *     ./bin/e07 file
 *     ./bin/e07 -s 0x10 -n 20 file
 *
 * I numeri si scrivono in decimale o, con il prefisso 0x, in esadecimale.
 *
 * Il solo testo del primo messaggio di un deposito.dat: l'intestazione occupa
 * 20 byte e dichiara, alla posizione 12, quanti utenti seguono; ogni utente ne
 * occupa 20; di un messaggio i primi 37 byte sono la parte fissa, poi due byte
 * di lunghezza, poi il testo. Con i quattro utenti dell'esempio del capitolo
 * il primo messaggio comincia a 20 + 4*20 = 100, la sua lunghezza sta a 137 e
 * il testo a 139:
 *
 *     ./bin/e07 -s 12 -n 4 deposito.dat       gli utenti:   00 00 00 04
 *     ./bin/e07 -s 137 -n 2 deposito.dat      la lunghezza: 00 0f, cioe' 15
 *     ./bin/e07 -s 139 -n 15 deposito.dat     il testo:     ci vediamo dopo
 *
 * Scelte: la base non si lascia decidere a strtol (con base 0 un numero come
 * 010 sarebbe letto in ottale, cioe' 8): si guarda il prefisso, e la base e'
 * 16 se c'e' 0x, 10 altrimenti. Un numero e' valido se strtol lo ha consumato
 * tutto, non e' uscito dall'intervallo dei long e non e' negativo. Le
 * posizioni a sinistra sono quelle vere nel file: il contatore parte da
 * inizio, non da zero. Con -n non si legge piu' del necessario: a ogni giro si
 * chiedono a fread sedici byte o quelli che restano, se sono meno. Un inizio
 * oltre la fine del file non e' un errore: fseek ci va, la prima fread
 * restituisce zero e non si stampa niente. Il ciclo termina quando fread
 * restituisce zero, e solo dopo si chiede a ferror se era la fine o un guasto.
 *
 * Errore tipico evitato: l'ultima riga. Con -n 20 la seconda riga ha quattro
 * byte, e la colonna dei caratteri deve restare allineata a quella della riga
 * piena. Il ciclo dei valori percorre sempre tutte e sedici le posizioni: dove
 * il byte manca stampa tre spazi, e lo spazio in piu' fra i gruppi viene
 * stampato comunque, prima di sapere se il byte c'e'.
 */
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PER_RIGA 16

/* Un numero non negativo, in decimale o con 0x in esadecimale. */
static bool leggi_numero(const char *s, long *x) {
    int base = (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) ? 16 : 10;
    char *fine;
    errno = 0;
    long v = strtol(s, &fine, base);
    if (fine == s || *fine != '\0' || errno == ERANGE || v < 0) return false;
    *x = v;
    return true;
}

static void stampa_riga(long offset, const unsigned char *riga, size_t letti) {
    printf("%08lx ", (unsigned long)offset);             /* dove siamo, davvero */
    for (size_t i = 0; i < PER_RIGA; i++) {
        if (i % 4 == 0) printf(" ");                     /* anche se il byte manca */
        if (i < letti) printf("%02x ", riga[i]);
        else printf("   ");
    }
    printf(" |");
    for (size_t i = 0; i < letti; i++)
        putchar(isprint(riga[i]) ? riga[i] : '.');
    printf("|\n");
}

static int uso(const char *programma) {
    fprintf(stderr, "uso: %s [-s inizio] [-n quanti] file\n", programma);
    return 2;
}

int main(int argc, char *argv[]) {
    const char *percorso = NULL;
    long inizio = 0;
    long quanti = -1;                                    /* -1: fino in fondo */

    for (int i = 1; i < argc; i++) {
        bool e_s = strcmp(argv[i], "-s") == 0, e_n = strcmp(argv[i], "-n") == 0;
        if (e_s || e_n) {
            if (i + 1 >= argc) return uso(argv[0]);      /* manca il numero */
            if (!leggi_numero(argv[++i], e_s ? &inizio : &quanti)) {
                fprintf(stderr, "%s: non e' un numero valido\n", argv[i]);
                return 2;
            }
        } else if (percorso == NULL) {
            percorso = argv[i];
        } else {
            return uso(argv[0]);                         /* due file */
        }
    }
    if (percorso == NULL) return uso(argv[0]);

    FILE *f = fopen(percorso, "rb");
    if (f == NULL) {
        perror(percorso);
        return 1;
    }
    if (fseek(f, inizio, SEEK_SET) != 0) {
        perror(percorso);
        fclose(f);
        return 1;
    }

    unsigned char riga[PER_RIGA];
    long offset = inizio;
    long restano = quanti;
    for (;;) {
        size_t chiesti = PER_RIGA;
        if (quanti >= 0 && restano < PER_RIGA) chiesti = (size_t)restano;
        if (chiesti == 0) break;                         /* mostrati tutti */
        size_t letti = fread(riga, 1, chiesti, f);       /* dimensione 1: byte */
        if (letti == 0) break;                           /* il file e' finito */
        stampa_riga(offset, riga, letti);
        offset += (long)letti;
        restano -= (long)letti;
    }

    int esito = 0;
    if (ferror(f)) {
        fprintf(stderr, "%s: errore di lettura\n", percorso);
        esito = 1;
    }
    fclose(f);
    return esito;
}
