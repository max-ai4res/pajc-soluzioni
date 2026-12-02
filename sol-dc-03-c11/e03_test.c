/* e03_test.c: le prove della stampante, scritte guardando solo
 * e03_stampante.h. Il punto delicato e' annulla: toglie dal mezzo, dalla
 * testa e dalla coda di una fila, e dopo ogni caso il conteggio e l'ordine
 * d'uscita devono essere quelli giusti. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "e03_stampante.h"

/* la visita che mette in fila i nomi: "a b c " */
static void raccogli(const Lavoro *lavoro, void *ctx) {
    char *testo = ctx;
    strcat(testo, lavoro->nome);
    strcat(testo, " ");
}

static void ordine_atteso(const Stampante *s, const char *atteso) {
    char testo[256] = "";
    stampante_per_ognuno(s, raccogli, testo);
    assert(strcmp(testo, atteso) == 0);
}

static void esce(Stampante *s, const char *nome, size_t attesa) {
    Lavoro l;
    assert(stampante_stampa(s, &l));
    assert(strcmp(l.nome, nome) == 0);
    assert(l.attesa == attesa);
}

int main(void) {
    Stampante *s = stampante_new();
    assert(s != NULL);
    Lavoro l = { .nome = "intatto", .pagine = 7 };

    /* vuota */
    assert(stampante_in_attesa(s) == 0);
    assert(!stampante_stampa(s, &l));
    assert(!stampante_annulla(s, "tesi", &l));
    assert(strcmp(l.nome, "intatto") == 0 && l.pagine == 7);    /* non toccato */
    assert(stampante_stampati(s, ALTA) == 0);
    assert(stampante_attesa_media(s, ALTA) == 0.0);
    ordine_atteso(s, "");

    /* la priorita' prima, poi l'eta' */
    assert(stampante_invia(s, NORMALE, "n1", 1) == INVIO_OK);
    assert(stampante_invia(s, BASSA, "b1", 2) == INVIO_OK);
    assert(stampante_invia(s, ALTA, "a1", 3) == INVIO_OK);
    assert(stampante_invia(s, NORMALE, "n2", 4) == INVIO_OK);
    assert(stampante_invia(s, ALTA, "a2", 5) == INVIO_OK);
    assert(stampante_in_attesa(s) == 5);
    ordine_atteso(s, "a1 a2 n1 n2 b1 ");

    /* i rifiuti lasciano tutto com'era */
    assert(stampante_invia(s, BASSA, "n1", 9) == INVIO_DOPPIO);   /* anche in un'altra fila */
    assert(stampante_invia(s, ALTA, "", 1) == INVIO_NOME);
    assert(stampante_invia(s, ALTA, "un-nome-di-trentadue-caratteri-x", 1) == INVIO_NOME);
    assert(stampante_invia(s, ALTA, "un-nome-di-trentuno-caratteri-x", 1) == INVIO_OK);
    assert(stampante_annulla(s, "un-nome-di-trentuno-caratteri-x", &l));
    assert(stampante_in_attesa(s) == 5);
    ordine_atteso(s, "a1 a2 n1 n2 b1 ");

    /* stampa: copia il lavoro e dice l'attesa */
    assert(stampante_stampa(s, &l));
    assert(strcmp(l.nome, "a1") == 0 && l.pagine == 3 && l.priorita == ALTA && l.attesa == 0);
    assert(stampante_in_attesa(s) == 4);

    /* un lavoro urgente arrivato dopo passa davanti a quelli normali */
    assert(stampante_invia(s, ALTA, "a3", 1) == INVIO_OK);
    ordine_atteso(s, "a2 a3 n1 n2 b1 ");
    esce(s, "a2", 1);            /* inviato a 0 stampati, esce dopo a1 */
    esce(s, "a3", 1);            /* inviato a 1 stampato, esce dopo a2 */
    esce(s, "n1", 3);
    assert(stampante_stampati(s, ALTA) == 3);
    assert(stampante_attesa_media(s, ALTA) == 2.0 / 3.0);
    assert(stampante_stampati(s, NORMALE) == 1 && stampante_attesa_media(s, NORMALE) == 3.0);
    assert(stampante_stampati(s, BASSA) == 0 && stampante_attesa_media(s, BASSA) == 0.0);

    /* annulla: dalla testa, dal mezzo e dalla coda di una fila */
    assert(stampante_invia(s, NORMALE, "n3", 1) == INVIO_OK);
    assert(stampante_invia(s, NORMALE, "n4", 1) == INVIO_OK);
    assert(stampante_invia(s, NORMALE, "n5", 1) == INVIO_OK);
    ordine_atteso(s, "n2 n3 n4 n5 b1 ");
    assert(stampante_annulla(s, "n4", &l));                      /* dal mezzo */
    assert(strcmp(l.nome, "n4") == 0 && l.priorita == NORMALE);
    ordine_atteso(s, "n2 n3 n5 b1 ");
    assert(stampante_annulla(s, "n2", &l));                      /* dalla testa */
    ordine_atteso(s, "n3 n5 b1 ");
    assert(stampante_annulla(s, "n5", &l));                      /* dalla coda... */
    ordine_atteso(s, "n3 b1 ");
    assert(stampante_invia(s, NORMALE, "n6", 1) == INVIO_OK);    /* ...che resta buona */
    ordine_atteso(s, "n3 n6 b1 ");
    assert(stampante_in_attesa(s) == 3);
    assert(!stampante_annulla(s, "n4", &l));                     /* due volte no */
    assert(!stampante_annulla(s, "a1", &l));                     /* gia' stampato */
    assert(stampante_stampati(s, NORMALE) == 1);                 /* annullare non e' stampare */

    /* annullare l'unico lavoro di una fila la lascia vuota e utilizzabile */
    assert(stampante_annulla(s, "b1", &l));
    ordine_atteso(s, "n3 n6 ");
    assert(stampante_invia(s, BASSA, "b2", 1) == INVIO_OK);
    assert(stampante_invia(s, BASSA, "b1", 1) == INVIO_OK);      /* il nome e' di nuovo libero */
    ordine_atteso(s, "n3 n6 b2 b1 ");

    /* fino in fondo, e poi vuota davvero */
    esce(s, "n3", 0);            /* inviato con 4 stampati, esce per primo */
    esce(s, "n6", 1);
    esce(s, "b2", 2);
    esce(s, "b1", 3);
    assert(stampante_in_attesa(s) == 0);
    assert(!stampante_stampa(s, &l));
    ordine_atteso(s, "");
    assert(stampante_stampati(s, BASSA) == 2 && stampante_attesa_media(s, BASSA) == 2.5);

    /* liberata con lavori dentro, in tutte e tre le file */
    assert(stampante_invia(s, ALTA, "x", 1) == INVIO_OK);
    assert(stampante_invia(s, NORMALE, "y", 1) == INVIO_OK);
    assert(stampante_invia(s, BASSA, "z", 1) == INVIO_OK);
    stampante_free(s);
    stampante_free(NULL);                                        /* promesso: non fa niente */
    printf("test della stampante: tutto bene\n");
    return 0;
}
