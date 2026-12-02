/* e02_test.c: le prove dello stack di stringhe, scritte guardando solo
 * e02_stack.h. Le stringhe sono tutte sullo heap, come chiede il contratto:
 * con AddressSanitizer (make asan) o con leaks si vede anche che nessuna
 * resta in giro e che nessuna viene liberata due volte. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "e02_stack.h"

/* una copia sullo heap: e' di chi chiama */
static char *copia(const char *s) {
    char *c = malloc(strlen(s) + 1);
    assert(c != NULL);
    strcpy(c, s);
    return c;
}

int main(void) {
    Stack *s = stack_new();
    assert(s != NULL);
    assert(stack_quanti(s) == 0);
    assert(stack_pop(s) == NULL);                    /* vuoto: niente da togliere */
    assert(stack_top(s) == NULL);
    assert(stack_prendi(s, 0) == NULL);

    assert(stack_push(s, copia("uno")));
    assert(stack_push(s, copia("due")));
    assert(stack_push(s, copia("tre")));
    assert(stack_quanti(s) == 3);
    assert(strcmp(stack_top(s), "tre") == 0);        /* l'ultima entrata */
    assert(stack_quanti(s) == 3);                    /* top non toglie */
    assert(strcmp(stack_prendi(s, 0), "uno") == 0);  /* 0 e' il fondo */
    assert(strcmp(stack_prendi(s, 2), "tre") == 0);
    assert(stack_prendi(s, 3) == NULL);

    char *p = stack_pop(s);                          /* ora e' nostra */
    assert(strcmp(p, "tre") == 0);
    assert(stack_quanti(s) == 2);
    assert(strcmp(stack_top(s), "due") == 0);

    /* la stessa stringa passa a un altro stack, senza copie */
    Stack *t = stack_new();
    assert(t != NULL);
    assert(stack_push(t, p));
    assert(stack_top(t) == p);                       /* proprio lei */
    p = stack_pop(s);
    assert(stack_push(t, p));
    assert(stack_quanti(s) == 1 && stack_quanti(t) == 2);
    assert(strcmp(stack_top(t), "due") == 0);

    /* la stringa vuota e' una stringa come le altre */
    assert(stack_push(s, copia("")));
    p = stack_pop(s);
    assert(p != NULL && p[0] == '\0');
    free(p);                                         /* tolta: la liberiamo noi */

    /* svuotare libera le stringhe e lascia lo stack utilizzabile */
    stack_svuota(t);
    assert(stack_quanti(t) == 0 && stack_pop(t) == NULL);
    stack_svuota(t);                                 /* due volte: niente da fare */
    assert(stack_push(t, copia("di nuovo")));
    assert(stack_quanti(t) == 1);

    /* mille stringhe: deve crescere, ed escono al contrario */
    for (int i = 0; i < 1000; i++) {
        char numero[16];
        snprintf(numero, sizeof numero, "%d", i);
        assert(stack_push(s, copia(numero)));
    }
    assert(stack_quanti(s) == 1001);
    for (int i = 999; i >= 500; i--) {
        p = stack_pop(s);
        assert(atoi(p) == i);
        free(p);
    }
    assert(stack_quanti(s) == 501);
    assert(strcmp(stack_prendi(s, 0), "uno") == 0);  /* il fondo e' rimasto li' */

    stack_free(s);                                   /* con 501 stringhe dentro */
    stack_free(t);                                   /* con una */
    stack_free(NULL);                                /* promesso: non fa niente */
    printf("test dello stack di stringhe: tutto bene\n");
    return 0;
}
