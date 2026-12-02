/* e07_test.c: le prove dell'Insieme, scritte guardando solo e07_insieme.h.
 * Controllano che cosa c'e' e quanti sono, mai in che posizione: per questo
 * valgono identiche per e07_insieme.c (array non ordinato) e per e08_insieme.c
 * (array ordinato), e il Makefile le collega a tutti e due. */
#include <assert.h>
#include <limits.h>
#include <stdio.h>

#include "e07_insieme.h"

int main(void) {
    Insieme *s = insieme_new();
    assert(s != NULL);
    assert(insieme_quanti(s) == 0);
    assert(!insieme_contiene(s, 0));                 /* vuoto: non contiene niente */
    assert(!insieme_togli(s, 0));                    /* e non c'e' niente da togliere */

    assert(insieme_aggiungi(s, 5));
    assert(insieme_aggiungi(s, 3));
    assert(insieme_aggiungi(s, 8));
    assert(insieme_quanti(s) == 3);
    assert(insieme_contiene(s, 5) && insieme_contiene(s, 3) && insieme_contiene(s, 8));
    assert(!insieme_contiene(s, 4));

    assert(!insieme_aggiungi(s, 3));                 /* c'era gia': false... */
    assert(insieme_quanti(s) == 3);                  /* ...e niente ripetizioni */
    assert(insieme_contiene(s, 3));                  /* dopo il false: era un doppione */

    /* nessun valore e' speciale */
    assert(insieme_aggiungi(s, 0));
    assert(insieme_aggiungi(s, -1));
    assert(insieme_aggiungi(s, INT_MIN));
    assert(insieme_aggiungi(s, INT_MAX));
    assert(insieme_contiene(s, 0) && insieme_contiene(s, -1));
    assert(insieme_contiene(s, INT_MIN) && insieme_contiene(s, INT_MAX));
    assert(insieme_quanti(s) == 7);

    assert(insieme_togli(s, 3));                     /* uno in mezzo */
    assert(!insieme_contiene(s, 3));
    assert(insieme_quanti(s) == 6);
    assert(!insieme_togli(s, 3));                    /* due volte no */
    assert(insieme_quanti(s) == 6);
    assert(insieme_contiene(s, 5) && insieme_contiene(s, 8));    /* gli altri restano */
    assert(insieme_togli(s, INT_MIN));               /* il piu' piccolo */
    assert(insieme_togli(s, INT_MAX));               /* il piu' grande */
    assert(insieme_contiene(s, -1) && insieme_contiene(s, 0));
    assert(insieme_aggiungi(s, 3));                  /* tolto, si puo' rimettere */
    assert(insieme_quanti(s) == 5);

    assert(insieme_togli(s, 5) && insieme_togli(s, 3) && insieme_togli(s, 8));
    assert(insieme_togli(s, 0) && insieme_togli(s, -1));
    assert(insieme_quanti(s) == 0);                  /* di nuovo vuoto */
    assert(!insieme_contiene(s, 5));

    /* mille elementi in ordine sparso: deve crescere (7919 e 1000 sono primi
     * fra loro, quindi i * 7919 % 1000 passa una volta da ogni numero) */
    for (int i = 0; i < 1000; i++) assert(insieme_aggiungi(s, i * 7919 % 1000));
    assert(insieme_quanti(s) == 1000);
    for (int i = 0; i < 1000; i++) {
        assert(insieme_contiene(s, i));
        assert(!insieme_aggiungi(s, i));
    }
    assert(!insieme_contiene(s, -1) && !insieme_contiene(s, 1000));
    assert(insieme_quanti(s) == 1000);

    for (int i = 0; i < 1000; i += 2) assert(insieme_togli(s, i));   /* via i pari */
    assert(insieme_quanti(s) == 500);
    for (int i = 0; i < 1000; i++) assert(insieme_contiene(s, i) == (i % 2 == 1));

    insieme_free(s);                                 /* con 500 elementi dentro */
    insieme_free(NULL);                              /* promesso: non fa niente */
    printf("test dell'insieme: tutto bene\n");
    return 0;
}
