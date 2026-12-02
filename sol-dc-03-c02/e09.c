/*
 * Esercizio 2.9 - Il mazzo di carte
 *
 * Il modulo: e09_mazzo.h (il contratto, tipo opaco), e09_test.c (le prove),
 * e09_mazzo.c (la forma). I due programmi che lo usano: questo, che
 * distribuisce tre carte a quattro giocatori, ed e09_alta.c, che gioca a
 * "carta piu' alta" fino a esaurire il mazzo.
 *
 * Scelte del contratto:
 * - Carta non e' opaca: e' un dato piccolo (seme e valore da 1 a 10) che
 *   tutti leggono e che si copia, come Messaggio nel capitolo. Opaco e' Mazzo.
 * - L'ordine del mazzo nuovo e' scritto nell'header (in cima l'asso di
 *   denari, in fondo il re di bastoni): "ordinato" senza dire come non e' una
 *   promessa che si possa provare.
 * - mazzo_mescola riceve il valore iniziale del generatore (il parametro si
 *   chiama inizio, perche' in un mazzo "seme" e' gia' denari, coppe, spade,
 *   bastoni) e usa un generatore scritto nel modulo, non rand(): stesso inizio,
 *   stessa mescolata su ogni macchina, e nessuno stato globale da condividere.
 * - mazzo_rimetti restituisce bool: rifiuta una carta che non esiste e una
 *   carta che nel mazzo c'e' gia'. Cosi' "mai due carte uguali, mai piu' di
 *   40" vale sempre, qualunque cosa faccia chi chiama.
 *
 * Le prove non dipendono dal caso: per cinquanta valori iniziali controllano le
 * proprieta' che valgono per ogni mescolata (40 carte pescate, tutte valide e
 * tutte diverse, poi il mazzo e' vuoto; lo stesso inizio da' lo stesso ordine).
 *
 * La forma: un array fisso di 40 carte con la cima in fondo all'array.
 * Pescare e' costante; rimettere in fondo al mazzo fa salire tutte le carte
 * di un posto, lineare. E' la coda ingenua del capitolo girata dall'altra
 * parte: con al piu' 40 carte non pesa, ed e' scritto nell'header.
 *
 * Errore tipico evitato: una mazzo_pesca che restituisce la Carta. A mazzo
 * vuoto dovrebbe inventarne una, e chi chiama la giocherebbe come vera. Qui
 * mazzo_pesca restituisce bool e mette la carta in un parametro d'uscita,
 * come coda_togli, e i programmi guardano sempre l'esito: in questo file il
 * mazzo non puo' finire (12 carte su 40), ma il controllo c'e' lo stesso.
 *
 *     ./bin/e09           (valore iniziale del generatore: 1)
 *     ./bin/e09 2027
 */
#include <stdio.h>
#include <stdlib.h>

#include "e09_mazzo.h"

enum { GIOCATORI = 4, CARTE_A_TESTA = 3 };

int main(int argc, char *argv[]) {
    static const char *const nomi[GIOCATORI] = { "Greta", "Loretta", "Nami", "Max" };
    uint32_t inizio = argc > 1 ? (uint32_t)strtoul(argv[1], NULL, 10) : 1;

    Mazzo *m = mazzo_new();
    if (m == NULL) {
        fprintf(stderr, "memoria finita\n");
        return 1;
    }
    mazzo_mescola(m, inizio);

    /* una carta a testa per tre giri, come si fa al tavolo */
    Carta mano[GIOCATORI][CARTE_A_TESTA];
    for (size_t giro = 0; giro < CARTE_A_TESTA; giro++) {
        for (size_t g = 0; g < GIOCATORI; g++) {
            if (!mazzo_pesca(m, &mano[g][giro])) {
                fprintf(stderr, "il mazzo e' finito\n");
                mazzo_free(m);
                return 1;
            }
        }
    }

    for (size_t g = 0; g < GIOCATORI; g++) {
        printf("%-8s", nomi[g]);
        for (size_t i = 0; i < CARTE_A_TESTA; i++) {
            printf("%s", i == 0 ? "" : ", ");
            carta_stampa(mano[g][i], stdout);
        }
        printf("\n");
    }
    printf("nel mazzo restano %zu carte\n", mazzo_quante(m));

    /* a fine mano le carte tornano in fondo al mazzo */
    for (size_t g = 0; g < GIOCATORI; g++) {
        for (size_t i = 0; i < CARTE_A_TESTA; i++) {
            if (!mazzo_rimetti(m, mano[g][i])) {
                fprintf(stderr, "carta rifiutata dal mazzo\n");
                mazzo_free(m);
                return 1;
            }
        }
    }
    printf("rimesse le carte: %zu\n", mazzo_quante(m));

    mazzo_free(m);
    return 0;
}
