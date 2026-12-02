/* L'archivio in testo: una riga per voce, i campi separati da ';'.
 *
 *   deposito 1                          la prima riga: nome e versione del formato
 *   O;7                                 l'orologio
 *   U;Greta;3                           un utente e quanti messaggi ha scritto
 *   A;2;Greta;Loretta;porta il libro    un messaggio in attesa
 *   S;1;Greta;Nami;ciao                 un messaggio della storia
 *
 * Il testo e' l'ultimo campo e arriva fino alla fine della riga: puo' contenere ';'.
 * I nomi non contengono ';' ne' spazi. */
#ifndef ARCHIVIO_H
#define ARCHIVIO_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "messaggio.h"

#define TESTO_MAX 200

/* Una riga dell'archivio, smontata. Non possiede niente: sono tutti array. */
typedef struct {
    char tipo;                   /* 'O', 'U', 'A' o 'S' */
    uint32_t numero;             /* l'orologio, i messaggi scritti, l'istante */
    char da[NOME_MAX];           /* per 'U' e' il nome dell'utente */
    char a[NOME_MAX];
    char testo[TESTO_MAX];
} Voce;

typedef enum { VOCE_OK, VOCE_FINE, VOCE_ROVINATA } EsitoVoce;

/* Scrive e controlla la prima riga. */
bool archivio_scrivi_intestazione(FILE *f);
bool archivio_leggi_intestazione(FILE *f);

/* Scrivono una riga. false se la scrittura fallisce. */
bool archivio_scrivi_orologio(FILE *f, uint32_t orologio);
bool archivio_scrivi_utente(FILE *f, const char *nome, unsigned scritti);
bool archivio_scrivi_messaggio(FILE *f, char tipo, const Messaggio *m);

/* Legge la prossima riga e la smonta in *v. VOCE_ROVINATA: la riga c'era ma
 * non rispetta il formato, ed e' stata saltata per intero. */
EsitoVoce archivio_leggi_voce(FILE *f, Voce *v);

#endif
