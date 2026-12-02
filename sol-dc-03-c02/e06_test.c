/* e06_test.c: le prove del Contatore, scritte guardando solo e06_contatore.h */
#include <assert.h>
#include <stdio.h>

#include "e06_contatore.h"

int main(void) {
    Contatore *c = contatore_new();
    assert(c != NULL);
    assert(contatore_diverse(c) == 0);
    assert(contatore_quante(c, "ciao") == 0);        /* mai contata: zero */

    assert(contatore_conta(c, "ciao"));
    assert(contatore_conta(c, "mondo"));
    assert(contatore_conta(c, "ciao"));
    assert(contatore_quante(c, "ciao") == 2);
    assert(contatore_quante(c, "mondo") == 1);
    assert(contatore_quante(c, "cia") == 0);         /* un prefisso e' un'altra parola */
    assert(contatore_diverse(c) == 2);

    assert(contatore_conta(c, "Ciao"));              /* la maiuscola distingue */
    assert(contatore_quante(c, "Ciao") == 1);
    assert(contatore_quante(c, "ciao") == 2);
    assert(contatore_conta(c, ""));                  /* la parola vuota e' una parola */
    assert(contatore_quante(c, "") == 1);
    assert(contatore_diverse(c) == 4);

    /* la parola viene copiata: lo stesso buffer, riusato, non confonde le voci */
    char buf[16];
    snprintf(buf, sizeof buf, "greta");
    assert(contatore_conta(c, buf));
    snprintf(buf, sizeof buf, "nami");
    assert(contatore_conta(c, buf));
    assert(contatore_conta(c, buf));
    snprintf(buf, sizeof buf, "sporco");             /* mai contata */
    assert(contatore_quante(c, "greta") == 1);
    assert(contatore_quante(c, "nami") == 2);
    assert(contatore_quante(c, "sporco") == 0);
    assert(contatore_diverse(c) == 6);

    /* mille parole diverse, due volte ciascuna: deve crescere */
    for (int giro = 0; giro < 2; giro++) {
        for (int i = 0; i < 1000; i++) {
            snprintf(buf, sizeof buf, "p%d", i);
            assert(contatore_conta(c, buf));
        }
    }
    assert(contatore_diverse(c) == 1006);
    assert(contatore_quante(c, "p0") == 2);
    assert(contatore_quante(c, "p999") == 2);
    assert(contatore_quante(c, "p1000") == 0);
    assert(contatore_quante(c, "ciao") == 2);        /* le prime sono ancora li' */

    contatore_free(c);                               /* libera anche le 1006 copie */
    contatore_free(NULL);                            /* promesso: non fa niente */
    printf("e06_test: tutto bene\n");
    return 0;
}
