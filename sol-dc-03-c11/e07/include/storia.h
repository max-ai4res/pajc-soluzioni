/* La storia: i messaggi consegnati, sempre in ordine di istante. */
#ifndef STORIA_H
#define STORIA_H

#include <stdbool.h>
#include <stddef.h>
#include "messaggio.h"

typedef struct Storia Storia;    /* tipo opaco */

Storia *storia_new(void);                        /* NULL se manca la memoria */
void    storia_free(Storia *s);                  /* libera anche i messaggi */

/* Mette m al suo posto secondo l'istante. La storia ne diventa proprietaria.
 * false, e m resta del chiamante, se manca la memoria.
 * Costo: logaritmico per trovare il posto, lineare per farlo. */
bool storia_aggiungi(Storia *s, Messaggio *m);

size_t storia_quanti(const Storia *s);           /* costante */

/* Il messaggio numero i in ordine di istante, in prestito; NULL se i e' fuori.
 * Costo: costante. */
const Messaggio *storia_prendi(const Storia *s, size_t i);

/* L'indice del primo messaggio con istante non minore di quello dato;
 * storia_quanti(s) se non ce ne sono. Costo: logaritmico. */
size_t storia_da(const Storia *s, uint32_t istante);

/* Toglie e libera i messaggi con istante minore di prima_di. Costo: lineare. */
size_t storia_taglia(Storia *s, uint32_t prima_di);

/* Quanti confronti fra istanti ha fatto finora il modulo: serve a misurare. */
long storia_confronti(void);

#endif
