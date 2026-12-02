/* e08_confronti.h: lo strumento di misura del problema 2.8.
 * Non fa parte del contratto dell'insieme (e07_insieme.h resta com'e'): e' una
 * funzione in piu' che i due sorgenti, e07_insieme.c ed e08_insieme.c,
 * definiscono entrambi, e che include solo chi vuole misurare. */
#ifndef E08_CONFRONTI_H
#define E08_CONFRONTI_H

#include <stddef.h>

/* Quanti confronti fra un elemento dell'insieme e un valore cercato ha fatto
 * il modulo dall'avvio del programma, sommati su tutti gli insiemi. Per
 * misurare un tratto si fa la differenza fra due letture. Costo: costante. */
size_t insieme_confronti(void);

#endif /* E08_CONFRONTI_H */
