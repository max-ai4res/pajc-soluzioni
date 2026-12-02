/*
 * Esercizio 2.9 - Il mazzo di carte: "carta piu' alta"
 *
 * Il secondo programma che usa il modulo Mazzo (il contratto e le scelte sono
 * descritti in e09.c). Greta e Max pescano una carta a testa: chi ha il valore
 * piu' alto prende il punto, a parita' di valore non lo prende nessuno (l'asso
 * vale 1, il re 10; il seme non conta). Si va avanti finche' il mazzo da'
 * carte: venti mani.
 *
 * Il bordo che il gioco incontra di sicuro e' il mazzo vuoto, ed e' proprio
 * cio' che ferma il ciclo: il bool di mazzo_pesca e' la condizione del while,
 * senza contare le mani e senza chiedere prima mazzo_quante. Se mazzo_pesca
 * restituisse una Carta, alla ventunesima mano i due giocherebbero carte
 * inventate.
 *
 *     ./bin/e09_alta          (valore iniziale del generatore: 1)
 *     ./bin/e09_alta 2027
 */
#include <stdio.h>
#include <stdlib.h>

#include "e09_mazzo.h"

int main(int argc, char *argv[]) {
    uint32_t inizio = argc > 1 ? (uint32_t)strtoul(argv[1], NULL, 10) : 1;

    Mazzo *m = mazzo_new();
    if (m == NULL) {
        fprintf(stderr, "memoria finita\n");
        return 1;
    }
    mazzo_mescola(m, inizio);

    unsigned mani = 0, punti_greta = 0, punti_max = 0;
    Carta di_greta, di_max;
    while (mazzo_pesca(m, &di_greta) && mazzo_pesca(m, &di_max)) {   /* finche' ce ne sono */
        mani++;
        printf("%2u. Greta: ", mani);
        carta_stampa(di_greta, stdout);
        printf(" - Max: ");
        carta_stampa(di_max, stdout);
        if (di_greta.valore > di_max.valore) {
            punti_greta++;
            printf("  -> Greta\n");
        } else if (di_max.valore > di_greta.valore) {
            punti_max++;
            printf("  -> Max\n");
        } else {
            printf("  -> pari\n");
        }
    }

    printf("Greta %u, Max %u dopo %u mani: ", punti_greta, punti_max, mani);
    if (punti_greta > punti_max) printf("vince Greta\n");
    else if (punti_max > punti_greta) printf("vince Max\n");
    else printf("pareggio\n");

    mazzo_free(m);
    return 0;
}
