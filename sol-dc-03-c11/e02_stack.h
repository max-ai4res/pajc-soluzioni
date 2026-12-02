/* e02_stack.h: uno stack di stringhe, per la cronologia del navigatore.
 *
 * Il possesso: lo stack POSSIEDE le stringhe che contiene. Chi fa push gli
 * consegna una stringa allocata con malloc e da quel momento non la libera
 * piu'; chi fa pop la riceve indietro e ne ridiventa proprietario (la libera
 * lui, oppure la consegna a un altro stack: cosi' una pagina passa da uno
 * stack all'altro senza essere copiata). stack_top e stack_prendi la danno
 * in prestito: vale finche' resta nello stack, e non va liberata.
 *
 * Nei costi n e' il numero di stringhe presenti. */
#ifndef E02_STACK_H
#define E02_STACK_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Stack Stack;      /* tipo opaco: i campi stanno nel sorgente */

/* Uno stack vuoto, o NULL se manca la memoria. E' del chiamante: stack_free.
 * Costo: costante. */
Stack *stack_new(void);

/* Libera lo stack e tutte le stringhe che contiene. Accetta NULL.
 * Costo: lineare. */
void stack_free(Stack *s);

/* Mette in cima la stringa, che deve venire da malloc e non essere NULL: lo
 * stack ne diventa proprietario. false se manca la memoria per crescere: lo
 * stack resta com'era e la stringa resta del chiamante. La capacita' non
 * diminuisce mai: dopo un pop, un push riesce di sicuro.
 * Costo: costante in media (l'array cresce per raddoppio). */
bool stack_push(Stack *s, char *stringa);

/* Toglie la cima e la consegna a chi chiama, che ne diventa proprietario
 * (free, o un push altrove). NULL se lo stack e' vuoto. Costo: costante. */
char *stack_pop(Stack *s);

/* La cima, in prestito; NULL se lo stack e' vuoto. Costo: costante. */
const char *stack_top(const Stack *s);

/* La stringa numero i contando dal fondo (0 e' la piu' vecchia,
 * stack_quanti(s) - 1 la cima), in prestito; NULL se i e' fuori.
 * Costo: costante. */
const char *stack_prendi(const Stack *s, size_t i);

/* Toglie e LIBERA tutte le stringhe; lo stack resta utilizzabile, vuoto.
 * Costo: lineare. */
void stack_svuota(Stack *s);

/* Quante stringhe ci sono. Costo: costante. */
size_t stack_quanti(const Stack *s);

#endif /* E02_STACK_H */
