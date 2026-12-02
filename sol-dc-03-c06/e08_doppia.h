/* e08_doppia.h: una lista doppiamente concatenata per qualunque tipo. I nodi
 * tengono un void *, la lista e' chiusa ad anello attorno a una sentinella, e
 * chi usa il modulo non vede ne' i nodi ne' la sentinella: scorre e toglie con
 * un iteratore a due versi. Un dato non puo' essere NULL: NULL e' il modo in
 * cui l'iteratore dice "non ce ne sono piu'". */
#ifndef E08_DOPPIA_H
#define E08_DOPPIA_H

#include <stdbool.h>
#include <stddef.h>

typedef struct ListaD ListaD;            /* tipo opaco */

typedef void (*Libera)(void *dato);      /* come si libera un dato */

/* Una lista vuota, o NULL se manca la memoria. libera dice come distruggere
 * un dato; NULL: i dati non sono della lista, che non li tocca. */
ListaD *listad_new(Libera libera);

/* Libera i nodi e, se la lista li possiede, i dati. Accetta NULL. */
void listad_free(ListaD *l);

/* Inseriscono davanti a tutti e dopo tutti. false se manca la memoria: in
 * quel caso il dato resta di chi chiama. Costo: costante. */
bool listad_in_testa(ListaD *l, void *dato);
bool listad_in_coda(ListaD *l, void *dato);

size_t listad_quanti(const ListaD *l);   /* costante */

/* L'iteratore: un segnaposto che sta FRA due elementi, come il cursore in una
 * riga di testo. Vive sullo stack di chi lo usa e non va liberato. I campi
 * non si toccano. */
typedef struct {
    ListaD *lista;
    void *prossimo;              /* il nodo subito dopo il segnaposto */
    void *ultimo;                /* il nodo appena restituito; NULL: nessuno */
} ListaDIter;

/* Un iteratore davanti al primo elemento, e uno dopo l'ultimo. */
ListaDIter listad_iter(ListaD *l);
ListaDIter listad_iter_fondo(ListaD *l);

/* Il dato dopo il segnaposto, in prestito, e il segnaposto lo scavalca.
 * NULL se dopo non c'e' niente (e il segnaposto resta dov'e'). */
void *iter_prossimo(ListaDIter *it);

/* Il dato prima del segnaposto, in prestito, e il segnaposto lo scavalca
 * all'indietro. NULL se prima non c'e' niente. Subito dopo un iter_prossimo
 * restituisce lo stesso dato. */
void *iter_precedente(ListaDIter *it);

/* Toglie dalla lista l'elemento appena restituito da iter_prossimo o da
 * iter_precedente e lo consegna a chi chiama, che ne diventa proprietario
 * (se la lista possedeva i dati, tocca a lui liberarlo). NULL, e non succede
 * niente, se non c'e' un elemento appena restituito: prima di ogni chiamata,
 * dopo un NULL, o due volte di seguito. L'iteratore resta valido, nello
 * stesso punto: il giro continua nei due versi. Costo: costante. */
void *iter_togli(ListaDIter *it);

/* Finche' un iteratore e' in uso la lista si modifica solo attraverso di lui:
 * un inserimento e' sempre lecito, ma un elemento tolto con un altro
 * iteratore puo' essere proprio quello su cui questo e' fermo. */

#endif /* E08_DOPPIA_H */
