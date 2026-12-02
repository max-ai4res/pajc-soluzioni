/*
 * Esercizio 2.6 - Il contatore di parole
 *
 * Tre file, scritti in quest'ordine: il contratto (e06_contatore.h, tipo opaco
 * e un commento per operazione con bordi, possesso e costo), le prove
 * (e06_test.c, che conosce solo l'header) e una rappresentazione
 * (e06_contatore.c). Questo main legge le parole dallo standard input e alla
 * fine dice quante sono le parole diverse e quante volte compare la parola
 * passata sulla riga di comando.
 *
 * Scelte del contratto:
 * - contatore_conta restituisce bool: puo' fallire solo per mancanza di
 *   memoria, e in quel caso il contatore resta com'era;
 * - contatore_quante restituisce direttamente il numero: per una parola mai
 *   contata la risposta e' 0, che qui non e' un valore convenuto per dire
 *   "errore" ma il conto vero, quindi non serve il parametro d'uscita;
 * - una parola e' quello che scanf("%s") separa con gli spazi: "ciao," con la
 *   virgola e "Ciao" con la maiuscola sono parole diverse da "ciao".
 *
 * Rappresentazione: un array di coppie (parola, volte) che cresce per
 * raddoppio, cercato dall'inizio a ogni parola. contatore_conta e' lineare nel
 * numero di parole diverse, e contare un testo intero e' quadratico nel caso
 * peggiore: e' scritto nell'header, e con il contratto fermo la forma si puo'
 * cambiare senza toccare questo file ne' le prove.
 *
 * Errore tipico evitato: conservare nel contatore il puntatore ricevuto. Qui
 * sotto `parola` e' UN buffer solo, riscritto da scanf a ogni giro: se il
 * contatore tenesse quell'indirizzo, tutte le voci indicherebbero l'ultima
 * parola letta. Il contratto dice che la parola viene copiata, e06_contatore.c
 * lo fa (malloc + memcpy, liberate in contatore_free) e una prova lo controlla
 * riusando lo stesso buffer.
 *
 *     printf 'il gatto e il cane e il topo\n' | ./bin/e06 il
 */
#include <stdio.h>

#include "e06_contatore.h"

enum { PAROLA_MAX = 64 };        /* una parola piu' lunga viene spezzata in piu' parole */

int main(int argc, char *argv[]) {
    if (argc > 2) {
        fprintf(stderr, "uso: %s [parola] < testo\n", argv[0]);
        return 1;
    }

    Contatore *c = contatore_new();
    if (c == NULL) {
        fprintf(stderr, "memoria finita\n");
        return 1;
    }

    char parola[PAROLA_MAX];                     /* riusato per ogni parola */
    while (scanf("%63s", parola) == 1) {
        if (!contatore_conta(c, parola)) {
            fprintf(stderr, "memoria finita\n");
            contatore_free(c);
            return 1;
        }
    }

    printf("parole diverse: %zu\n", contatore_diverse(c));
    if (argc == 2)
        printf("\"%s\" compare %zu volte\n", argv[1], contatore_quante(c, argv[1]));

    contatore_free(c);
    return 0;
}
