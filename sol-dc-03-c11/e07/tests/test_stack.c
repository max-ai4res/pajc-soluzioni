/* Le prove dello stack. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "stack.h"

int main(void) {
    Stack *s = stack_new();
    Mossa m = { "nessuno", 99 };
    assert(s != NULL && stack_quanti(s) == 0);
    assert(!stack_pop(s, &m) && !stack_top(s, &m) && m.istante == 99);

    for (uint32_t i = 1; i <= 100; i++)
        assert(stack_push(s, (Mossa){ "Loretta", i }));
    assert(stack_quanti(s) == 100);
    assert(stack_top(s, &m) && m.istante == 100 && stack_quanti(s) == 100);
    for (uint32_t i = 100; i >= 1; i--)          /* escono al contrario */
        assert(stack_pop(s, &m) && m.istante == i && strcmp(m.a, "Loretta") == 0);
    assert(!stack_pop(s, &m));
    stack_free(s);
    printf("test_stack: tutto bene\n");
    return 0;
}
