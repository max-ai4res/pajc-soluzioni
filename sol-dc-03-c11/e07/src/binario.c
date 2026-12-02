/* L'archivio in byte: ogni campo scritto e letto per conto suo. */
#include "binario.h"

#include <string.h>

#define VERSIONE 1
static const unsigned char FIRMA[4] = { 'D', 'E', 'P', 'O' };

/* --- i mattoni: interi in ordine dichiarato, nomi a lunghezza fissa --- */
static bool scrivi_u16(FILE *f, uint16_t x) {
    unsigned char b[2] = { (unsigned char)(x >> 8), (unsigned char)x };
    return fwrite(b, 1, 2, f) == 2;
}

static bool scrivi_u32(FILE *f, uint32_t x) {
    unsigned char b[4] = { (unsigned char)(x >> 24), (unsigned char)(x >> 16),
                           (unsigned char)(x >> 8), (unsigned char)x };
    return fwrite(b, 1, 4, f) == 4;
}

static bool leggi_u16(FILE *f, uint16_t *x) {
    unsigned char b[2];
    if (fread(b, 1, 2, f) != 2) return false;
    *x = (uint16_t)(b[0] << 8 | b[1]);
    return true;
}

static bool leggi_u32(FILE *f, uint32_t *x) {
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4) return false;
    *x = (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
    return true;
}

static bool scrivi_nome(FILE *f, const char *nome) {
    char campo[NOME_MAX] = { 0 };                /* sedici byte, zeri dopo il nome */
    strncpy(campo, nome, NOME_MAX - 1);
    return fwrite(campo, 1, NOME_MAX, f) == NOME_MAX;
}

static bool leggi_nome(FILE *f, char nome[NOME_MAX]) {
    if (fread(nome, 1, NOME_MAX, f) != NOME_MAX) return false;
    return nome[NOME_MAX - 1] == '\0' && nome[0] != '\0';    /* terminato, non vuoto */
}

/* --- l'intestazione --- */
bool binario_scrivi_intestazione(FILE *f, const Intestazione *i) {
    return fwrite(FIRMA, 1, 4, f) == 4 && scrivi_u16(f, VERSIONE) && scrivi_u16(f, 0)
        && scrivi_u32(f, i->orologio) && scrivi_u32(f, i->utenti)
        && scrivi_u32(f, i->messaggi);
}

EsitoBin binario_leggi_intestazione(FILE *f, Intestazione *i) {
    unsigned char firma[4];
    uint16_t versione, riservati;
    if (fread(firma, 1, 4, f) != 4 || memcmp(firma, FIRMA, 4) != 0)
        return BIN_NON_ARCHIVIO;
    if (!leggi_u16(f, &versione) || !leggi_u16(f, &riservati)) return BIN_TRONCATO;
    if (versione != VERSIONE) return BIN_VERSIONE;
    if (!leggi_u32(f, &i->orologio) || !leggi_u32(f, &i->utenti)
        || !leggi_u32(f, &i->messaggi)) return BIN_TRONCATO;
    return BIN_OK;
}

/* --- un utente: venti byte, sempre --- */
bool binario_scrivi_utente(FILE *f, const char *nome, uint32_t scritti) {
    return scrivi_nome(f, nome) && scrivi_u32(f, scritti);
}

bool binario_leggi_utente(FILE *f, char nome[NOME_MAX], uint32_t *scritti) {
    return leggi_nome(f, nome) && leggi_u32(f, scritti);
}

/* --- un messaggio: la parte fissa, poi la lunghezza, poi il testo --- */
bool binario_scrivi_messaggio(FILE *f, char tipo, const Messaggio *m) {
    size_t lung = strlen(m->testo);
    if (lung >= TESTO_MAX) lung = TESTO_MAX - 1;
    return fputc(tipo, f) != EOF && scrivi_u32(f, m->istante)
        && scrivi_nome(f, m->da) && scrivi_nome(f, m->a)
        && scrivi_u16(f, (uint16_t)lung) && fwrite(m->testo, 1, lung, f) == lung;
}

bool binario_leggi_messaggio(FILE *f, Voce *v) {
    int tipo = fgetc(f);
    uint16_t lung;
    if (tipo != 'A' && tipo != 'S') return false;
    v->tipo = (char)tipo;
    if (!leggi_u32(f, &v->numero) || !leggi_nome(f, v->da) || !leggi_nome(f, v->a)
        || !leggi_u16(f, &lung)) return false;
    if (lung >= TESTO_MAX) return false;         /* la lunghezza va controllata */
    if (fread(v->testo, 1, lung, f) != lung) return false;
    v->testo[lung] = '\0';                       /* il terminatore e' nostro */
    return true;
}
