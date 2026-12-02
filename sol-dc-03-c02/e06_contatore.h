/* e06_contatore.h: quante volte e' comparsa ogni parola.
 * Una parola e' una stringa qualunque, anche vuota; maiuscole e minuscole sono
 * lettere diverse ("Ciao" e "ciao" sono due parole).
 * Nei costi n e' il numero di parole DIVERSE contate fin qui (il confronto fra
 * due parole conta come un passo). */
#ifndef E06_CONTATORE_H
#define E06_CONTATORE_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Contatore Contatore;      /* tipo opaco: i campi stanno in e06_contatore.c */

/* Un contatore senza parole, o NULL se manca la memoria. E' del chiamante:
 * contatore_free. Costo: costante. */
Contatore *contatore_new(void);

/* Libera il contatore e le copie delle parole che contiene. Accetta NULL.
 * Costo: lineare. */
void contatore_free(Contatore *c);

/* Registra un'occorrenza di parola. La parola viene COPIATA: il buffer resta
 * di chi chiama, che puo' riusarlo o liberarlo subito dopo. false, e il
 * contatore resta com'era, se manca la memoria (puo' succedere solo alla prima
 * occorrenza di una parola). Costo: lineare. */
bool contatore_conta(Contatore *c, const char *parola);

/* Quante volte parola e' stata contata; 0 se mai. Qui lo zero non e' un valore
 * speciale: e' la risposta vera. Costo: lineare. */
size_t contatore_quante(const Contatore *c, const char *parola);

/* Quante parole diverse sono state contate. Costo: costante. */
size_t contatore_diverse(const Contatore *c);

#endif /* E06_CONTATORE_H */
