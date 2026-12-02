/* L'archivio in byte. Tutti gli interi sono scritti un byte alla volta, dal piu'
 * significativo (big-endian); nessuna struct viene scritta cosi' com'e'.
 *
 *   intestazione, 20 byte
 *     0   4  la firma: 'D' 'E' 'P' 'O'
 *     4   2  la versione del formato (1)
 *     6   2  riservati, a zero
 *     8   4  l'orologio
 *    12   4  quanti utenti seguono
 *    16   4  quanti messaggi seguono
 *   un utente, 20 byte
 *     0  16  il nome, riempito di zeri
 *    16   4  i messaggi scritti
 *   un messaggio, 39 byte piu' il testo
 *     0   1  'A' in attesa, 'S' nella storia
 *     1   4  l'istante
 *     5  16  da
 *    21  16  a
 *    37   2  la lunghezza del testo
 *    39   n  il testo, senza terminatore */
#ifndef BINARIO_H
#define BINARIO_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "archivio.h"

typedef struct {
    uint32_t orologio;
    uint32_t utenti;
    uint32_t messaggi;
} Intestazione;

typedef enum { BIN_OK, BIN_NON_ARCHIVIO, BIN_VERSIONE, BIN_TRONCATO } EsitoBin;

bool     binario_scrivi_intestazione(FILE *f, const Intestazione *i);
EsitoBin binario_leggi_intestazione(FILE *f, Intestazione *i);

bool binario_scrivi_utente(FILE *f, const char *nome, uint32_t scritti);
bool binario_leggi_utente(FILE *f, char nome[NOME_MAX], uint32_t *scritti);

bool binario_scrivi_messaggio(FILE *f, char tipo, const Messaggio *m);
/* Riempie *v come farebbe archivio_leggi_voce. false se il file finisce prima
 * o se un campo non e' credibile. */
bool binario_leggi_messaggio(FILE *f, Voce *v);

#endif
