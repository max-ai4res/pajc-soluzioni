/* Le prove dell'archivio in byte: andata e ritorno, e i file che non vanno. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "binario.h"

static const char *PERCORSO = "test_binario.tmp";

int main(void) {
    FILE *f = fopen(PERCORSO, "wb");
    assert(f != NULL);
    Intestazione i = { .orologio = 7, .utenti = 1, .messaggi = 2 };
    Messaggio m1 = { .istante = 2, .da = "Greta", .a = "Loretta", .testo = "porta il libro" };
    Messaggio m2 = { .istante = 0x01020304, .da = "Max", .a = "Greta", .testo = "" };
    assert(binario_scrivi_intestazione(f, &i));
    assert(binario_scrivi_utente(f, "Greta", 3));
    assert(binario_scrivi_messaggio(f, 'A', &m1));
    assert(binario_scrivi_messaggio(f, 'S', &m2));
    assert(ftell(f) == 20 + 20 + (39 + 14) + 39);        /* la mappa dell'header */
    assert(fclose(f) == 0);

    f = fopen(PERCORSO, "rb");
    Intestazione j;
    char nome[NOME_MAX];
    uint32_t scritti;
    Voce v;
    assert(binario_leggi_intestazione(f, &j) == BIN_OK);
    assert(j.orologio == 7 && j.utenti == 1 && j.messaggi == 2);
    assert(binario_leggi_utente(f, nome, &scritti) && scritti == 3);
    assert(strcmp(nome, "Greta") == 0);
    assert(binario_leggi_messaggio(f, &v) && v.tipo == 'A' && v.numero == 2);
    assert(strcmp(v.testo, "porta il libro") == 0 && strcmp(v.a, "Loretta") == 0);
    assert(binario_leggi_messaggio(f, &v) && v.tipo == 'S' && v.numero == 0x01020304);
    assert(v.testo[0] == '\0');                          /* il testo vuoto e' lecito */
    assert(!binario_leggi_messaggio(f, &v));             /* il file e' finito */
    fclose(f);

    f = fopen(PERCORSO, "rb");                           /* l'ordine dei byte */
    unsigned char b[12];
    assert(fread(b, 1, 12, f) == 12);
    assert(b[0] == 'D' && b[3] == 'O' && b[4] == 0 && b[5] == 1);
    assert(b[8] == 0 && b[9] == 0 && b[10] == 0 && b[11] == 7);
    fclose(f);

    f = fopen(PERCORSO, "wb");                           /* non e' un archivio */
    fputs("lista della spesa", f);
    fclose(f);
    f = fopen(PERCORSO, "rb");
    assert(binario_leggi_intestazione(f, &j) == BIN_NON_ARCHIVIO);
    fclose(f);

    f = fopen(PERCORSO, "wb");                           /* una versione futura */
    fwrite("DEPO\0\2\0\0", 1, 8, f);
    fclose(f);
    f = fopen(PERCORSO, "rb");
    assert(binario_leggi_intestazione(f, &j) == BIN_VERSIONE);
    fclose(f);

    f = fopen(PERCORSO, "wb");                           /* troncato a meta' */
    fwrite("DEPO\0\1\0\0\0\0", 1, 10, f);
    fclose(f);
    f = fopen(PERCORSO, "rb");
    assert(binario_leggi_intestazione(f, &j) == BIN_TRONCATO);
    fclose(f);

    remove(PERCORSO);
    printf("test_binario: tutto bene\n");
    return 0;
}
