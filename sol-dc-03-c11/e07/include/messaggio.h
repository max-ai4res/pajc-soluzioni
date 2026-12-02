/* Il messaggio: il tipo che i moduli di deposito si passano. */
#ifndef MESSAGGIO_H
#define MESSAGGIO_H

#include <stdbool.h>
#include <stdint.h>

#define NOME_MAX 16

typedef struct {
    uint32_t istante;            /* numero d'ordine: 1, 2, 3... */
    char da[NOME_MAX];
    char a[NOME_MAX];
    char *testo;                 /* sullo heap; e' di chi possiede il messaggio */
} Messaggio;

/* Riempie *m copiando i tre testi. false se manca la memoria. */
bool messaggio_crea(Messaggio *m, uint32_t istante, const char *da, const char *a,
                    const char *testo);

/* Libera il testo. Dopo, il messaggio non si usa piu'. */
void messaggio_libera(Messaggio *m);

/* Un messaggio sullo heap, o NULL. E' del chiamante: messaggio_free. */
Messaggio *messaggio_new(uint32_t istante, const char *da, const char *a,
                         const char *testo);

/* Libera il testo e il messaggio. Ha la firma di una Libera. */
void messaggio_free(void *m);

#endif
