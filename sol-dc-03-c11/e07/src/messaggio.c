/* Il messaggio: creazione e liberazione. */
#include "messaggio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool messaggio_crea(Messaggio *m, uint32_t istante, const char *da, const char *a,
                    const char *testo) {
    char *copia = malloc(strlen(testo) + 1);
    if (copia == NULL) return false;
    strcpy(copia, testo);
    m->istante = istante;
    snprintf(m->da, sizeof m->da, "%s", da);
    snprintf(m->a, sizeof m->a, "%s", a);
    m->testo = copia;
    return true;
}

void messaggio_libera(Messaggio *m) {
    free(m->testo);
    m->testo = NULL;
}

Messaggio *messaggio_new(uint32_t istante, const char *da, const char *a,
                         const char *testo) {
    Messaggio *m = malloc(sizeof *m);
    if (m == NULL) return NULL;
    if (!messaggio_crea(m, istante, da, a, testo)) {
        free(m);
        return NULL;
    }
    return m;
}

void messaggio_free(void *m) {
    if (m == NULL) return;
    messaggio_libera(m);
    free(m);
}
