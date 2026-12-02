/* e09_rubrica.h: una rubrica, nomi e numeri di telefono in ordine alfabetico.
 * Un nome compare al piu' una volta. L'ordine non distingue maiuscole e
 * minuscole ("greta" sta fra "Greta" e "Loretta"), ma due nomi scritti in modo
 * diverso sono due voci diverse ("Greta" e "greta" convivono, vicine).
 * La rubrica tiene COPIE del nome e del numero: le stringhe passate restano
 * di chi chiama. Nei costi n e' il numero di voci. */
#ifndef E09_RUBRICA_H
#define E09_RUBRICA_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Rubrica Rubrica;          /* tipo opaco: la lista sta nel sorgente */

/* Che cosa fare di ogni voce durante una visita. */
typedef void (*VisitaVoce)(const char *nome, const char *numero, void *ctx);

/* Una rubrica vuota, o NULL se manca la memoria. E' del chiamante:
 * rubrica_free. */
Rubrica *rubrica_new(void);

/* Libera la rubrica con tutte le sue voci. Accetta NULL. Costo: lineare. */
void rubrica_free(Rubrica *r);

/* Aggiunge la voce al suo posto nell'ordine alfabetico. Se il nome c'e' gia'
 * ne sostituisce il numero. false, e la rubrica resta com'era (con il numero
 * vecchio, se c'era), se manca la memoria. Costo: lineare. */
bool rubrica_aggiungi(Rubrica *r, const char *nome, const char *numero);

/* Toglie la voce con quel nome. false se non c'era. Costo: lineare. */
bool rubrica_togli(Rubrica *r, const char *nome);

/* Il numero di quel nome, o NULL se non c'e'. La stringa resta della rubrica:
 * vale finche' la voce non viene tolta, sostituita o la rubrica liberata.
 * Costo: lineare. */
const char *rubrica_cerca(const Rubrica *r, const char *nome);

/* Chiama f su ogni voce, in ordine alfabetico. Le stringhe restano della
 * rubrica. Durante la visita la rubrica non va modificata. */
void rubrica_per_ognuno(const Rubrica *r, VisitaVoce f, void *ctx);

/* Quante voci ci sono. Costo: costante. */
size_t rubrica_quanti(const Rubrica *r);

#endif /* E09_RUBRICA_H */
