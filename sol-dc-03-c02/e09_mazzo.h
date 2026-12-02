/* e09_mazzo.h: un mazzo di 40 carte, da cui si pesca in cima e si rimette in fondo.
 * Le carte sono quelle di un mazzo italiano: quattro semi, valori da 1 (asso)
 * a 10 (8 fante, 9 cavallo, 10 re). In un mazzo non ci sono mai due carte
 * uguali e mai piu' di 40 carte.
 * Una Carta e' un valore piccolo che si copia: non c'e' memoria da possedere,
 * tranne il mazzo stesso.
 * Nei costi n e' il numero di carte nel mazzo, che non supera 40. */
#ifndef E09_MAZZO_H
#define E09_MAZZO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum { MAZZO_CARTE = 40, VALORE_MIN = 1, VALORE_MAX = 10 };

typedef enum { DENARI, COPPE, SPADE, BASTONI } Seme;

typedef struct {
    Seme seme;
    uint8_t valore;              /* da VALORE_MIN a VALORE_MAX */
} Carta;

typedef struct Mazzo Mazzo;      /* tipo opaco: i campi stanno in e09_mazzo.c */

/* Un mazzo completo e ordinato, o NULL se manca la memoria: in cima l'asso di
 * denari, poi il 2 di denari... fino al re; poi coppe, spade e bastoni; in
 * fondo il re di bastoni. E' del chiamante: mazzo_free. Costo: costante. */
Mazzo *mazzo_new(void);

/* Libera il mazzo. Accetta NULL. Costo: costante. */
void mazzo_free(Mazzo *m);

/* Mescola le carte che ci sono (anche se non sono 40): dopo, sono le stesse
 * di prima in un altro ordine. L'ordine dipende solo dall'ordine di partenza
 * e da inizio, il valore iniziale del generatore di numeri casuali: stesso
 * mazzo e stesso inizio, stessa mescolata, su ogni macchina. Costo: lineare. */
void mazzo_mescola(Mazzo *m, uint32_t inizio);

/* Toglie la carta in cima e la copia in *c. false, e *c non viene toccato, se
 * il mazzo e' vuoto. Costo: costante. */
bool mazzo_pesca(Mazzo *m, Carta *c);

/* Rimette c in fondo al mazzo: sara' l'ultima a essere pescata. false, e il
 * mazzo resta com'era, se c non e' una carta (valore fuori da 1..10, seme
 * inesistente) o se nel mazzo c'e' gia' (quindi anche se il mazzo e' pieno).
 * Costo: lineare. */
bool mazzo_rimetti(Mazzo *m, Carta c);

/* Quante carte ci sono nel mazzo. Costo: costante. */
size_t mazzo_quante(const Mazzo *m);

/* Scrive la carta su out, senza andare a capo: "asso di denari", "7 di coppe",
 * "fante di spade". Costo: costante. */
void carta_stampa(Carta c, FILE *out);

#endif /* E09_MAZZO_H */
