/* Il tipo del comparatore con il contesto, comune a tutti i moduli. */
#ifndef CONFRONTO_H
#define CONFRONTO_H

/* Negativo, zero o positivo secondo che a venga prima, insieme o dopo b. */
typedef int (*ConfrontoCtx)(const void *a, const void *b, void *ctx);

#endif
