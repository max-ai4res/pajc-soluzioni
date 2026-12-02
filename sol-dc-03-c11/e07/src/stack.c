/* Lo stack delle mosse: un array che cresce, la cima in fondo. */
#include "stack.h"

#include <stdlib.h>

struct Stack {
    Mossa *dati;
    size_t n, cap;
};

Stack *stack_new(void) {
    Stack *s = malloc(sizeof *s);
    if (s == NULL) return NULL;
    *s = (Stack){ .dati = NULL, .n = 0, .cap = 0 };
    return s;
}

void stack_free(Stack *s) {
    if (s == NULL) return;
    free(s->dati);
    free(s);
}

bool stack_push(Stack *s, Mossa m) {
    if (s->n == s->cap) {
        size_t cap = s->cap == 0 ? 4 : s->cap * 2;
        Mossa *dati = realloc(s->dati, cap * sizeof *dati);
        if (dati == NULL) return false;
        s->dati = dati;
        s->cap = cap;
    }
    s->dati[s->n++] = m;
    return true;
}

bool stack_pop(Stack *s, Mossa *m) {
    if (s->n == 0) return false;
    *m = s->dati[--s->n];
    return true;
}

bool stack_top(const Stack *s, Mossa *m) {
    if (s->n == 0) return false;
    *m = s->dati[s->n - 1];
    return true;
}

size_t stack_quanti(const Stack *s) {
    return s->n;
}
