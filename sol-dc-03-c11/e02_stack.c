/* e02_stack.c: lo stack di stringhe, su un array di puntatori che cresce per
 * raddoppio; la cima sta in fondo, in dati[n - 1]. Il contratto e' nell'header. */
#include "e02_stack.h"

#include <stdlib.h>

struct Stack {
    char **dati;                 /* i puntatori alle stringhe, che sono dello stack */
    size_t n, cap;
};

Stack *stack_new(void) {
    Stack *s = malloc(sizeof *s);
    if (s == NULL) return NULL;
    *s = (Stack){ .dati = NULL, .n = 0, .cap = 0 };
    return s;
}

void stack_svuota(Stack *s) {
    /* una per una: azzerare n e basta le perderebbe tutte */
    for (size_t i = 0; i < s->n; i++) free(s->dati[i]);
    s->n = 0;
}

void stack_free(Stack *s) {
    if (s == NULL) return;
    stack_svuota(s);             /* prima le stringhe... */
    free(s->dati);               /* ...poi l'array dei puntatori... */
    free(s);                     /* ...poi la struttura */
}

bool stack_push(Stack *s, char *stringa) {
    if (s->n == s->cap) {
        size_t cap = s->cap == 0 ? 4 : s->cap * 2;
        char **dati = realloc(s->dati, cap * sizeof *dati);
        if (dati == NULL) return false;          /* la stringa resta di chi chiama */
        s->dati = dati;
        s->cap = cap;
    }
    s->dati[s->n++] = stringa;
    return true;
}

char *stack_pop(Stack *s) {
    if (s->n == 0) return NULL;
    return s->dati[--s->n];      /* prima si decrementa, poi si legge */
}

const char *stack_top(const Stack *s) {
    return s->n == 0 ? NULL : s->dati[s->n - 1];
}

const char *stack_prendi(const Stack *s, size_t i) {
    return i < s->n ? s->dati[i] : NULL;
}

size_t stack_quanti(const Stack *s) {
    return s->n;
}
