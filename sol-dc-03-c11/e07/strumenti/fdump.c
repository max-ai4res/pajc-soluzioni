/* fdump: stampa un file in esadecimale, sedici byte per riga. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define PER_RIGA 16

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "uso: fdump file [quanti]\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (f == NULL) {
        perror(argv[1]);
        return 1;
    }
    long limite = argc > 2 ? atol(argv[2]) : -1;         /* -1: tutto il file */
    unsigned char riga[PER_RIGA];
    long offset = 0;
    size_t letti;
    while ((letti = fread(riga, 1, PER_RIGA, f)) > 0) {
        if (limite >= 0 && offset + (long)letti > limite) letti = (size_t)(limite - offset);
        if (letti == 0) break;
        printf("%08lx ", (unsigned long)offset);         /* dove siamo */
        for (size_t i = 0; i < PER_RIGA; i++) {
            if (i % 4 == 0) printf(" ");
            if (i < letti) printf("%02x ", riga[i]);     /* il byte, in due cifre */
            else printf("   ");
        }
        printf(" |");
        for (size_t i = 0; i < letti; i++)               /* gli stessi, in lettere */
            putchar(isprint(riga[i]) ? riga[i] : '.');
        printf("|\n");
        offset += (long)letti;
    }
    fclose(f);
    return 0;
}
