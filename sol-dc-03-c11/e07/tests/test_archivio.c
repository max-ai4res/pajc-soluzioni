/* Le prove dell'archivio: si scrive in un file provvisorio e si rilegge. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "archivio.h"

int main(void) {
    const char *percorso = "test_archivio.tmp";
    FILE *f = fopen(percorso, "w");
    assert(f != NULL);
    Messaggio m = { .istante = 2, .da = "Greta", .a = "Loretta",
                    .testo = "porta il libro; e la penna" };
    assert(archivio_scrivi_intestazione(f));
    assert(archivio_scrivi_orologio(f, 7));
    assert(archivio_scrivi_utente(f, "Greta", 3));
    assert(archivio_scrivi_messaggio(f, 'A', &m));
    fputs("A;tre;Max;Nami;istante non numerico\n", f);      /* righe rovinate */
    fputs("X;1;Max;Nami;tipo sconosciuto\n", f);
    fputs("U;Nami\n", f);
    fputs("\n", f);
    fputs("S;5;Max;Greta;ultima, senza a capo", f);
    assert(fclose(f) == 0);

    f = fopen(percorso, "r");
    assert(f != NULL && archivio_leggi_intestazione(f));
    Voce v;
    assert(archivio_leggi_voce(f, &v) == VOCE_OK && v.tipo == 'O' && v.numero == 7);
    assert(archivio_leggi_voce(f, &v) == VOCE_OK && v.tipo == 'U' && v.numero == 3);
    assert(strcmp(v.da, "Greta") == 0);
    assert(archivio_leggi_voce(f, &v) == VOCE_OK && v.tipo == 'A' && v.numero == 2);
    assert(strcmp(v.a, "Loretta") == 0);
    assert(strcmp(v.testo, "porta il libro; e la penna") == 0);    /* il ; nel testo */
    for (int i = 0; i < 4; i++) assert(archivio_leggi_voce(f, &v) == VOCE_ROVINATA);
    assert(archivio_leggi_voce(f, &v) == VOCE_OK && v.tipo == 'S');
    assert(strcmp(v.testo, "ultima, senza a capo") == 0);
    assert(archivio_leggi_voce(f, &v) == VOCE_FINE);
    fclose(f);

    f = fopen(percorso, "w");                    /* un file che non e' un archivio */
    fputs("lista della spesa\n", f);
    fclose(f);
    f = fopen(percorso, "r");
    assert(!archivio_leggi_intestazione(f));
    fclose(f);
    remove(percorso);
    printf("test_archivio: tutto bene\n");
    return 0;
}
