/* Le prove della storia: l'ordine, la ricerca per istante, il taglio, i confronti. */
#include <assert.h>
#include <stdio.h>

#include "storia.h"

int main(void) {
    Storia *s = storia_new();
    assert(s != NULL && storia_quanti(s) == 0);
    assert(storia_da(s, 5) == 0 && storia_prendi(s, 0) == NULL);

    /* mille messaggi con istanti 2, 4, ... 2000, inseriti in ordine sparso */
    for (uint32_t k = 0; k < 1000; k++) {
        uint32_t istante = 2 * ((k * 387) % 1000 + 1);       /* 387 e 1000 sono coprimi */
        Messaggio *m = messaggio_new(istante, "Greta", "Nami", "prova");
        assert(m != NULL && storia_aggiungi(s, m));
    }
    assert(storia_quanti(s) == 1000);
    for (size_t i = 0; i < 1000; i++)                        /* si leggono in ordine */
        assert(storia_prendi(s, i)->istante == 2 * (i + 1));

    assert(storia_da(s, 1) == 0);                            /* prima di tutti */
    assert(storia_da(s, 500) == 249);                        /* c'e': e' lui */
    assert(storia_da(s, 501) == 250);                        /* non c'e': il successivo */
    assert(storia_da(s, 2000) == 999);
    assert(storia_da(s, 2001) == 1000);                      /* dopo tutti */

    long prima = storia_confronti();
    storia_da(s, 1234);
    assert(storia_confronti() - prima <= 10);                /* 2^10 = 1024 */

    assert(storia_taglia(s, 1001) == 500);                   /* via i primi 500 */
    assert(storia_quanti(s) == 500 && storia_prendi(s, 0)->istante == 1002);
    assert(storia_taglia(s, 1001) == 0);
    storia_free(s);                                          /* libera gli altri 500 */
    printf("test_storia: tutto bene\n");
    return 0;
}
