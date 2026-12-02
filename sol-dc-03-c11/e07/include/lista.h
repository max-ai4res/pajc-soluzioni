/* Una lista concatenata per qualunque tipo: i nodi tengono puntatori. */
#ifndef LISTA_H
#define LISTA_H

#include <stdbool.h>
#include <stddef.h>
#include "confronto.h"

typedef struct Lista Lista;      /* tipo opaco */

typedef void (*Libera)(void *dato);                          /* come si libera un dato */
typedef void (*Visita)(void *dato, void *ctx);               /* che cosa farne */
typedef bool (*Criterio)(const void *dato, void *ctx);       /* e' quello che cerco? */

/* Una lista vuota. libera dice come distruggere un dato; NULL: i dati non
 * sono della lista, che non li tocca. */
Lista *lista_new(Libera libera);

/* Libera i nodi e, se la lista li possiede, i dati. Accetta NULL. */
void lista_free(Lista *l);

/* Aggiunge in fondo. Il dato non puo' essere NULL. Costo: costante. */
bool lista_aggiungi(Lista *l, void *dato);

/* Inserisce davanti al primo dato che non e' minore secondo cmp: se la lista
 * era ordinata, resta ordinata. Costo: lineare. */
bool lista_inserisci(Lista *l, void *dato, ConfrontoCtx cmp, void *ctx);

/* Toglie il primo e lo consegna a chi chiama, che ne diventa proprietario.
 * NULL se la lista e' vuota. Costo: costante. */
void *lista_togli_primo(Lista *l);

/* Il primo dato che soddisfa il criterio, in prestito; NULL se non c'e'. */
void *lista_trova(const Lista *l, Criterio criterio, void *ctx);

/* Come lista_trova, ma lo toglie dalla lista e lo consegna a chi chiama. */
void *lista_stacca(Lista *l, Criterio criterio, void *ctx);

/* Toglie tutti i dati che soddisfano il criterio, liberandoli se la lista li
 * possiede. Restituisce quanti. Costo: lineare. */
size_t lista_rimuovi_se(Lista *l, Criterio criterio, void *ctx);

/* Chiama f su ogni dato, dal primo all'ultimo. */
void lista_per_ognuno(const Lista *l, Visita f, void *ctx);

size_t lista_quanti(const Lista *l);                         /* costante */

/* L'iteratore: un segnaposto per scorrere la lista con un ciclo. */
typedef struct {
    const void *nodo;            /* il prossimo nodo da visitare: non si tocca */
} ListaIter;

ListaIter lista_iter(const Lista *l);
void *iter_prossimo(ListaIter *it);          /* il prossimo dato; NULL alla fine */

#endif
