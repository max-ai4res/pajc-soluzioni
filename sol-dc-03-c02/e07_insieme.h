/* e07_insieme.h: un insieme di int, senza ripetizioni.
 * Ogni int e' un elemento possibile (anche 0, i negativi, INT_MIN e INT_MAX):
 * nessun valore e' riservato per dire "non c'e'". L'insieme non ha un ordine:
 * il contratto non dice in che posizione sta un elemento.
 * Gli elementi sono int copiati: non c'e' memoria di chi chiama da possedere.
 * Nei costi n e' il numero di elementi presenti. */
#ifndef E07_INSIEME_H
#define E07_INSIEME_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Insieme Insieme;          /* tipo opaco: i campi stanno nel sorgente */

/* Un insieme vuoto, o NULL se manca la memoria. E' del chiamante:
 * insieme_free. Costo: costante. */
Insieme *insieme_new(void);

/* Libera l'insieme. Accetta NULL. Costo: costante. */
void insieme_free(Insieme *s);

/* Aggiunge x. true se x e' entrato adesso; false se non e' stato aggiunto, e
 * l'insieme resta com'era. I motivi di un false sono due: x c'era gia' (il caso
 * di tutti i giorni) oppure manca la memoria per crescere. La mancanza di
 * memoria NON viene segnalata a parte: chi deve distinguere chiede
 * insieme_contiene(s, x) dopo un false, e se risponde false era la memoria.
 * Costo: lineare (bisogna controllare che x non ci sia). */
bool insieme_aggiungi(Insieme *s, int x);

/* true se x e' nell'insieme. Costo: lineare. */
bool insieme_contiene(const Insieme *s, int x);

/* Toglie x. false, e l'insieme resta com'era, se x non c'era. Costo: lineare. */
bool insieme_togli(Insieme *s, int x);

/* Quanti elementi ci sono. Costo: costante. */
size_t insieme_quanti(const Insieme *s);

#endif /* E07_INSIEME_H */
