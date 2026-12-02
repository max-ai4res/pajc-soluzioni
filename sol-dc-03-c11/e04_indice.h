/* e04_indice.h: un indice analitico. Per ogni parola, i numeri delle righe
 * in cui compare.
 *
 * Le voci sono tenute in ordine alfabetico (quello di strcmp); i numeri di
 * riga di una voce sono senza ripetizioni e in ordine crescente.
 *
 * Il possesso: l'indice copia le parole che riceve e possiede tutto cio' che
 * contiene. Chi chiama libera solo l'indice, con indice_free.
 *
 * Nei costi v e' il numero di voci. */
#ifndef E04_INDICE_H
#define E04_INDICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef struct Indice Indice;    /* tipo opaco */

/* Un indice vuoto, o NULL se manca la memoria. E' del chiamante: indice_free.
 * Costo: costante. */
Indice *indice_new(void);

/* Libera l'indice: le voci, le parole e i numeri di riga. Accetta NULL.
 * Costo: lineare nel contenuto. */
void indice_free(Indice *ix);

/* Registra che la parola compare nella riga. La parola viene copiata, e
 * confrontata cosi' com'e': chi vuole ignorare maiuscole e minuscole la passa
 * gia' in minuscolo.
 * PRECONDIZIONE: per una stessa parola le righe arrivano in ordine non
 * decrescente (e' cio' che succede leggendo un testo dall'inizio alla fine).
 * Una riga uguale all'ultima registrata per quella parola non viene ripetuta.
 * false se manca la memoria: l'indice resta com'era.
 * Costo: lineare in v per trovare la voce, costante per aggiungere la riga. */
bool indice_aggiungi(Indice *ix, const char *parola, size_t riga);

/* Quante voci (parole diverse) ci sono. Costo: costante. */
size_t indice_voci(const Indice *ix);

/* Scrive l'indice in f, una voce per riga, in ordine alfabetico:
 *     parola: 3, 7, 12
 * false alla prima scrittura che fallisce. Non chiude f. Costo: lineare nel
 * contenuto. */
bool indice_scrivi(const Indice *ix, FILE *f);

#endif /* E04_INDICE_H */
