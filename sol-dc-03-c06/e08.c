/*
 * Esercizio 6.8 - La doppia, per qualunque tipo
 *
 * Una lista doppia con sentinella i cui nodi tengono un void *, con tipo
 * opaco, inserimento in testa e in coda e un iteratore a due versi. Il modulo
 * e' in tre file: il contratto (e08_doppia.h), l'implementazione
 * (e08_doppia.c) e le prove (e08_test.c, `make test`). Questo main legge
 * parole dallo standard input, le tiene nella lista, la percorre in avanti
 * togliendo quelle piu' corte di quattro lettere e la stampa all'indietro.
 *
 *     printf 'il gatto e la volpe sul tetto\n' | ./bin/e08
 *
 * Scelte. L'iteratore non sta SU un elemento ma FRA due, come il cursore in
 * una riga di testo (e' il ListIterator di Java): iter_prossimo restituisce
 * l'elemento dopo e lo scavalca, iter_precedente quello prima. Cosi' i due
 * versi si mescolano senza ambiguita', e "prima del primo" e "dopo l'ultimo"
 * sono due posizioni come le altre; la sentinella, che chi usa il modulo non
 * vede, e' il nodo su cui i due giri si fermano. L'iteratore ricorda anche
 * l'ultimo nodo restituito, perche' e' quello che iter_togli deve togliere:
 * senza un elemento appena restituito iter_togli non fa niente.
 * iter_togli CONSEGNA il dato, come lista_togli_primo e lista_stacca nel
 * capitolo: chi lo riceve ne risponde, e qui lo libera subito con free. Una
 * funzione sola serve cosi' sia alle liste che possiedono i dati sia a quelle
 * che li hanno in prestito. Il main vede solo l'header: nessun nodo, nessun
 * prec, nessun next.
 *
 * Errore tipico evitato: liberare il nodo su cui sta l'iteratore. Dopo un
 * iter_precedente il segnaposto indica proprio il nodo appena restituito; se
 * iter_togli lo liberasse e basta, la chiamata successiva leggerebbe un
 * blocco liberato. iter_togli sposta il segnaposto sul nodo vicino PRIMA
 * della free: con la sentinella un vicino c'e' sempre, anche quando si toglie
 * l'unico elemento. Le prove tolgono il primo, l'ultimo, l'unico e tutti, nei
 * due versi, e continuano il giro dopo ogni rimozione.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "e08_doppia.h"

#define MINIMO 4                 /* le parole piu' corte di cosi' se ne vanno */

/* una copia di s sullo heap, o NULL (strdup non e' C17) */
static char *str_dup(const char *s) {
    size_t lung = strlen(s) + 1;
    char *copia = malloc(lung);
    if (copia != NULL) memcpy(copia, s, lung);
    return copia;
}

int main(void) {
    ListaD *parole = listad_new(free);           /* le copie sono della lista */
    if (parole == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 1;
    }

    char parola[64];
    while (scanf("%63s", parola) == 1) {
        char *copia = str_dup(parola);
        if (copia == NULL || !listad_in_coda(parole, copia)) {
            free(copia);                         /* non e' entrata: e' ancora nostra */
            fprintf(stderr, "memoria esaurita\n");
            listad_free(parole);
            return 1;
        }
    }
    printf("lette: %zu\n", listad_quanti(parole));

    /* in avanti, togliendo le corte: il giro continua dopo ogni rimozione */
    size_t tolte = 0;
    const char *p;
    ListaDIter it = listad_iter(parole);
    while ((p = iter_prossimo(&it)) != NULL) {
        if (strlen(p) < MINIMO) {
            free(iter_togli(&it));               /* consegnata: la liberiamo noi */
            tolte++;                             /* da qui p non vale piu' */
        }
    }
    printf("tolte: %zu (meno di %d lettere)\n", tolte, MINIMO);

    /* all'indietro: l'iteratore e' arrivato in fondo, basta tornare */
    printf("all'indietro:");
    while ((p = iter_precedente(&it)) != NULL) printf(" %s", p);
    printf("\n");
    printf("restano: %zu\n", listad_quanti(parole));

    listad_free(parole);                         /* nodi e parole rimaste */
    return 0;
}
