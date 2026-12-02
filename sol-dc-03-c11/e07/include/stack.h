/* Lo stack delle mosse annullabili: esce per prima l'ultima entrata. */
#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "messaggio.h"

/* Un messaggio messo in attesa: a chi, e con quale istante. */
typedef struct {
    char a[NOME_MAX];
    uint32_t istante;
} Mossa;

typedef struct Stack Stack;      /* tipo opaco */

Stack *stack_new(void);                          /* NULL se manca la memoria */
void   stack_free(Stack *s);                     /* accetta NULL */
bool   stack_push(Stack *s, Mossa m);            /* false se manca la memoria */
bool   stack_pop(Stack *s, Mossa *m);            /* false se e' vuoto */
bool   stack_top(const Stack *s, Mossa *m);      /* come pop, senza togliere */
size_t stack_quanti(const Stack *s);
/* Tutte le operazioni hanno costo costante (push: in media). */

#endif
