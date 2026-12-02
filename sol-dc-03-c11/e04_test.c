/* e04_test.c: le prove dell'indice, scritte guardando solo e04_indice.h.
 * L'indice si puo' osservare in un modo solo, scrivendolo: le prove lo
 * scrivono in un file provvisorio (tmpfile, che sparisce alla chiusura) e
 * confrontano cio' che rileggono con il testo atteso. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "e04_indice.h"

/* l'indice, scritto e riletto, deve essere esattamente il testo atteso */
static void scritto_cosi(const Indice *ix, const char *atteso) {
    FILE *f = tmpfile();
    assert(f != NULL);
    assert(indice_scrivi(ix, f));
    rewind(f);
    char letto[1024];
    size_t n = fread(letto, 1, sizeof letto - 1, f);
    letto[n] = '\0';
    fclose(f);
    assert(strcmp(letto, atteso) == 0);
}

int main(void) {
    Indice *ix = indice_new();
    assert(ix != NULL);
    assert(indice_voci(ix) == 0);
    scritto_cosi(ix, "");                            /* vuoto: un file vuoto */

    /* una voce, una riga */
    assert(indice_aggiungi(ix, "lista", 3));
    assert(indice_voci(ix) == 1);
    scritto_cosi(ix, "lista: 3\n");

    /* l'errore tipico: la stessa riga piu' volte da' un numero solo */
    assert(indice_aggiungi(ix, "lista", 3));
    assert(indice_aggiungi(ix, "lista", 3));
    assert(indice_voci(ix) == 1);
    scritto_cosi(ix, "lista: 3\n");

    /* altre righe: in fondo, in ordine */
    assert(indice_aggiungi(ix, "lista", 5));
    assert(indice_aggiungi(ix, "lista", 12));
    assert(indice_aggiungi(ix, "lista", 12));
    scritto_cosi(ix, "lista: 3, 5, 12\n");

    /* le voci in ordine alfabetico: in testa, in coda, in mezzo */
    assert(indice_aggiungi(ix, "anello", 7));        /* davanti a tutte */
    assert(indice_aggiungi(ix, "stack", 1));         /* dopo tutte */
    assert(indice_aggiungi(ix, "nodo", 9));          /* in mezzo */
    assert(indice_voci(ix) == 4);
    scritto_cosi(ix, "anello: 7\nlista: 3, 5, 12\nnodo: 9\nstack: 1\n");

    /* una parola che e' l'inizio di un'altra e' un'altra voce, e viene prima */
    assert(indice_aggiungi(ix, "list", 2));
    assert(indice_aggiungi(ix, "liste", 2));
    assert(indice_voci(ix) == 6);
    scritto_cosi(ix, "anello: 7\nlist: 2\nlista: 3, 5, 12\nliste: 2\nnodo: 9\nstack: 1\n");

    /* le righe di voci diverse non si mescolano */
    assert(indice_aggiungi(ix, "anello", 12));
    assert(indice_aggiungi(ix, "nodo", 12));
    assert(indice_aggiungi(ix, "nodo", 12));
    scritto_cosi(ix, "anello: 7, 12\nlist: 2\nlista: 3, 5, 12\nliste: 2\nnodo: 9, 12\n"
                     "stack: 1\n");

    /* l'indice copia la parola: il buffer di chi chiama puo' cambiare */
    char parola[16] = "coda";
    assert(indice_aggiungi(ix, parola, 4));
    strcpy(parola, "zzzz");
    scritto_cosi(ix, "anello: 7, 12\ncoda: 4\nlist: 2\nlista: 3, 5, 12\nliste: 2\n"
                     "nodo: 9, 12\nstack: 1\n");

    /* tante voci e tante righe, per AddressSanitizer e leaks */
    for (size_t riga = 1; riga <= 200; riga++)
        for (int k = 0; k < 50; k++) {
            snprintf(parola, sizeof parola, "voce%02d", (k * 7) % 50);   /* in disordine */
            assert(indice_aggiungi(ix, parola, riga));
            assert(indice_aggiungi(ix, parola, riga));                   /* due volte */
        }
    assert(indice_voci(ix) == 57);

    indice_free(ix);                                 /* con tutto dentro */
    indice_free(NULL);                               /* promesso: non fa niente */
    printf("test dell'indice: tutto bene\n");
    return 0;
}
