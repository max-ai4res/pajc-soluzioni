/*
 * Esercizio 2.7 - L'insieme di interi
 *
 * Il modulo e' in tre file, scritti in quest'ordine: il contratto
 * (e07_insieme.h, tipo opaco, con bordi e costo di ogni operazione), le prove
 * (e07_test.c) e l'implementazione (e07_insieme.c): un array non ordinato che
 * cresce per raddoppio. L'esercizio non chiede un programma: questo main e'
 * un esempio d'uso, legge interi dallo standard input, segnala le ripetizioni
 * e alla fine dice quanti numeri diversi ha visto.
 *
 * Costi (n elementi presenti): insieme_aggiungi lineare, perche' prima di
 * scrivere in fondo deve scorrere tutto l'array per escludere il doppione;
 * insieme_contiene lineare; insieme_togli lineare per trovare l'elemento, poi
 * il buco si chiude copiandoci l'ultimo (l'ordine non e' promesso, quindi non
 * serve spostare gli altri); insieme_quanti costante.
 *
 * Le prove non guardano mai in che ordine stanno gli elementi (l'header non
 * offre nemmeno il modo): controllano chi c'e' e quanti sono. E' cio' che
 * permette al problema 2.8 di riusarle senza cambiarne una riga.
 *
 * Errore tipico evitato: lasciare non detto che insieme_aggiungi risponde
 * false per due motivi diversi, "c'era gia'" e "memoria finita". Si e' tenuto
 * il bool chiesto dall'enunciato e la decisione e' scritta nell'header: la
 * mancanza di memoria non viene segnalata a parte, e chi deve distinguere
 * chiede insieme_contiene dopo un false (se x non c'e', era la memoria). Qui
 * sotto il main lo fa. L'alternativa era un enum con tre valori (AGGIUNTO,
 * PRESENTE, MEMORIA): piu' esplicito, ma ogni if (insieme_aggiungi(...))
 * diventerebbe un confronto con una costante.
 *
 *     printf '3 5 3 -1 5 8\n' | ./bin/e07
 */
#include <stdio.h>

#include "e07_insieme.h"

int main(void) {
    Insieme *visti = insieme_new();
    if (visti == NULL) {
        fprintf(stderr, "memoria finita\n");
        return 1;
    }

    int x;
    while (scanf("%d", &x) == 1) {
        if (insieme_aggiungi(visti, x)) continue;
        if (!insieme_contiene(visti, x)) {           /* false, e non c'e': la memoria */
            fprintf(stderr, "memoria finita\n");
            insieme_free(visti);
            return 1;
        }
        printf("%d: gia' visto\n", x);
    }

    printf("numeri diversi: %zu\n", insieme_quanti(visti));
    insieme_free(visti);
    return 0;
}
