/* L'archivio in testo: fprintf per scrivere, fgets e sscanf per leggere. */
#include "archivio.h"

#include <string.h>

#define FIRMA "deposito 1"
#define RIGA_MAX 256

bool archivio_scrivi_intestazione(FILE *f) {
    return fprintf(f, "%s\n", FIRMA) > 0;
}

bool archivio_scrivi_orologio(FILE *f, uint32_t orologio) {
    return fprintf(f, "O;%u\n", orologio) > 0;
}

bool archivio_scrivi_utente(FILE *f, const char *nome, unsigned scritti) {
    return fprintf(f, "U;%s;%u\n", nome, scritti) > 0;
}

bool archivio_scrivi_messaggio(FILE *f, char tipo, const Messaggio *m) {
    return fprintf(f, "%c;%u;%s;%s;%s\n", tipo, m->istante, m->da, m->a, m->testo) > 0;
}

/* legge una riga intera senza l'a capo; se e' piu' lunga del buffer butta il resto.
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

bool archivio_leggi_intestazione(FILE *f) {
    char riga[RIGA_MAX];
    return leggi_riga(f, riga, sizeof riga) == 1 && strcmp(riga, FIRMA) == 0;
}

EsitoVoce archivio_leggi_voce(FILE *f, Voce *v) {
    char riga[RIGA_MAX];
    int esito = leggi_riga(f, riga, sizeof riga);
    if (esito == 0) return VOCE_FINE;
    if (esito < 0) return VOCE_ROVINATA;

    *v = (Voce){ .tipo = riga[0] };
    char coda;                                   /* se si riempie, c'e' altro */
    switch (v->tipo) {
    case 'O':
        if (sscanf(riga, "O;%u%c", &v->numero, &coda) == 1) return VOCE_OK;
        break;
    case 'U':
        if (sscanf(riga, "U;%15[^; ];%u%c", v->da, &v->numero, &coda) == 2) return VOCE_OK;
        break;
    case 'A':
    case 'S':
        if (sscanf(riga + 1, ";%u;%15[^; ];%15[^; ];%199[^\n]", &v->numero, v->da, v->a,
                   v->testo) == 4) return VOCE_OK;
        break;
    }
    return VOCE_ROVINATA;
}
